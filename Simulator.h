#ifndef __SIMULATOR_H__
#define __SIMULATOR_H__

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <map>
#include <queue>
#include <deque>
#include <fstream>
#include <bitset>
#include <optional>
#include <vector>
#include <sstream>

#include "Instructions.h"




class Simulation {
    std::ofstream writingFile;
    int cycle = 1;
    bool isBranch = false;
    bool isJump = false;
    bool isBreak = false;
    int Addr = 256;
    int oldPQueueSize;
    bool alu1JustUsed = false;
    bool alu2JustUsed = false;
    bool alu3JustUsed = false;
    Instructions* instructions;

    std::vector<sepInstructions> preIssueQueue;
    std::deque<std::pair<sepInstructions, int>> preALU1;
    std::queue<std::pair<sepInstructions, int>> preALU2;
    std::queue<std::pair<sepInstructions, int>> preALU3;
    std::queue<std::pair<sepInstructions, int>> preMem;

    std::queue<std::pair<sepInstructions, int>> postALU2;
    std::queue<std::pair<sepInstructions, int>> postALU3;
    std::queue<std::pair<sepInstructions, int>> postMem;

    std::vector<std::pair<sepInstructions, int>> registersReadyAfterWrite;
    std::vector<std::pair<int, bool>> registers;
    std::vector<std::pair<sepInstructions, int>> writingtoDataMem;

    std::map<std::string, int> listofInsts;
    enum categories {
        catOne,
        catTwo ,
        catThree,
        catFour
    };
public:
    Simulation(Instructions *instructions);
    bool inline isStore(sepInstructions &inst);
    bool isLoad(sepInstructions &inst);

    bool isArithmetic(sepInstructions &inst);

    bool isLogical(sepInstructions &inst);

    bool branchCanCalc();

    int toBranch(sepInstructions &inst, int currAdr);


    bool hasStructuralHazard(sepInstructions inst);

    bool checkRAWandWAW(sepInstructions &inst, std::queue<std::pair<sepInstructions, int>> Stage);

    bool willStallFromWAWandRAW(sepInstructions &inst);

    bool checkHazardsInsideIssued(sepInstructions &inst, std::vector<sepInstructions> &toIssue);

    bool checkWAR(sepInstructions &inst, std::vector<sepInstructions> toIssue);

    bool checkIfSRCNotReadyForMem(sepInstructions &inst);

    bool willLoadStall(sepInstructions inst);

    bool willStoreStall(sepInstructions inst);

    bool isValidIssue(sepInstructions &inst, int &count, std::vector<sepInstructions> &toIssue);
    bool notUsedinIssue(sepInstructions &inst, bool usedOne, bool usedTwo, bool usedThree);
    void markAsInUsed(sepInstructions &inst);

    int RegisterCalculation(int rs1, int rs2, int opcode);
    int ImmediateCalculation(int rs1, int imm, int opcode);

    void addtoRegisters(std::queue<std::pair<sepInstructions, int>> &Path);
    void actuallyWriteData();

    std::string makeRegLine(int start);

    std::string printDataMem(int &start);


    void IF() {
        bool static isStalled = false;
        static bool justCleared = false;
        static sepInstructions* branch = nullptr;
        if (isJump) {
            listofInsts["Executed"] = 0;
            isJump = false;
        }
        if (isBranch) {
            if (branchCanCalc()) {
                isBranch = false;
                listofInsts["Executed"] = listofInsts["Waiting"];
                sepInstructions& br = instructions->seperatedInstructions[Addr];
                Addr = toBranch(br, Addr);
            }
            return;
        }
        if (isStalled && preIssueQueue.size() < 4) {
            isStalled = false;
            return;
        }
        if (preIssueQueue.size() == 4) {
            isStalled = true;
            return;
        }
        listofInsts["Waiting"] = 0;
        listofInsts["Executed"] = 0;
        int count = 0;
        while (oldPQueueSize < 4 && Addr <= instructions->lastPC && count < 2
               && !isBranch) {
            auto& inst = instructions->seperatedInstructions[Addr];
            if (inst.cat == catFour || (inst.cat == catOne && !isStore(inst))) {
                if (inst.cat == catFour && inst.opcode == 0) {
                    isJump = true;
                    listofInsts["Executed"] = inst.pcLINE;
                    sepInstructions& br = instructions->seperatedInstructions[Addr];
                    Addr = toBranch(br, Addr);
                    return;
                } else if (inst.cat == catFour){
                    isBreak = true;
                    count++;
                    return;
                } else {
                    isBranch = true;
                    listofInsts["Waiting"] = inst.pcLINE;
                }
                if (count == 0) {
                    return;
                }
            }
            Addr += 4;
            preIssueQueue.push_back(inst);
            count++;
            oldPQueueSize++;

        }
    }

