# Orion CLI Changelog

All notable changes to Orion CLI will be documented here.

## [0.1.0] - Development


### Added
- Initial project structure
- Project documentation
- Independent CLI architecture
- Initial C++ build configuration

### Status
Under development.

## [0.2.0] - Development

### Added
- Command parsing system
- command dispatcher
- help command
- version command
- command aliases
- argument validation
- unknown command handling

### Architecture
- Separated command parsing from command execution
- separated application entry point from display functions

## [0.3.0] - Development

### Added
- Windows process launcher using CreateProcess
- Compiler executable path resolution
- ORION_COMPILER environment variable support
- Compile command (-c)
- Compiler standard input/output/error forwarding
- Compiler exit code propagation
- Recognition of -r and -ch option

### Changed
- Updated command help and usage examples
- Updated command parser for compiler options
- Expanded build configuration for Stage 3 components