# Orion CLI

Orion CLI is the official command-line development environment for the Orion Programming Language.

It provides developers with a unified interface to interact with the Orion Compiler, manage Orion projects, and write Orion source code directly from the terminal.

## Project Goals

- Provides a dedicated command-line interface for Orion.
- Intergrate with the existing Orion Compiler.
- Support compiling and executing `.orion` source files.
- Provide project creation and management tools.
- Include a built-in terminal text editor.
- Provide helpful diagnostics and developer utilites.

## Core Components

1. Command System
2. Compiler Intergration
3. Project Manager
4. Execution Manager
5. Orion Terminal Editor
6. Diagnostics System

## Development Environment

- Language: C++
- IDE: Visual Studio Code
- Toolchain: MSYS2 MINGW64
- C++ Compiler: Clang++
- Compiler Backend: LLVM (used by Orion Compiler)

## Architecture Principle

Orion CLI and Orion Compiler are independent executables.

The CLI communicates with the compiler through process execution, rather than directly linking to its internal C++ implementation.

## Project Status

- Stage 1 - Foundation: Completed
- Stage 2 - Command System: Completed
- Stage 3 - Compiler Integration: In progress
