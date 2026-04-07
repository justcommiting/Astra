# Astra Documentation

Welcome to the Astra programming language documentation!

## Getting Started

### New to Astra?

Start here: [Beginner Handbook](BEGINNER_HANDBOOK.md)

The handbook covers:
- Your first program
- Variables and types
- Control flow
- Functions
- Common patterns
- Error messages

## Documentation Index

### Core Documentation

| Document | Description |
|----------|-------------|
| [Beginner Handbook](BEGINNER_HANDBOOK.md) | Tutorial for new users |
| [Language Reference](LANGUAGE_REFERENCE.md) | Complete language specification |
| [Standard Library Reference](STDLIB_REFERENCE.md) | Built-in functions and modules |
| [Contributing Guide](CONTRIBUTING.md) | How to contribute to Astra |

### Quick Reference

#### Hello World
```astra
print("Hello, World!")
```

#### Variables
```astra
let x = 10          # Immutable
var y = 20          # Mutable
var z: float = 3.14 # With type annotation
```

#### Functions
```astra
fn add(a: int, b: int) -> int {
    return a + b
}
```

#### Control Flow
```astra
if x > 10 {
    print("big")
} elif x > 5 {
    print("medium")
} else {
    print("small")
}

for i in range(0, 10) {
    print(i)
}

while x > 0 {
    x = x - 1
}
```

#### Pattern Matching
```astra
match value {
    0 => print("zero"),
    1 => print("one"),
    n if n > 10 => print("big"),
    _ => print("other")
}
```

#### Data Structures
```astra
# Arrays
let arr = array(1, 2, 3)
let arr2 = array_push(arr, 4)

# Maps
let person = map_from("name", "Alice", "age", 30)

# Structs
struct Point {
    x: float
    y: float
}
```

## Language Features

### Design Goals

Astra aims to combine:
- **Clean, expressive syntax** - Readable code with C-style blocks
- **Rust-level safety** - Memory safety through ARC
- **Compiled performance** - LLVM backend

### Key Features

| Feature | Description |
|---------|-------------|
| Gradual typing | Type inference with optional annotations |
| Pattern matching | Expressive match expressions |
| Memory safety | Automatic Reference Counting (ARC) |
| Concurrency | Async/await and message-passing channels |
| Zero-cost abstractions | LLVM optimization |

### Type System

```astra
# Primitive types
let i: int = 42
let f: float = 3.14
let b: bool = true
let s: string = "hello"

# Composite types
let arr: array = array(1, 2, 3)
let map: map = map_from("a", 1)

# Function types
fn greet(name: string) -> string {
    return "Hello, " + name
}
```

## Standard Library

### Math
```astra# 5
sqrt(16)     # 4
pow(2, 10)   # 1024
sin(3.14)    # ~0
```

### String
```astra
len("hello")           # 5
upper("hello")         # "HELLO"
split("a,b", ",")      # array of "a", "b"
# join(array("a", "b"), "-")  # ["a", "b"]
join(["a", "b"], "-")  # "a-b"
```

### Array
```astra
array_push(arr, x)    # Append
array_pop(arr)        # Remove last
# map(arr, fn)        # Transform
# filter(arr, fn)     # Select
```

### Concurrency
```astra
# Async/await
# async fn fetch() {
#     return await http_get(url)
# }

# Channels
# let ch = channel(10)
# channel_send(ch, value)
# let v = channel_recv(ch)
```

## Build & Run

### Prerequisites

- C++20 compiler (GCC 10+, Clang 11+)
- LLVM 14+ (optional, for JIT)

### Build

```bash
# With LLVM (recommended)
export PATH="$(brew --prefix llvm)/bin:$PATH"  # macOS
make release

# Without LLVM (interpreter only)
make release
```

### Run

```bash
# Run a program
./build/astra program.astra

# JIT compilation (with LLVM)
./build/astra --jit program.astra

# Compile to native binary
./build/astra --compile -o myapp program.astra

# Debug mode
./build/astra --debug=verbose program.astra
```

## Examples

See the `examples/` directory for complete examples:

| Example | Description |
|---------|-------------|
| `hello.astra` | Hello World |
| `fib.astra` | Fibonacci sequence |
| `control_flow.astra` | If/for/while |
| `struct_class_demo.astra` | OOP features |
| `async_demo.astra` | Async/await |
| `pattern_matching_demo.astra` | Match expressions |

## Compiler Options

```
Usage: astra [options] <file.astra> [program args...]

Options:
  --help, -h       Show help message
  --version, -v    Show version information
  --tokens         Print tokenized output
  --ast            Print abstract syntax tree
  --ir             Print generated LLVM IR
  --debug[=LEVEL]  Enable debug logging
  --compile, -c    Compile to native binary
  -o <file>        Output compiled binary
  --interpret      Force interpreter mode
  --               Separator for program args
```

## Error Handling

### Compile-Time Errors

```
Lexer error at line 1, column 5: Unterminated string
Parse error: Expected ')' at line 5, column 10
Type error: Cannot assign string to int
```

### Runtime Errors

```
Division by zero
Index out of bounds: 5 (array size: 3)
Key not found: 'missing_key'
```

## Performance Tips

1. **Use regions for temporary allocations**
```astra
region:
    let temp = create_large_array()
    # Freed automatically
```

2. **Prefer `let` over `var`** - Enables optimizations

3. **Use native compilation for production**
```bash
./build/astra --compile -O3 -o myapp program.astra
```

4. **Batch string operations**
```astra
# Slow: Many concatenations
let s = ""
for i in range(0, 100):
    s = s + i

# Fast: Use join
let parts = []
for i in range(0, 100):
    push(parts, i)
let s = join(parts, "")
```

## Getting Help

- [Language Reference](LANGUAGE_REFERENCE.md) - Full specification
- [Standard Library](STDLIB_REFERENCE.md) - Built-in functions
- [Contributing Guide](CONTRIBUTING.md) - How to contribute
- Example programs in `examples/`

## Version

Astra v0.1.0

## License

MIT License - See LICENSE file for details.
