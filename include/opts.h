#pragma once

#include "common.h"

class Options {
public:
    bool verbose;
    bool optimize;
    bool debug;
    std::vector<std::string> inputFiles;

    Options();
    ~Options();
};

Options parseCommandLine(int argc, char** argv);
void printUsage(const std::string& programName);