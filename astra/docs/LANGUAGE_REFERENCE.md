# Astra Language Reference

## Table of Contents

1. [Introduction](#introduction)
2. [Lexical Structure](#lexical-structure)
3. [Types](#types)
4. [Variables and Bindings](#variables-and-bindings)
5. [Expressions](#expressions)
6. [Statements](#statements)
7. [Functions](#functions)
8. [Pattern Matching](#pattern-matching)
9. [Data Structures](#data-structures)
10. [Memory Management](#memory-management)
11. [Concurrency](#concurrency)
12. [Standard Library](#standard-library)

---

## Introduction

Astra is a statically-typed programming language with gradual typing support. It features:

- Clean, expressive C-style syntax with optional type annotations
- Memory safety through Automatic Reference Counting (ARC)
- Pattern matching expressions
- First-class functions and closures
- Async/await support
- Message-passing concurrency via channels

---

## Lexical Structure

### Comments

```astra
# This is a single-line comment
# Comments extend to the end of the line

/* Block comment
   spans multiple lines */
```

### Identifiers

Identifiers start with a letter or underscore, followed by letters, digits, or underscores:

```astra
name          # valid
_user_id      # valid
count123      # valid
123invalid    # invalid (starts with digit)
```

### Keywords

```
let var fn return if else while for
match struct class trait impl
region break continue
and or not
true false none
async await spawn
import
```

### String Literals

```astra
# Double-quoted strings
let s1 = "Hello, World!"

# Single-quoted strings
let s2 = 'Hello, World!'

# Escape sequences
let escaped = "Line 1\nLine 2\tTabbed"

# Multi-line strings (using concatenation)
let multi = "Line 1\n" +
            "Line 2\n" +
            "Line 3"
```

### Numeric Literals

```astra
let integer = 42
let negative = -17
let float = 3.14159
let scientific = 1.5e10  # 1.5 × 10^10
```

---

## Types

### Primitive Types

| Type | Description | Example |
|------|-------------|---------|
| `int` | 64-bit signed integer | `42` |
| `float` | 64-bit floating point | `3.14` |
| `bool` | Boolean value | `true`, `false` |
| `string` | UTF-8 string | `"hello"` |
| `none` | Null/none value | `none` |

### Composite Types

```astra
# Arrays - homogeneous collections
let numbers: array = array(1, 2, 3)

# Maps - string-keyed dictionaries
let person: map = map_from("age", 30)

# Function types
let fn_type: fn(int, int) -> int
```

### Type Inference

Astra infers types from initializers:

```astra
let x = 10          # inferred as int
let y = 3.14        # inferred as float
let s = "hello"     # inferred as string
let arr = array(1, 2)    # inferred as array
```

---

## Variables and Bindings

### Immutable Bindings (`let`)

```astra
let x = 10          # Cannot be reassigned
let y: float = 3.14 # With type annotation
```

### Mutable Variables (`var`)

```astra
var counter = 0
counter = counter + 1  # OK
```

### Variable Shadowing

```astra
let x = 10
let x = 20  # Shadows previous x
```

---

## Expressions

### Arithmetic Expressions

```astra
let sum = a + b       # Addition
let diff = a - b      # Subtraction
let prod = a * b      # Multiplication
let quot = a / b      # Division
let mod = a % b       # Modulo
let neg = -a          # Negation
```

### Comparison Expressions

```astra
a == b    # Equal
a != b    # Not equal
a < b     # Less than
a <= b    # Less than or equal
a > b     # Greater than
a >= b    # Greater than or equal
```

### Logical Expressions

```astra
a and b   # Logical AND
a or b    # Logical OR
not a     # Logical NOT
```

### String Expressions

```astra
let greeting = "Hello, " + name + "!"
```

### Array Expressions

```astra
let arr = array(1, 2, 3, 4, 5)
let first = array_get(arr, 0)
let slice = array_slice(arr, 1, 3)  # returns array(2, 3)
```

### Map Expressions

```astra
let person = map_from("name", "Alice", "age", 30)
let name = map_get(person, "name")
```

### Function Call Expressions

```astra
let result = add(5, 3)
let len = length(arr)
```

---

## Statements

### Expression Statements

```astra
print("Hello")
push(arr, value)
```

### Let/Var Statements

```astra
let x = 10
var mutable = 20
```

### If Statements

```astra
if condition {
    # executed if condition is true
} elif other_condition {
    # executed if other_condition is true
} else {
    # executed if all conditions are false
}
```

### While Loops

```astra {
    # executed while condition is true
}
    # executed while condition is true
```

### For Loops
# Range-based with range() function
for i in range(0, 10) {
    print(i)
}

# Iterable-based
for item in array {
    print(item)
}

# With step
for i in range(0, 10, 2) {
    print(i)  # 0, 2, 4, 6, 8
}

# Reverse iteration
for i in range(10, 0, -1) {
    print(i)  # 10, 9, 8, ..., 1
}
```ith given step

Range literals (`0..10`) are syntactic sugar for `[0, 10]`.

### Return Statements

```astra
fn divide(a: int, b: int) -> int:
    if b == 0:
        return 0
    return a / b
```

### Break and Continue

```astra
for i in range(0, 100): {
    if b == 0 {
        return 0
    }
    return a / b
}
        break     # Exit loop
    print(i)
```
 {
    if i == 5 {
        continue  # Skip to next iteration
    }
    if i == 10 {
        break     # Exit loop
    }
    print(i)
} = "temporary data"
    # Memory automatically freed at end of region
```

---

## Functions

### Basic Functions

```astra
fn greet(name: string) {
    print("Hello, " + name + "!")
}
```

### Functions with Return Values

```astra
fn add(a: int, b: int) -> int {
    return a + b
}
```

### Default Parameters

```astra
fn greet(name: string, greeting: string = "Hello"):
    print(greeting + ", " + name + "!")
```

### Recursive Functions

```astra {
    if n <= 1 {
        return 1
    }
    return n * factorial(n - 1)
}
    return n * factorial(n - 1)
```

### Generic Functions {
    return x
}

fn swap<T>(arr: array) -> array {
    if array_len(arr) >= 2 {
        let first = array_get(arr, 0)
        let second = array_get(arr, 1)
        return array(second, first)
    }
    return arr
}

fn swap<T>(a: T, b: T) -> (T, T):
    return  {
    0 => print("zero"),
    1 => print("one"),
    2 => print("two"),
    _ => print("other")
}
## Pattern Matching

### Basic Match

```astra
match value:
    0 => print("zero"),
    1 => print("one"),
    2 => print("two"),
    _ => print("other")
```

### Match with Guards
 {
    0 => "success",
    1 => "warning",
    _ => "error"
}=> print("big number"),
    n if n > 0 => print("small number"),
    _ => print("zero or negative")
```

### Match as Expression

```astra
let result = match status:
    0 => "success",
    1 => "warning",
    _ => "error"
```

---

## Data Structures

### Structs

```astra
struct Point {
    x: float
    y: float
}

fn point_distance(p1: Point, p2: Point) -> float {
    let dx = p1.x - p2.x
    let dy = p1.y - p2.y
    return sqrt(dx * dx + dy * dy)
}
```

### Classes

```astra
class Animal {
    name: string
}

fn animal_speak(self: Animal) -> string {
    return "..."
}

class Dog {
    name: string
}

fn dog_speak(self: Dog) -> string {
    return "Woof!"
} {
    # trait definition
}

trait Serializable {
    # trait definition
}
```astra
trait Drawable:
    fn draw(self)
 {
    # implementation
}

impl Serializable for Point {
    fn to_json(self) -> string {
        return "{\"x\": " + str(self.x) + ", \"y\": " + str(self.y) + "}"
    }
}
```astra
impl Drawable for Circle:
    fn draw(self):
        print("Drawing circle")

impl Serializable for Point:
    fn to_json(self) -> string:
# Objects are automatically reference-counted
let obj = MyClass()
#
---

## Memory Management

### Automatic Reference Counting
array(1, 2, 3)
let arr2 = arr1  # Shares data
# Objects are automatically reference-counted
let obj = MyClass()
# Memory freed when refcount reaches zero
```

### Copy-on-Write

```astra
let arr1 = [1, 2, 3]
let arr2 = arr1  # Shares data
# arr2 gets its own copy when modified
```

### Region-Based Allocation

```astra
region {
    let temp = create_large_object()
    # Automatically freed when region ends
} {
    # let response = await http_get(url)
    # return response
    return "data"
}

# async fn main() {
#     let data = await fetch_url("https:#example.com")
#     print(data)
# }
### Async/Await

# let future = spawn heavy_computation()
# async fn fetch_url(url: string) -> string:
    let response = await http_get(url)
    return response

async fn main():
    let data = await fetch_url("https:#example.com")
# let ch = channel(10)  # Buffered channel

# Send
# channel_send(ch, value)

# Receive
# let value = channel_recv(ch)

# Close
# channel_close(ch)

# Check if closed
# if channel_closed(ch) {
#     print("Channel is closed")
# }red channel

# Send
channel_send(ch, value)

# Receive
let value = channel_recv(ch)

# Close
channel_close# Absolute value
min(a, b)    # Minimum
max(a, b)    # Maximum
sqrt(x)      # Square root
sin(x)       # Sine
cos(x)       # Cosine
tan(x)       # Tangent
pow(a, b)    # a^b
log(x)       #
## Standard Library

### Math Module

```astra
abs(x)       # Absolute value
min(a, b)    # Minimum
max(a, b)    # Maximum
sqrt(x)      # Square root
sin(x)       # Sine
cos(x)       # Cosine
tan(x)       # Tangent
pow(a, b)    # a^b
log(x)       # Natural logarithm
```

### String Module
array_push(arr, val)    # Append
array_pop(arr)          # Remove last
array_insert(arr, i, v) # Insert at index
array_remove(arr, i)    # Remove at index
array_slice(arr, a, b)  # Get slice
array_len(arr)          # Get length
array_contains(arr, val)# Check if contain
join(arr, sep)   # Join array with separator
replace(s, old, new)  # Replace substring
```

### Array Module
map_keys(m)       # Get all keys
map_values(m)     # Get all values
map_has(m, k)     # Check if key exists
map_remove(m, k)  # Remove key
map_len(m)        # Get number of entrie index
remove(arr, i)    # Remove at index
slice(arr, a, b)  # Get slice
map(arr, fn)      # Transform each element
filter(arr, fn)   # Keep matching elements
```

### Map Module

```astra
keys(m)       # Get all keys
values(m)     # Get all values
# read_file(path)      # Read entire file
# write_file(p, d)     # Write to file
# read_lines(path)     # Read file as lines
# write_lines(p, arr)  #

### IO Module

```astra
read_file(path)      # Read entire file
# file_exists(path)  # Check if file exists
# is_dir(path)       # Check if directory
# list_dir(path)     # List directory contents
# mkdir(path)        # Create directory
# rename(old, new)   #
### FS Module

```astra
file_exists(path)  # Check if file exists
is_dir(path)       # Check if directory
list_dir(path)     # List directory contents
mkdir(path)        # Create directory
rename(old, new)   # Rename file/directory
```

### JSON Module

```astra
json_parse(str)     # Parse JSON string
json_stringify(obj) # Convert to JSON string
```

### Async Module

```astra
sleep(ms)           # Sleep for milliseconds
spawn(fn)           # Spawn concurrent task
await(future)       # Wait for future
all(futures)        # Wait for all futures
race(futures)       # Wait for first future
```

### Channel Module

```astra
channel(cap)        # Create channel
channel_send(c, v)  # Send value
channel_recv(c)     # Receive value
channel_close(c)    # Close channel
channel_closed(c)   # Check if closed
```

---

## Compiler Options

```bash
# Run a program
./build/astra program.astra

# Show help
./build/astra --help

# Print tokens
./build/astra --tokens program.astra

# Print AST
./build/astra --ast program.astra

# Print generated IR
./build/astra --ir program.astra

# Enable debug logging
./build/astra --debug=verbose program.astra

# Compile to native binary
./build/astra --compile -o myapp program.astra
```

### Debug Levels

- `error` - Only errors
- `warn` - Warnings and errors
- `info` - General information
- `verbose` - Detailed information
- `trace` - Maximum detail

---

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
Channel closed
```

---

## Best Practices

1. **Use `let` by default** - Only use `var` when you need mutation
2. **Add type annotations** for function signatures
3. **Use pattern matching** instead of long if/else chains
4. **Prefer regions** for temporary allocations
5. **Use channels** for concurrent communication
6. **Keep functions small** - Single responsibility principle
7. **Use descriptive names** - Code is read more than written
