# Changelog

All notable changes to the Astra Language extension will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.0] - 2024

### Added

- Initial release of the Astra Language extension
- Syntax highlighting for all Astra language constructs:
  - Keywords (let, var, fn, return, if, else, elif, while, for, match, etc.)
  - Types (int, float, bool, string, none, map, array)
  - Built-in functions
  - Strings, numbers, and boolean literals
  - Comments
  - Operators and punctuation
- Language configuration:
  - Bracket matching and auto-closing
  - Comment toggling
  - Code folding
  - Auto-indentation rules
- Code snippets for common patterns:
  - Function definitions (fn, fnv, async)
  - Variable declarations (let, var)
  - Control flow (if, ife, while, for)
  - Pattern matching (match, matchg)
  - Type definitions (struct, class, trait, impl)
  - Memory management (region)
  - Module imports (import, from)
  - Common algorithms (factorial, fib, fizzbuzz)
- Commands:
  - Run Astra File (Ctrl+Shift+R / Cmd+Shift+R)
  - Build Astra Project
- Task provider for running and building Astra programs
- Basic debug configuration support
- Problem matcher for Astra compiler errors
- Extension settings:
  - astra.compilerPath
  - astra.enableLinting
  - astra.modulesPath

### Future Plans

- Language Server Protocol (LSP) integration
- Code completion
- Go to definition
- Find references
- Hover information
- Inline diagnostics
- Code formatting
- Refactoring support
