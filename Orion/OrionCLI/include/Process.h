#ifndef ORION_PROCESS_H
#define ORION_PROCESS_H

#include <string>
#include <vector>

namespace OrionCLI {
    struct ProcessResult {
        unsigned long exitCode = 1;
        bool started = false;
        std::string errorMessage;
    };

    ProcessResult runProcess(
        const std::string& executable,
        const std::vector<std::string>& arguments
    );
}

#endif