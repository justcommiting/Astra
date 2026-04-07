# Astra Programming Language - Beginner Handbook

Welcome to Astra! This handbook will guide you through your first steps with the language.

---

**Note**: This handbook has been updated to reflect the current Astra compiler syntax with C-style control flow blocks `{}` and `#` comments.

## What is Astra?

Astra is a modern programming language that combines:
- **Clean, expressive syntax** - Readable code with familiar C-style blocks
- **Rust-level safety** - Memory safety through Automatic Reference Counting (ARC)
- **Compiled performance** - LLVM backend for fast native code

## Getting Started

### Your First Program

Create a file called `hello.astra`:

```astra
print("Hello, World!")
```

Run it:

```bash
./build/astra hello.astra
```

### Variables

Astra has two kinds of variables:

```astra
# 'let' creates immutable variables (cannot be changed)
let name = "Alice"
let age = 25

# 'var' creates mutable variables (can be changed)
var score = 100
score = 95  # This is OK!

# name = "Bob"  # ERROR: Cannot reassign 'let' variables
```

### Basic Types

```astra
# Numbers
let integer = 42
let decimal = 3.14

# Text
let message = "Hello, Astra!"

# Boolean
let is_valid = true
let is_done = false

# Arrays (lists)
let numbers = array(1, 2, 3, 4, 5)

# Maps (dictionaries)
let person = map_from("name", "Alice", "age", 30)
```

### Operations

```astra
# Arithmetic
let sum = 10 + 5       # 15
let diff = 10 - 5      # 5
let product = 10 * 5   # 50
let quotient = 10 / 5  # 2

# String concatenation
let greeting = "Hello, " + "World!"  # "Hello, World!"

# Comparisons
let is_greater = 10 > 5    # true
let is_equal = 10 == 10    # true
let not_equal = 10 != 5    # true

# Logical operators
let both = true and false  # false
let either = true or false # true
let opposite = not true    # false
```

### Control Flow

#### If/Else Statements

```astra
let age = 18

if age >= 18 {
    print("You are an adult")
} elif age >= 13 {
    print("You are a teenager")
} else {
    print("You are a child")
}
```

#### For Loops

# Loop over a range
for i in range(0, 5) {
    print(i)  # Prints 0, 1, 2, 3, 4
}

# Loop over an array
let fruits = array("apple", "banana", "cherry")
for fruit in fruits {
    print(fruit)
}its:
    print(fruit)
```

#### While Loops
 {
    print(count)
    count = count + 1
}
while count < 5:
    print(count)
    count = count + 1
```
# Basic function
fn greet(name: string) {
    print("Hello, " + name + "!")
}

greet("Alice")  # Hello, Alice!

# Function with return value
fn add(a: int, b: int) -> int {
    return a + b
}

let result = add(5, 3)  #lue
fn add(a: int, b: int) -> int:
    return a + b

# Creating arrays
let numbers = array(1, 2, 3)

# Accessing elements (0-indexed)
let first = array_get(numbers, 0)  # 1

# Modifying arrays (returns new array)
let numbers2 = array_push(numbers, 4)  # [1, 2, 3, 4]

# Array length
let len = array_len(numbers)  # 3

# Modifying arrays
push(numbers, 4)  # [1, 2, 3, 4]

# Array length
# Creating maps
let person = map_from("name", "Alice", "age", 30)

# Accessing values
let name = map_get(person, "name")  # "Alice"

# Adding/updating values (returns new map)
let person2 = map_set(person, "city", "Boston")

# Checking if key exists
let has_name = map_has(person, "name")  #

# Adding/updating values
person["city"] = "Boston"

# Checking if key exists
let has_name = has(person, "name")  # true
```
 {
    0 => print("zero"),
    1 => print("one"),
    2 => print("two"),
    _ => print("other")
}

match value:
    0 => print("zero"),
    1 => print("one"),
    2 => print("two"),
    _ => print("other")
```

## Common Patterns
#
### Swapping Variables

```astra
var a = 1
var b = 2

# Use a temporary variable
let temp = a
a = b
b = temp {
    if a > b {
        return a
    } else {
        return b
    }
}
```astra
fn max(a: int, b: int) -> int:
    if a > b:
      _array(numbers: array) -> int {
    var total = 0
    for n in numbers {
        total = total + n
    }
    return total
}
### Summing an Array

```astra
fn sum(numbers: array) -> int:
    var total = 0
    for n in numbers:
        total = total + n
# Wrong:
let count = 0
count = 1  # ERROR!

# Right:
var count = 0
count = 1  # OK
```

### "Undefined variable"

You're using a variable before defining it:

```astra
# Wrong:
print(x)  # ERROR: x not defined
let x = 10

# Right:
let x = 10
print(x)
```

### "Type mismatch"

You're assigning wrong type:

```astra
# Wrong:
let x: int = "hello"  # ERROR: string != int

#`

### "Type mismatch"

You're assigning wrong type:

```astra
# Wrong:
let x: int = "hello"  # ERROR: string != int

# Right:
let x: int = 42
```

## Next Steps

# Variables
let x = 10      # immutable
var y = 20      # mutable

# Types: int, float, bool, string, array, map

# Control Flow
if condition { ... } elif condition { ... } else { ... }
for i in range(0, 10) { ... }
for item in array { ... }
while condition { ... }

# Functions
fn name(param: Type) -> ReturnType {
    return value
}

# Pattern Matching
match value {
    pattern => result,
    _ => default
}

# Common Array Functions
array(), array_len(), array_get(), array_push(), array_contains()

# Common Map Functions
map(), map_from(), map_get(), map_set(), map_keys(), map_

# Pattern Matching
match value:
    pattern => result,
    _ => default

# Common Builtins
print(), len(), push(), range(), has()
```
