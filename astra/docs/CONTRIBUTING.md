# Contributing to Astra

Thank you for your interest in contributing to Astra! This guide will help you get started.

## Quick Links

- [Beginner Handbook](BEGINNER_HANDBOOK.md) - Learn the language
- [Language Reference](LANGUAGE_REFERENCE.md) - Full language specification
- [Standard Library Reference](STDLIB_REFERENCE.md) - Library documentation
- [GitHub Actions](../.github/workflows/ci.yml) - CI/CD configuration

## Development Setup

### Prerequisites

- C++20 compatible compiler (GCC 10+, Clang 11+, or MSVC 2019+)
- CMake 3.20+ (optional)
- Make (recommended)
- LLVM 14+ (optional, for JIT/AOT compilation)

### Installing LLVM (macOS)

```bash
brew install llvm
export PATH="$(brew --prefix llvm)/bin:$PATH"
```

### Building

```bash
# Release build (optimized)
make release

# Debug build (with symbols)
make debug

# Run tests
./build/test_arc_cycle_detection
./build/test_integration
```

## Project Structure

```
astra/
├── src/
│   ├── lexer/          # Tokenizer (Lexer.cpp, Token.hpp)
│   ├── parser/         # AST and parser (AST.hpp, Parser.cpp)
│   ├── interpreter/    # Tree-walk interpreter
│   ├── codegen/        # LLVM IR generation
│   ├── runtime/        # ARC, Value, async runtime
│   ├── stdlib/         # Standard library modules
│   ├── semantic/       # Type system and inference
│   ├── debug/          # Debug logging
│   └── error/          # Error reporting
├── tests/              # Unit tests
├── examples/           # Example programs
├── docs/               # Documentation
└── .github/workflows/  # CI/CD
```

## Adding a New Feature

Follow this checklist when adding new language features:

1. **Lexer** (`src/lexer/Lexer.cpp`, `src/lexer/Token.hpp`)
   - Add new token type
   - Add lexing logic

2. **Parser** (`src/parser/AST.hpp`, `src/parser/Parser.cpp`)
   - Add AST node structure
   - Add parsing logic

3. **Interpreter** (`src/interpreter/Interpreter.cpp`)
   - Add execution semantics

4. **Codegen** (`src/codegen/LLVMEmitter.cpp`)
   - Add LLVM IR generation (optional)

5. **Type System** (`src/semantic/TypeSystem.hpp`, `src/semantic/Infer.cpp`)
   - Add type checking/inference

6. **Documentation**
   - Update language reference
   - Add examples

7. **Tests**
   - Add unit tests
   - Add integration tests

## Code Style

### C++ Style

```cpp
# Use modern C++20 features
auto value = compute_value();

# Prefer smart pointers and RAII
auto obj = makeArc<MyClass>();

# Use const correctness
const int& get_value() const;

# Name types with PascalCase, functions with camelCase
class MyClass {
    void doSomething();
};

# Add comments explaining intent, not mechanics
# Check for cycle before marking (prevents infinite loops)
if (obj->isMarked()) return;
```

### Astra Style

```astra
# Use descriptive names
let user_count = 0
var is_valid = true

# Add type annotations for public APIs
fn calculate_total(items: Array<int>) -> int:
    return sum(items)

# Use pattern matching for complex conditionals
match status:
    0 => "success",
    1 => "warning",
    _ => "error"
```

## Testing

### Running Tests

```bash
# ARC cycle detection tests
./build/test_arc_cycle_detection

# Integration tests
./build/test_integration

# Example programs
for f in examples/*.astra; do
    ./build/astra "$f"
done
```

### Writing Tests

Tests use a simple standalone framework (no external dependencies):

```cpp
#include "runtime/Value.hpp"
#include <iostream>

using namespace astra;

TEST(test_example) {
    auto obj = makeArc<StringObject>("test");
    ASSERT_EQ(obj->value(), "test");
}

int main() {
    RUN_TEST(test_example);
    return 0;
}
```

## Debugging

### Enable Debug Logging

```bash
./build/astra --debug=trace program.astra
```

### Debug Levels

- `error` - Only errors
- `warn` - Warnings and errors
- `info` - General information
- `verbose` - Detailed information
- `trace` - Maximum detail

### View Intermediate Representations

```bash
# Print tokens
./build/astra --tokens program.astra

# Print AST
./build/astra --ast program.astra

# Print LLVM IR
./build/astra --ir program.astra
```

## Common Tasks

### Fixing Compiler Warnings

```bash
# Build with all warnings enabled
make debug 2>&1 | grep -i warning

# Fix warnings in the reported files
# Rebuild to verify fixes
make clean && make release
```

### Adding a New Built-in Function

1. Add to `src/runtime/Builtins.hpp`:
```cpp
Value my_builtin(const std::vector<Value>& args);
```

2. Implement in `src/runtime/Builtins.cpp`:
```cpp
Value my_builtin(const std::vector<Value>& args) {
    if (args.size() < 1) return Value();
    # Implementation
    return result;
}
```

3. Register in `initBuiltins()`:
```cpp
registerBuiltin("my_func", my_builtin);
```

### Adding a New Type

1. Add to `src/runtime/Value.hpp`:
```cpp
class MyObject : public ArcObject {
public:
    MyObject* clone() const override;
    std::vector<ArcObject*> getChildren() const override;
    # ...
};
```

2. Add type enum to `Value::Type`

3. Add constructor and accessors

## Pull Request Guidelines

1. **Small, focused changes** - One feature/fix per PR
2. **Pass all tests** - CI must be green
3. **No new warnings** - Code must compile cleanly
4. **Update documentation** - Keep docs in sync
5. **Add tests** - New features need tests

## Getting Help

- Check existing issues and PRs
- Read the [Language Reference](LANGUAGE_REFERENCE.md)
- Look at example code in `examples/`
- Ask in discussions (when available)

## Areas Needing Contribution

### High Priority

1. **Module system** - Improve import/export
2. **Error handling** - Try/catch/throw
3. **Pattern matching** - More patterns (struct, array)
4. **Documentation** - More examples and tutorials

### Medium Priority

1. **Performance** - Optimize interpreter
2. **Tooling** - LSP server, formatter
3. **Package manager** - Dependency management
4. **REPL** - Interactive interpreter

### Nice to Have

1. **More stdlib** - HTTP, regex, crypto
2. **FFI** - Foreign function interface
3. **Macros** - Compile-time metaprogramming
4. **IDE plugins** - VS Code, Vim, Emacs

## Release Process

1. Update version in `README.md`
2. Run all tests
3. Build release
4. Tag commit
5. Create release notes

---

Thank you for contributing to Astra!
