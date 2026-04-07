# Getting Started with Astra

This guide will help you install Astra and write your first program.

## Prerequisites

Before installing Astra, ensure you have:

- **CMake 3.20+**
- **C++20 compatible compiler** (GCC 10+, Clang 12+, or MSVC 2019+)
- **LLVM 14+** (optional, for JIT support)

## Installation

### Building from Source

```bash
// Clone the repository
git clone https://github.com/justcommiting/Astra.git
cd Astra

// Create build directory
mkdir build && cd build

// Configure (LLVM is optional)
cmake ..

// Build
cmake --build . --parallel

// Run tests (optional)
./astra_tests
```

## Running Astra Programs

### Using the Interpreter

```bash
// Run a file with the interpreter
./astra --interpret examples/hello.astra
```

### Using the JIT Compiler

```bash
// Run with JIT compilation (requires LLVM)
./astra examples/factorial.astra
```

### Debug Options

```bash
// Print tokens (lexer output)
./astra --tokens examples/hello.astra

// Print AST (parser output)
./astra --ast examples/hello.astra

// Print generated LLVM IR
./astra --ir examples/hello.astra
```

## Your First Program

Create a file called `hello.astra`:

```astra
print("Hello, Astra!")
```

Run it:

```bash
./astra --interpret hello.astra
```

You should see:

```
Hello, Astra!
```

## A More Complete Example

Create a file called `greeting.astra`:

```astra
// Function definition
fn greet(name: string) -> string {
    return "Hello, " + name + "!"
}

// Variable declarations
let message = greet("World")
print(message)

// Loop example
print("Counting to 5:")
for i in range(1, 6) {
    print(i)
}

// Conditional example
let score = 85
if score >= 90 {
    print("Grade: A")
} elif score >= 80 {
    print("Grade: B")
} else {
    print("Grade: C or below")
}
```

Run it:

```bash
./astra --interpret greeting.astra
```

Output:

```
Hello, World!
Counting to 5:
1
2
3
4
5
Grade: B
```

## Project Structure

When you create an Astra project, organize your files like this:

```
my_project/
├── modules/           // Reusable modules
│   ├── utils.astra
│   └── math_utils.astra
├── main.astra         // Entry point
└── tests/             // Test files
```

## Next Steps

Now that you have Astra running, explore:

- [Language Basics](language-basics.md) — Learn about variables and types
- [Control Flow](control-flow.md) — Master conditionals and loops
- [Functions](functions.md) — Create reusable code
- [Standard Library](standard-library.md) — Discover built-in functions

---

[← Back to Documentation](README.md) | [Language Basics →](language-basics.md)
