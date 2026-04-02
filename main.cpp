#include "Simulator.h"
#include "Dissasembler.h"


class Run {
    Instructions instructions = Instructions();
    Disassemble disassemble = Disassemble(instructions);
    Simulation simulation = Simulation(&instructions);
public:
    explicit Run(const std::string &filename) {
        disassemble.compEverything(filename);
        simulation.pipeline();
    }
};

int main(int argc, char* argv[]) {
    Run run(argv[1]);
    return 0;


}

