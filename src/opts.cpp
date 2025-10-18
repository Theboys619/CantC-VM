#include "opts.h"

Options::Options() 
    : verbose(false), optimize(false), debug(false), inputFiles() {}

Options::~Options() {}

Options parseCommandLine(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-v" || arg == "--verbose") {
            options.verbose = true;
        } else if (arg == "-o" || arg == "--optimize") {
            options.optimize = true;
        } else if (arg == "-d" || arg == "--debug") {
            options.debug = true;
        } else if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            exit(0);
        } else {
            options.inputFiles.push_back(arg);
        }
    }
    return options;
}
void printUsage(const std::string& programName) {
    std::cout << "Usage: " << programName << " [options] <input_files>\n"
              << "Options:\n"
              << "  -v, --verbose       Enable verbose output\n"
              << "  -o, --optimize      Enable optimizations\n"
              << "  -d, --debug         Enable debug mode\n"
              << "  -h, --help          Show this help message\n";
}