#include "Dissasembler.h"

Disassemble::Disassemble(Instructions &insts) : instructions(&insts) {}

int Disassemble::getUnsignedInt(std::string imm) {
    int val = static_cast<int>(std::bitset<32>(imm).to_ulong());
    return val;
}

int Disassemble::twosComplement(std::string imm) {
    int val = static_cast<int>(std::bitset<32>(imm).to_ulong());
    if (imm.length() < 32 && imm[0] == '1')
    {
        val -= (1 << imm.size());
    }
    return val;
}

[[nodiscard]] std::string Disassemble::categoryOne(int opcode, const std::string &line) {
    int cat1ImmFirstPart = 7;
    int cat1ImmSecondPart = 5;
    int rs1 = (this->getUnsignedInt(line.substr(12, regLength)));
    int rs2 = (this->getUnsignedInt(line.substr(7, regLength)));
    std::string cat1 = line.substr(0, cat1ImmFirstPart);
    std::string cat2 = line.substr(20, cat1ImmSecondPart);
    int imm = (this->twosComplement(cat1 + cat2));
    if (opcode == 3) {
        return "sw x" + std::to_string(rs1) + ", " + std::to_string(imm) + "(x" + std::to_string(rs2) + ")";
    }
    std::string fullString = " x" + std::to_string(rs1) + ", x" + std::to_string(rs2) + ", #" + std::to_string(imm);
    if (opcode == 0) {
        fullString = "beq" + fullString;
    }
    else if (opcode == 1) {
        fullString = "bne" + fullString;
    }
    else if (opcode == 2) {
        fullString = "blt" + fullString;
    }
    else {
        fullString = "wrong!" + std::to_string(opcode);
    }
    return fullString;
}

[[nodiscard]] std::string Disassemble::categoryTwo(int opcode, const std::string &line) {
    int rs1 = (this->getUnsignedInt(line.substr(12, regLength)));
    int rs2 = (this->getUnsignedInt(line.substr(7, regLength)));
    int rd = (this->getUnsignedInt(line.substr(20, regLength)));
    std::string fullString = " x" + std::to_string(rd) + ", x" + std::to_string(rs1) + ", x" + std::to_string(rs2);
    if (opcode == 0) {
        fullString = "add" + fullString;
    }
    else if (opcode == 1) {
        fullString = "sub" + fullString;
    }
    else if (opcode == 2) {
        fullString = "and" + fullString;
    }
    else if (opcode == 3) {
        fullString = "or" + fullString;
    }
    else {
        fullString = "wrong!" + std::to_string(opcode);
    }
    return fullString;
}

[[nodiscard]] std::string Disassemble::categoryThree(int opcode, const std::string &line) {
    int cat3ImmLength = 12;
    int rs1 = (this->getUnsignedInt(line.substr(12, regLength)));
    int imm = (this->twosComplement(line.substr(0, cat3ImmLength)));
    int rd = (this->getUnsignedInt(line.substr(20, regLength)));
    if (opcode == 5) {
        return "lw x" + std::to_string(rd) + ", " + std::to_string(imm) + "(x" + std::to_string(rs1) + ")";
    }
    std::string fullString = " x" + std::to_string(rd) + ", x" + std::to_string(rs1) + ", #" + std::to_string(imm);
    if (opcode == 0) {
        fullString = "addi" + fullString;
    }
    else if (opcode == 1) {
        fullString = "andi" + fullString;
    }
    else if (opcode == 2) {
        fullString = "ori" + fullString;
    }
    else if (opcode == 3) {
        fullString = "slli" + fullString;
    }
    else if (opcode == 4) {
        fullString = "srai" + fullString;
    }
    else {
        fullString = "wrong!" + std::to_string(opcode);
    }
    return fullString;
}

[[nodiscard]] std::string Disassemble::categoryFour(int opcode, const std::string &line) {
    int cat4Imm = 20;
    if (opcode == 31)
    {
        return "break";
    }
    int imm = (this->twosComplement(line.substr(0, cat4Imm)));
    int rd = this->getUnsignedInt(line.substr(20, regLength));
    return "jal x" + std::to_string(rd) + ", #" + std::to_string(imm);
}
std::string Disassemble::getDisassembly(const int &opcode, const std::string &line, const int cat) {
    switch (cat)
    {
    case 0:
        return categoryOne(opcode, line);
    case 1:
        return categoryTwo(opcode, line);
    case 2:
        return categoryThree(opcode, line);
    case 3:
        return categoryFour(opcode, line);
    }
    return "nothing worked!";
}

