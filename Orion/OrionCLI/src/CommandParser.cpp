#include "CommandParser.h"

namespace OrionCLI {

CommandLine parseCommandLine(int argc, char* argv[]) {
    CommandLine result;

    if (argc <= 1) {
        return result;
    }

    std::string command = argv[1];

    if (command == "--help" || command == "-h") {
        command = "help";
    }
    else if (command == "--version" || command == "-v") {
        command = "version";
    }
    else if (command == "-c") {
        command = "compile";
    }
    else if (command == "-r") {
        command = "run";
    }
    else if (command == "-ch") {
        command = "check";
    }

    result.command = command;

    for (int i = 2; i < argc; ++i) {
        result.arguments.emplace_back(argv[i]);
    }

    return result;
}

}