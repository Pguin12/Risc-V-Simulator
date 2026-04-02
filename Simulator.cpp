#include "Simulator.h"
#include "Instructions.h"

Simulation::Simulation(Instructions *instructions)
    : registers(32, std::make_pair(0, false)), writingFile("simulation.txt"),
    instructions(instructions) {}

bool inline Simulation::isStore(sepInstructions &inst) {
    return inst.opcode == 3 && inst.cat == catOne;
}

bool Simulation::isLoad(sepInstructions &inst) {
    return inst.opcode == 5 && inst.cat == catThree;
}

bool Simulation::isArithmetic(sepInstructions &inst) {
    return (((inst.cat == catTwo) && (inst.opcode == 0 || inst.opcode == 1)) ||
            (inst.cat == catThree && inst.opcode == 0));
}

bool Simulation::isLogical(sepInstructions &inst) {
    return !(isArithmetic(inst));
}

bool Simulation::branchCanCalc() {
    for (const auto &i : registers)
    {
        if (i.second)
            return false;
    }
    bool everythingCleared =
        (preIssueQueue.empty() && preALU1.empty() && preALU2.empty() && preALU3.empty() && preMem.empty() &&
         postMem.empty() && postALU2.empty() && postALU3.empty() && registersReadyAfterWrite.empty());
    return everythingCleared;
}

int Simulation::toBranch(sepInstructions &inst, int currAdr) {
    if (inst.cat == 3)
    {
        registers[inst.num1].first = currAdr + 4;
        return (inst.num3 * 2) + currAdr;
    }
    bool toBranch;
    int regOne = registers[inst.num1].first;
    int regTwo = registers[inst.num2].first;
    switch (inst.opcode)
    {
    case 0:
    {
        toBranch = regOne == regTwo;
        break;
    }
    case 1:
    {
        toBranch = regOne != regTwo;
        break;
    }
    case 2:
    {
        toBranch = regOne < regTwo;
        break;
    }
    default:
    {
        std::cout << "you messed up on branching" << std::endl;
        return 1000;
    }
    }
    if (toBranch)
    {
        return (inst.num3 * 2) + currAdr;
    }
    else
    {
        return currAdr + 4;
    }
}

bool Simulation::hasStructuralHazard(sepInstructions inst) {
    if (isStore(inst) || isLoad(inst))
    {
        return (preALU1.size() == 2);
    }
    if (isArithmetic(inst))
        return (!preALU2.empty() || alu2JustUsed);
    if (isLogical(inst))
        return (!preALU3.empty() || alu3JustUsed);
    return false;
}

bool Simulation::checkRAWandWAW(sepInstructions &inst, std::queue<std::pair<sepInstructions, int>> Stage) {
    if (Stage.empty()) {
        return false;
    }
    sepInstructions &buffer = Stage.front().first;
    bool RAWreg1 = (inst.num2 == buffer.num1);
    bool RAWreg2 = ((inst.num3 && !inst.num3isImm) == buffer.num1);
    bool WAW(inst.num1 == buffer.num1);
    return RAWreg1 || RAWreg2 || WAW;
}

bool Simulation::willStallFromWAWandRAW(sepInstructions &inst) {
    for (auto i : preALU1)
    {
        bool RAW = (inst.num2 == i.first.num1 || ((inst.num3 == i.first.num1) && !inst.num3isImm));
        bool WAW = (inst.num1 == i.first.num1);
        if (RAW || WAW) {
            return true;
        }
    }
    for (auto instruction : registersReadyAfterWrite)
    {
        bool RAW = (inst.num2 == instruction.first.num1 || ((inst.num3 == instruction.first.num1) && !inst.num3isImm));
        bool WAW = (inst.num1 == instruction.first.num1);
        if (RAW || WAW)
            return true;
    }
    for (auto & instruction : preIssueQueue)
    {
        if (&inst == &instruction) {
            continue;
        }
        if (inst.pcLINE < instruction.pcLINE) {
            continue;
        }
        bool RAW = (inst.num2 == instruction.num1 || ((inst.num3 == instruction.num1) && !inst.num3isImm));
        bool WAW = (inst.num1 == instruction.num1);
        if (RAW || WAW)
            return true;
    }
    bool pre = (checkRAWandWAW(inst, preMem)) || (checkRAWandWAW(inst, preALU2)) || (checkRAWandWAW(inst, preALU3));
    bool post = (checkRAWandWAW(inst, postMem) || checkRAWandWAW(inst, postALU2) || checkRAWandWAW(inst, postALU3));
    return pre || post;
}

bool Simulation::checkHazardsInsideIssued(sepInstructions &inst, std::vector<sepInstructions> &toIssue) {
    for (auto &instruction : toIssue) {
        bool RAWreg1 = (inst.num2 == instruction.num1);
        bool RAWreg2 = ((inst.num3 && !inst.num3isImm) == instruction.num1);
        bool WAW(inst.num1 == instruction.num1);
        bool logical = isLogical(inst) && isLogical(instruction);
        bool arithmetical = isArithmetic(inst) && isArithmetic(instruction);
        bool store = isStore(inst) && isStore(instruction);
        bool load = isLoad(inst) && isLoad(instruction);
        bool sameALU = logical || arithmetical || store || load;
        if (RAWreg1 || RAWreg2 || WAW || sameALU) {
            return true;
        }
    }
    return false;
}