int Disassemble::dataMem(const std::string &line) {
    return twosComplement(line);
}

void Disassemble::addSeperation(int addr, int cat, int opcode, const std::string &line) {
    std::map<int, sepInstructions> &seperatedInstructions = instructions->seperatedInstructions;
    switch (cat) {
    case 0: {
        int cat3ImmLength = 12;
        int cat1ImmFirstPart = 7;
        int cat1ImmSecondPart = 5;
        int rs1 = (this->getUnsignedInt(line.substr(12, regLength)));
        int rs2 = (this->getUnsignedInt(line.substr(7, regLength)));
        std::string cat1 = line.substr(0, cat1ImmFirstPart);
        std::string cat2 = line.substr(20, cat1ImmSecondPart);
        int imm = (this->twosComplement(cat1 + cat2));
        seperatedInstructions[addr] = sepInstructions(opcode, cat, rs1, rs2, imm, addr, true);
        break;
    }
    case 1: {
        int rs1 = (this->getUnsignedInt(line.substr(12, regLength)));
        int rs2 = (this->getUnsignedInt(line.substr(7, regLength)));
        int rd = (this->getUnsignedInt(line.substr(20, regLength)));
        seperatedInstructions[addr] = sepInstructions(opcode, cat, rd, rs1, rs2, addr, false);
        break;
    }
    case 2: {
        int cat3ImmLength = 12;
        int rs1 = (this->getUnsignedInt(line.substr(12, regLength)));
        int imm = (this->twosComplement(line.substr(0, cat3ImmLength)));
        int rd = (this->getUnsignedInt(line.substr(20, regLength)));
        seperatedInstructions[addr] = sepInstructions(opcode, cat, rd, rs1, imm, addr, true);
        break;
    }
    case 3: {
        int cat4Imm = 20;
        int imm = (this->twosComplement(line.substr(0, cat4Imm)));
        int rd = this->getUnsignedInt(line.substr(20, regLength));
        seperatedInstructions[addr] = sepInstructions(opcode, cat, rd, 0, imm, addr, true);
        break;
    }
    default: {
        std::cout << "boo\n";
        break;
    }
    }
}

void Disassemble::computeInst() {
    bool isBreak = false;
    std::map<int, std::string> *copyLines = &instructions->originalLines;
    for (auto it = copyLines->begin(); it != copyLines->end(); ++it)
    {
        int pcLine = it->first;
        std::string binaryString = it->second;
        if (isBreak) {
            int test = dataMem(binaryString);
            instructions->dataMemory[pcLine] = test;
        }
        else {
            int cat = getUnsignedInt(binaryString.substr(30, 2));
            int opcode = getUnsignedInt(binaryString.substr(25, regLength));
            std::string instorBreak = getDisassembly(opcode, binaryString, cat);
            if (instorBreak == "break") {
                isBreak = true;
                instructions->lastPC = pcLine;
            }
            instructions->disassembledLines[pcLine] = instorBreak;
            addSeperation(pcLine, cat, opcode, binaryString);
        }
    }
}

void Disassemble::readFile(const std::string &filename) {
    std::ifstream file(filename);
    int startAddr = 256;
    std::string line;
    while (getline(file, line)) {
        instructions->originalLines[startAddr] = line;
        startAddr += 4;
    }
}

void Disassemble::writeLines() const {
    std::ofstream file("disassembly.txt");
    for (auto const &[address, originalLine] : instructions->originalLines) {
        std::string newLine = originalLine + "\t" + std::to_string(address);
        if (address <= instructions->lastPC) {
            newLine += +"\t" + instructions->disassembledLines[address];
        }
        else {
            newLine += +"\t" + std::to_string(instructions->dataMemory[address]);
        }
        file << newLine << "\n";
    }
}

void Disassemble::compEverything(const std::string &filename)
{
    readFile(filename);
    computeInst();
    writeLines();
}