    void Issue() {
        bool usedOne = false;
        bool usedTwo = false;
        bool usedThree = false;
        int count = 0;
        int instIndex = 0;
        std::vector<sepInstructions> toIssue;
        oldPQueueSize = preIssueQueue.size();
        while (count < 3 && (instIndex < preIssueQueue.size())) {
            auto& inst = preIssueQueue[instIndex];
            bool isGood = isValidIssue(inst, count, toIssue);
            if (isGood && notUsedinIssue(inst, usedOne, usedTwo, usedThree)) {
                toIssue.push_back(inst);
                count++;
                preIssueQueue.erase(preIssueQueue.begin()+instIndex);
            } else {
                instIndex++;
            }
        }
        for (auto& inst : toIssue) {
            auto pair = std::make_pair(inst, 0);
            if (isStore(inst) || isLoad(inst)) {
                preALU1.push_back(pair);
                usedOne = true;
            } else if (isArithmetic(inst)) {
                preALU2.push(pair);
                usedTwo = true;
            } else {
                preALU3.push(pair);
                usedThree = true;
            }
            markAsInUsed(inst);
        }
    }

    void ALU1() {
        if (preALU1.empty()) {
            alu1JustUsed = false;
            return;
        }
        sepInstructions comm;
        comm = preALU1.front().first;
        preALU1.pop_front();


        int address = registers[comm.num2].first + comm.num3;
        auto p = std::make_pair(comm, address);
        preMem.push(p);
        alu1JustUsed = true;
    }

    void ALU2() {
        if (preALU2.empty()) {
            alu2JustUsed = false;
            return;
        }
        sepInstructions& aluInstruction = preALU2.front().first;
        preALU2.pop();
        int rs1 = aluInstruction.num2;
        int othernum = aluInstruction.num3;
        int opcode = aluInstruction.opcode;
        int newNum = 0;

        switch (aluInstruction.cat) {
            case 1: {
                newNum = RegisterCalculation(rs1, othernum, opcode);
                break;
            } case 2: {
                newNum = ImmediateCalculation(rs1, othernum, opcode);
                break;
            } default: {
                std::cout << "alu2 not working correctly!" << std::endl;
            }
        }
        auto p = std::make_pair(aluInstruction, newNum);
        postALU2.push(p);
        alu2JustUsed = true;
    }

    void ALU3() {
        if (preALU3.empty()) {
            alu3JustUsed = false;
            return;
        }
        sepInstructions& aluInstruction = preALU3.front().first;
        preALU3.pop();
        int rs1 = aluInstruction.num2;
        int othernum = aluInstruction.num3;
        int opcode = aluInstruction.opcode;
        int newNum = 0;
        switch (aluInstruction.cat) {
            case 1: {
                newNum = RegisterCalculation(rs1, othernum, opcode);
                break;
            } case 2: {
                newNum = ImmediateCalculation(rs1, othernum, opcode);
                break;
            } default: {
                std::cout << "alu3 not working correctly!" << std::endl;
            }
        }
        auto p = std::make_pair(aluInstruction, newNum);
        postALU3.push(p);
        alu3JustUsed = true;
    }

    void MEM() {
        if (preMem.empty()) {
            return;
        }
        auto& memInstruction = preMem.front().first;
        int addr = preMem.front().second;
        preMem.pop();
        if (memInstruction.cat == 0) {
            writingtoDataMem.emplace_back(memInstruction, addr);
        } else {
            int data = instructions->dataMemory[addr];
            postMem.emplace(memInstruction, data);
        }
    }

    void writeBack() {
        addtoRegisters(postMem);
        addtoRegisters(postALU2);
        addtoRegisters(postALU3);
    }


