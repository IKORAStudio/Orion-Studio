#ifndef ORION_COMMAND_PARSER_H
#define ORION_COMMAND_PARSER_H

#include <string>
#include <vector>

namespace OrionCLI {
    struct CommandLine {
        std::string command;
        std::vector<std::string> arguments;
    };

    CommandLine parseCommandLine(int argc, char* argv[]);
}
#endif