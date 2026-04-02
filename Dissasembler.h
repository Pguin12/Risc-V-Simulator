#ifndef __DISSASEMBLER_H__
#define __DISSASEMBLER_H__

#include<bitset>
#include <fstream>
#include<iostream>


#include "Instructions.h"

class Disassemble {
    Instructions* instructions;
    const int regLength = 5;
public:
    explicit Disassemble(Instructions &insts);
    int getUnsignedInt(std::string imm);
    int twosComplement(std::string imm);
    [[nodiscard]] std::string categoryOne(int opcode, const std::string &line);
    [[nodiscard]] std::string categoryTwo(int opcode, const std::string &line);

    [[nodiscard]] std::string categoryThree(int opcode, const std::string &line);
    [[nodiscard]] std::string categoryFour(int opcode, const std::string &line);
    std::string getDisassembly(const int &opcode, const std::string &line, const int cat);
    int dataMem(const std::string &line);
    void addSeperation(int addr, int cat, int opcode, const std::string &line);
    void computeInst();
    void readFile(const std::string &filename);
    void writeLines() const;
    void compEverything(const std::string &filename);
};

#endif // __DISSASEMBLER_H__