    void writeToFile() {
        std::string dashes = "--------------------";
        std::string Cyc = "Cycle " + std::to_string(cycle) + ":" + "\n";
        std::string waiting = "\tWaiting:";
        std::string executed = "\tExecuted:";
        if (isJump) {
            std::string inst = instructions->disassembledLines[listofInsts["Executed"]];
            executed += " [" + inst + "]";
        } else if (isBranch) {
            std::string inst = instructions->disassembledLines[listofInsts["Waiting"]];
            waiting += " [" + inst + "]";
        } else if (isBreak) {
            executed += " [break]";
        }
        else {
            if (listofInsts["Executed"] != 0) {
                std::string inst = instructions->disassembledLines[listofInsts["Executed"]];
                executed += " [" + inst + "]";
            }
        }
        writingFile << dashes + "\n";
        writingFile << Cyc + "\n";
        writingFile << "IF Unit:\n";
        writingFile << waiting + "\n";
        writingFile << executed + "\n";
        std::string preIssueList[4] = { "\tEntry 0:", "\tEntry 1:", "\tEntry 2:", "\tEntry 3:"};
        for (int i = 0; i < preIssueQueue.size(); i++ ) {
            std::string inst = instructions->disassembledLines[preIssueQueue[i].pcLINE];
            preIssueList[i] += " [" + inst + "]";
        }
        if (preIssueQueue.size() < 2) preIssueList[1] += " ";
        if (preIssueQueue.empty()) preIssueList[0] += " ";
        writingFile << "Pre-Issue Queue:\n";
        for (auto& i : preIssueList) {
            writingFile << i + "\n";
        }
        std::string prealuOneList[2] = {"\tEntry 0:", "\tEntry 1:"};
        if (!preALU1.empty()) {
            std::string inst = instructions->disassembledLines[preALU1.front().first.pcLINE];
            prealuOneList[0] += " [" + inst + "]";
            if (preALU1.size() == 2) {
                inst = instructions->disassembledLines[preALU1.back().first.pcLINE];
                prealuOneList[1] += " [" + inst + "]";
            }
        }
        writingFile << "Pre-ALU1 Queue:\n";
        for (auto& i : prealuOneList) {
            writingFile << i + "\n";
        }
        std::string premem = "Pre-MEM Queue:";
        if (!preMem.empty()) {
            std::string inst = instructions->disassembledLines[preMem.front().first.pcLINE];
            premem += " [" + inst + "]";
        }
        std::string postmem = "Post-MEM Queue:";
        if (!postMem.empty()) {
            std::string inst = instructions->disassembledLines[postMem.front().first.pcLINE];
            postmem += " [" + inst + "]";
        }
        std::string prealutwo = "Pre-ALU2 Queue:";
        if (!preALU2.empty()) {
            std::string inst = instructions->disassembledLines[preALU2.front().first.pcLINE];
            prealutwo += " [" + inst + "]";
        }
        std::string postalutwo = "Post-ALU2 Queue:";
        if (!postALU2.empty()) {
            std::string inst = instructions->disassembledLines[postALU2.front().first.pcLINE];
            postalutwo += " [" + inst + "]";
        }

        std::string prealuthree = "Pre-ALU3 Queue:";
        if (!preALU3.empty()) {
            std::string inst = instructions->disassembledLines[preALU3.front().first.pcLINE];
            prealuthree += " [" + inst + "]";
        }
        std::string postaluthree = "Post-ALU3 Queue:";
        if (!postALU3.empty()) {
            std::string inst = instructions->disassembledLines[postALU3.front().first.pcLINE];
            postaluthree += " [" + inst + "]";
        }
        writingFile << premem + "\n";
        writingFile << postmem + "\n";
        writingFile << prealutwo + "\n";
        writingFile << postalutwo + "\n";
        writingFile << prealuthree + "\n";
        writingFile << postaluthree + "\n";
        writingFile << "\nRegisters\n";
        writingFile << "x00:\t" << makeRegLine(0) << "\n";
        writingFile << "x08:\t" << makeRegLine(8) << "\n";
        writingFile << "x16:\t" << makeRegLine(16) << "\n";
        writingFile << "x24:\t" << makeRegLine(24) << "\n";
        std::string dataMem;
        int x = instructions->dataMemory.begin()->first;
        while (x <= (--instructions->dataMemory.end())->first) {
            dataMem += printDataMem(x);
        }
        writingFile << "Data\n";
        writingFile << dataMem + "\n";
        cycle++;
    }

    void pipeline() {
        while (true) {
            if (isBreak) break;
            writeBack();
            MEM();
            ALU3();
            ALU2();
            ALU1();
            Issue();
            IF();
            actuallyWriteData();
            writeToFile();
        }
    }
};


#endif // __SIMULATOR_H__
