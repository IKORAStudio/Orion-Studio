#include "Compiler.h"
#include "Process.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace OrionCLI {

namespace fs = std::filesystem;

static fs::path getExecutableDirectory() {
#ifdef _WIN32
    char buffer[MAX_PATH];

    DWORD length = GetModuleFileNameA(
        nullptr,
        buffer,
        MAX_PATH
    );

    if (length == 0 || length >= MAX_PATH) {
        return fs::current_path();
    }

    return fs::path(
        std::string(buffer, length)
    ).parent_path();
#else
    return fs::current_path();
#endif
}

std::string findCompiler() {
    // 1. Environment variable has highest priority.
    const char* configuredPath = std::getenv("ORION_COMPILER");

    if (configuredPath != nullptr && configuredPath[0] != '\0') {
        fs::path path(configuredPath);

        if (path.is_relative()) {
            path = fs::current_path() / path;
        }

        std::error_code ec;

        if (fs::is_regular_file(path, ec) && !ec) {
            return fs::absolute(path).string();
        }

        return "";
    }

    // 2. Look beside the Orion CLI executable.
    fs::path siblingCompiler =
        getExecutableDirectory() / "orion.exe";

    std::error_code ec;

    if (fs::is_regular_file(siblingCompiler, ec) && !ec) {
        return siblingCompiler.string();
    }

    return "";
}

CompilerResult compileFile(const std::string& sourceFile) {
    CompilerResult result;

    fs::path sourcePath(sourceFile);
    std::error_code ec;

    if (!fs::is_regular_file(sourcePath, ec) || ec) {
        result.errorMessage =
            "Source file does not exist: " + sourceFile;

        return result;
    }

    result.compilerPath = findCompiler();

    if (result.compilerPath.empty()) {
        result.errorMessage =
            "Orion compiler was not found.\n"
            "Set the ORION_COMPILER environment variable "
            "to the full path of orion.exe.";

        return result;
    }

    result.compilerFound = true;

    std::cout << "Orion Compiler: "
              << result.compilerPath << "\n";

    std::cout << "Compiling: "
              << sourceFile << "\n\n";

    ProcessResult process = runProcess(
        result.compilerPath,
        { sourceFile }
    );

    result.processStarted = process.started;
    result.exitCode = process.exitCode;
    result.errorMessage = process.errorMessage;

    if (!process.started) {
        return result;
    }

    if (process.exitCode == 0) {
        std::cout << "\n[Orion CLI] Compilation process completed.\n";
    } else {
        std::cerr << "\n[Orion CLI] Compilation failed with exit code "
                  << process.exitCode << ".\n";
    }

    return result;
}

}