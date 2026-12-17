#include "Commands.h"

#include <iostream>

namespace OrionCLI {
    constexpr const char* VERSION = "0.1.0";
    constexpr const char* NAME = "Orion CLI";

    void printBanner() {
        std::cout << "\n" << R"(
    ____  ____  ________  _   __
  / __ \/ __ \/  _/ __ \/ | / /
 / / / / /_/ // // / / /  |/ / 
/ /_/ / _, _// // /_/ / /|  /  
\____/_/ |_/___/\____/_/ |_/   
                               
        )" << "\n";

        std::cout << NAME << "v" << VERSION << "\n";
        std::cout << "Orion Programming Language Toolchain\n";
        std::cout << "-----------------------------------------------\n";
    }

    void printWelcome() {
        printBanner();

        std::cout
            << "\n"
            << "Welcome to Orion CLI!\n"
            << "Your Orion Development environment.\n"
            << "\n"
            << "Type 'orion help' to see available commands.\n"
            << "\n";
    }

    void printHelp() {
    printBanner();

        std::cout
            << "\n"
            << "USAGE:\n"
            << "  orion <option> [arguments]\n"
            << "\n"
            << "COMPILER OPTIONS:\n"
            << "  -c <file>            Compile an Orion source file\n"
            << "  -r <file>            Compile and run a program (Stage 4)\n"
            << "  -ch <file>           Check source code (not available yet)\n"
            << "\n"
            << "GENERAL COMMANDS:\n"
            << "  help                 Display help information\n"
            << "  version              Display version information\n"
            << "\n"
            << "GLOBAL OPTIONS:\n"
            << "  --help, -h           Display help information\n"
            << "  --version, -v        Display version information\n"
            << "\n"
            << "EXAMPLES:\n"
            << "  orion -c main.orion\n"
            << "  orion -r main.orion\n"
            << "  orion -ch main.orion\n"
            << "\n"
            << "COMPILER CONFIGURATION:\n"
            << "  Set ORION_COMPILER to the full path of orion.exe\n"
            << "\n";
    }

    void printVersion() {
        std::cout
            << NAME << " version " << VERSION << "\n";
    }
}