#include "vm/vm.h"
#include <cstring>
#include <fstream>

// void test() {
//     VM vm;
//     // Load bytecode (this should be replaced with actual bytecode loading)
//     uint8_t mainFunc[] = {
//         (uint8_t)Instruction::LOAD_CONST, 0x00, 0x00, 0x00, 0x02, // Load constant 'Hello World!'
//         (uint8_t)Instruction::LOAD_CONST, 0x00, 0x00, 0x00, 0x00, // Load constant '1'
//         (uint8_t)Instruction::LOAD_CONST, 0x00, 0x00, 0x00, 0x03, // Load constant 'print'
//         (uint8_t)Instruction::CALL,
//         (uint8_t)Instruction::HALT
//     };
//     uint8_t sections[] = {
//         0x77, 0x65, 0x62, 0x73, 0x00, 0x01, // Header
//         0x01, 0x00, 0x00, 0x00, 0x04,       // Constant Pool Section
//         0x01, 0x00, 0x00, 0x00, 0x01,       // Constant '1' (Index 0)
//         0x01, 0x00, 0x00, 0x00, 0x02,       // Constant '2' (Index 1)
//         0x04, 0x00, 0x00, 0x00, 0x0c,       // Constant 'Hello World!' (Index 2)
//         'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd', '!',
//         0x04, 0x00, 0x00, 0x00, 0x05,       // Constant 'print' (Index 3)
//         'p', 'r', 'i', 'n', 't',            
//         0x05,                               // Function Section
//         0x00, 0x00, 0x00, 0x00,             // Access Flags
//         0x04,                               // Name Length
//         'm', 'a', 'i', 'n',                 // Name 'main'
//         0x02,                               // Parameter Count
//         0x04, 'a', 'r', 'g', 'c',           // Parameter 'argc'
//         0x04, 'a', 'r', 'g', 'v',           // Parameter 'argv'
//         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x11, // Code Length
//     };
//     uint8_t* bytecode = new uint8_t[sizeof(sections) + sizeof(mainFunc) + 1];
//     memcpy(bytecode, sections, sizeof(sections));
//     memcpy(bytecode + sizeof(sections), mainFunc, sizeof(mainFunc));
//     bytecode[sizeof(sections) + sizeof(mainFunc)] = 0xFF; // End section
//     vm.load(bytecode, 0, nullptr);
// };

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    Options options = parseCommandLine(argc, argv);
    VM vm(options);

    vm.load(argc, argv);

    return 0;
}