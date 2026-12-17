#include "CommandParser.h"
#include "Commands.h"
#include "Compiler.h"

#include <iostream>

int main(int argc, char* argv[]) {
    using namespace OrionCLI;

    CommandLine input = parseCommandLine(argc, argv);

    if (input.command.empty()) {
        printWelcome();
        return 0;
    }

    if (input.command == "help") {
        if (!input.arguments.empty()) {
            std::cerr << "Error: 'help' does not accept arguments.\n";
            return 1;
        }

        printHelp();
        return 0;
    }

    if (input.command == "version") {
        if (!input.arguments.empty()) {
            std::cerr << "Error: 'version' does not accept arguments.\n";
            return 1;
        }

        printVersion();
        return 0;
    }

    if (input.command == "compile") {
        if (input.arguments.size() != 1) {
            std::cerr
                << "Usage: orion -c <source.orion>\n";
            return 1;
        }

        CompilerResult result = compileFile(input.arguments[0]);

        if (!result.errorMessage.empty()) {
            std::cerr << "Error: "
                      << result.errorMessage << "\n";
        }

        if (!result.compilerFound || !result.processStarted) {
            return 1;
        }

        return static_cast<int>(result.exitCode);
    }

    if (input.command == "run") {
        std::cerr
            << "Error: The run command is planned for Stage 4.\n";

        return 1;
    }

    if (input.command == "check") {
        std::cerr
            << "Error: The check command is not available yet.\n"
            << "The current Orion Compiler does not support "
            << "check-only mode.\n";

        return 1;
    }

    std::cerr
        << "Error: Unknown command '"
        << input.command << "'.\n"
        << "Use 'orion help' for available commands.\n";

    return 1;
}