bool Simulation::checkWAR(sepInstructions &inst, std::vector<sepInstructions> toIssue) {
    for (int i = 0; i < toIssue.size(); i++)
    {
        bool WAWone = (inst.num1 == toIssue[i].num2);
        bool WAWtwo = (inst.num1 == (toIssue[i].num3 && !toIssue[i].num3isImm));
        if (WAWone || WAWtwo)
            return true;
    }
    for (int i = 0; i < preIssueQueue.size(); i++)
    {
        if (&inst == &preIssueQueue[i])
            continue;
        if (inst.pcLINE < preIssueQueue[i].pcLINE)
            continue;
        bool WAWone = (inst.num1 == preIssueQueue[i].num2);
        bool WAWtwo = (inst.num1 == preIssueQueue[i].num3 && !preIssueQueue[i].num3isImm);
        if (WAWone || WAWtwo)
            return true;
    }
    return false;
}

bool Simulation::checkIfSRCNotReadyForMem(sepInstructions &inst) {
    bool checkRegTarget = registers[inst.num1].second;
    return (checkRegTarget); //false == means not in use currently
}

bool Simulation::willLoadStall(sepInstructions inst) {
    for (auto &i : preIssueQueue)
    {
        bool beforeAddress = (inst.pcLINE > i.pcLINE);
        if (isStore(i) && beforeAddress)
        {
            return true;
        }
    }
    return false;
}

bool Simulation::willStoreStall(sepInstructions inst) {
    for (auto &i : preIssueQueue)
    {
        bool beforeAddress = (inst.pcLINE > i.pcLINE);
        if (isStore(i) && beforeAddress)
        {
            return true;
        }
    }
    return false;
}

bool Simulation::isValidIssue(sepInstructions &inst, int &count, std::vector<sepInstructions> &toIssue) {
    bool structrual = hasStructuralHazard(inst);
    bool RAWandWAW = willStallFromWAWandRAW(inst);
    bool earlierWAR = checkWAR(inst, toIssue);
    if (structrual || RAWandWAW || earlierWAR)
    {
        return false;
    }
    if (isStore(inst))
    {
        bool srcReady = checkIfSRCNotReadyForMem(inst);
        bool stStall = willStoreStall(inst);
        if (srcReady || stStall)
            return false;
    }
    else if (isLoad(inst))
    {
        bool srcReady = checkIfSRCNotReadyForMem(inst);
        bool ldReady = willLoadStall(inst);
        if (srcReady || ldReady)
            return false;
    }
    bool conflicts = checkHazardsInsideIssued(inst, toIssue);
    return !conflicts;
}

bool Simulation::notUsedinIssue(sepInstructions &inst, bool usedOne, bool usedTwo, bool usedThree)
{
    return !(((isStore(inst) || isLoad(inst)) && usedOne) || (inst.cat == catTwo && usedTwo) ||
        (inst.cat == catThree && usedThree));
}

void Simulation::markAsInUsed(sepInstructions &inst)
{
    int rd = inst.num1;
    int reg1 = inst.num2;
    int reg2 = inst.num3;
    registers[rd].second = true;
    registers[reg1].second = true;
    if (!inst.num3isImm)
    {
        registers[reg2].second = true;
    }
}

int Simulation::RegisterCalculation(int rs1, int rs2, int opcode)
{
    int num1 = this->registers[rs1].first;
    int num2 = this->registers[rs2].first;
    switch (opcode) {
    case 0: {
        return num1 + num2;
    }
    case 1: {
        return num1 - num2;
    }
    case 2: {
        return num1 & num2;
    }
    case 3: {
        return num1 | num2;
    }
    default: {
        std::cout << "Not in RegisterCalculation!" << std::endl;
        return 0;
    }
    }
}

int Simulation::ImmediateCalculation(int rs1, int imm, int opcode) {
    int num1 = this->registers[rs1].first;
    switch (opcode)
    {
    case 0: {
        return num1 + imm;
    }
    case 1: {
        return num1 & imm;
    }
    case 2: {
        return num1 | imm;
    }
    case 3: {
        return num1 << imm;
    }
    case 4: {
        return num1 >> imm;
    }
    default: {
        std::cout << "Not in ImmediateCalculation!" << std::endl;
        return 0;
    }
    }
}

void Simulation::addtoRegisters(std::queue<std::pair<sepInstructions, int>> &Path) {
    if (!Path.empty()) {
        registersReadyAfterWrite.emplace_back(Path.front());
        Path.pop();
    }
}

void Simulation::actuallyWriteData() {
    for (auto inst : registersReadyAfterWrite)
    {
        int dest = inst.first.num1;
        int regOne = inst.first.num2;
        registers[dest].first = inst.second;
        registers[dest].second = false;
        registers[regOne].second = false;
        if (!inst.first.num3isImm)
        {
            registers[inst.first.num3].second = false;
        }
    }
    registersReadyAfterWrite.clear();
    if (!writingtoDataMem.empty())
    {
        auto p = writingtoDataMem[0];
        int regOne = p.first.num1;
        instructions->dataMemory[p.second] = registers[regOne].first;
        registers[regOne].second = false;
        registers[p.first.num2].second = false;
        writingtoDataMem.pop_back();
    }
}

std::string Simulation::makeRegLine(int start) {
    std::string line;
    for (int i = start; i < start + 8; i++)
    {
        line += std::to_string(this->registers[i].first);
        if (i != start + 7)
        {
            line += "\t";
        }
    }
    return line;
}

std::string Simulation::printDataMem(int &start) {
    std::string line = std::to_string(start) + ":";
    for (int i = 0; i < 8; i++)
    {
        if (start > (--instructions->dataMemory.end())->first)
        {
            return line;
        }
        line += "\t" + std::to_string(instructions->dataMemory[start]);
        start += 4;
    }
    return line + "\n";
}
