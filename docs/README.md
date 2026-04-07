# Astra Language Documentation

Welcome to the official documentation for **Astra**, a memory-safe programming language with Python-like readability and Rust-level safety.

## What is Astra?

Astra combines the best of several programming languages:

- **Python's readability** — Clean, expressive syntax that's easy to learn
- **Rust's memory safety** — No manual memory management, no garbage collection pauses
- **Compiled performance** — LLVM backend for optimized native code

## Quick Start

```astra
// Hello World
print("Hello, Astra!")

// Variables
let name = "Alice"     // Immutable
var counter = 0        // Mutable

// Functions
fn greet(name: string) -> string {
    return "Hello, " + name + "!"
}

print(greet("World"))
```

## Documentation Sections

| Section | Description |
|---------|-------------|
| [Getting Started](getting-started.md) | Installation and your first program |
| [Language Basics](language-basics.md) | Variables, types, and operators |
| [Control Flow](control-flow.md) | Conditionals, loops, and pattern matching |
| [Functions](functions.md) | Functions, generics, and async/await |
| [Memory Management](memory-management.md) | Regions, ARC, and safety guarantees |
| [Data Structures](data-structures.md) | Arrays, maps, and strings |
| [Types](types.md) | Structs, classes, and traits |
| [Modules](modules.md) | Import system and code organization |
| [Standard Library](standard-library.md) | Built-in functions reference |

## Key Features

### Memory Safety by Default

Astra eliminates entire categories of memory-related bugs:

- ✅ No null pointer dereferences
- ✅ No use-after-free errors
- ✅ No double-free bugs
- ✅ No buffer overflows
- ✅ No data races

### Clean Syntax

```astra
// Pattern matching
fn describe(n: int) -> string {
    return match n {
        0 => "zero",
        n if n > 0 => "positive",
        _ => "negative"
    }
}

// For loops with ranges
for i in range(10) {
    print(i)
}

// Structs
struct Point {
    x: float
    y: float
}

let p = Point(3.0, 4.0)
```

## Getting Help

- Check the `astra/examples/` directory for sample programs
- Review the main [README](../README.md) for a comprehensive overview
- Explore the `modules/` directory for reusable code

---

Ready to start? Head to [Getting Started](getting-started.md)!
