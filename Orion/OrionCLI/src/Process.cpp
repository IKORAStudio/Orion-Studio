#include "Process.h"

#include <vector>
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
#error "Orion CLI Stage 3 currently supports Windows only."
#endif

namespace OrionCLI {

static std::string quoteArgument(const std::string& argument) {
    if (argument.find_first_of(" \t\n\v\"") == std::string::npos) {
        return argument;
    }

    std::string result = "\"";
    unsigned int backslashes = 0;

    for (char c : argument) {
        if (c == '\\') {
            ++backslashes;
        } else if (c == '"') {
            result.append(backslashes * 2 + 1, '\\');
            result += '"';
            backslashes = 0;
        } else {
            result.append(backslashes, '\\');
            backslashes = 0;
            result += c;
        }
    }

    result.append(backslashes * 2, '\\');
    result += '"';

    return result;
}

ProcessResult runProcess(
    const std::string& executable,
    const std::vector<std::string>& arguments
) {
    ProcessResult result;

    std::string commandLine = quoteArgument(executable);

    for (const auto& argument : arguments) {
        commandLine += " ";
        commandLine += quoteArgument(argument);
    }

    std::vector<char> mutableCommand(
        commandLine.begin(),
        commandLine.end()
    );

    mutableCommand.push_back('\0');

    STARTUPINFOA startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    startupInfo.dwFlags = STARTF_USESTDHANDLES;
    startupInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startupInfo.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startupInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    PROCESS_INFORMATION processInfo{};

    BOOL created = CreateProcessA(
        executable.c_str(),
        mutableCommand.data(),
        nullptr,
        nullptr,
        TRUE,
        0,
        nullptr,
        nullptr,
        &startupInfo,
        &processInfo
    );

    if (!created) {
        result.errorMessage =
            "CreateProcess failed. Windows error code: " +
            std::to_string(GetLastError());

        return result;
    }

    result.started = true;

    WaitForSingleObject(processInfo.hProcess, INFINITE);

    DWORD exitCode = 1;

    if (GetExitCodeProcess(processInfo.hProcess, &exitCode)) {
        result.exitCode = exitCode;
    } else {
        result.exitCode = 1;
        result.errorMessage =
            "Unable to retrieve compiler exit code.";
    }

    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);

    return result;
}

}