# Orion CLI Architecture

## 1. Overview

Orion CLI is an independent executable that manages interactions between users and the Orion Compiler.

## 2. Architectures

`
    User -> Orion CLI -> Command System -> Process Launcher -> Orion Compiler -> LLVM / Clang -> Native Executable
`

## 3. Separation of Responsibilities

### Orion CLI

Responsibilities for:
- Parsing users commands.
- Displaying help and version information.
- Managing Orion projects.
- Launching the compiler.
- Providing a built-in text editor.

### Orion Compiler

Responsible for:
- Lexical analysis.
- Parsing.
- AST generation.
- Semantic analysis and code generation.
- LLVM IR generation.
- Native executable generation.

## 4. Communication

Orion CLI launches the Orion Compiler as a separate process.

The initial implementation uses the Windows CreateProcess API.

The CLI must:
- Resolve the compiler executable path
- Pass source file arguments safely
- forward standard input, output, and error handles
- wait for compiler process completion
- retrieve amd propagate the compiler exit code

## 5. Independence

Orion CLI must not depend on LLVM libraries.

The compiler must remain independently buildable and exxecutable without Orion CLI.

## 5.1 Compiler Path Resolution

Compiler path resolution priority:

1. `ORION_COMPILER` environment variable
2. `orion.exe` located beside the Orion CLI executable

If the compiler cannot be found, Orion CLI reports a configuration error.

## 6. Compatibility

Initial target:
- Windows
- MSYS2 MINGW64
- Clang++
- C++17

## 6.1 Current Compiler Limitations

The current compiler accepts a source file argument and generates:
- output.ll
- output.exe

The compiler foes not currently expose a check-only mode.

Therefore:
- `-c` invokes the existing compiler
- `-r` is reserved for Stage 4
- `-ch` is recognized but unavailable until compiler support exists.

## 7. Important Restrictions

- Do not modify compiler source code unnecessarily.
- Do not duplicate compiler functionality inside the CLI.
- Do not introduce LLVM dependencies into the CLI.
- Preserve existing compiler regression tests.