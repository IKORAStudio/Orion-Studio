#ifndef ORION_COMPILER_H
#define ORION_COMPILER_H

#include <string>

namespace OrionCLI {

struct CompilerResult {
    bool compilerFound = false;
    bool processStarted = false;
    bool started = false;
    unsigned long exitCode = 1;
    std::string compilerPath;
    std::string errorMessage;
};

    std::string findCompiler();
    CompilerResult compileFile(const std::string& sourceFile);

}

#endif