#ifndef __INSTRUCTIONS_H__
#define __INSTRUCTIONS_H__
#include<map>
#include <string>

struct sepInstructions {
    int opcode = 0;
    int cat = 0;
    int num1 = 0;
    int num2 = 0;
    int num3 = 0;
    bool num3isImm = false;
    int pcLINE = 0;
    sepInstructions() = default;
    sepInstructions(int opcode, int cat, int num1, int num2, int num3, int PC, bool num3isImm = false) :
        opcode(opcode), cat(cat), num1(num1),
        num2(num2), num3(num3), num3isImm(num3isImm),
        pcLINE(PC) {}
};


struct Instructions {
    std::map<int, std::string> originalLines;
    std::map<int, std::string> disassembledLines;
    std::map<int, int> dataMemory;
    std::map<int, sepInstructions> seperatedInstructions;
    int lastPC = 0;
};

#endif // __INSTRUCTIONS_H__
