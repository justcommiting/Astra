# Language Basics

This section covers the fundamental building blocks of Astra: variables, types, and operators.

### Comments

Astra uses `//` for single-line comments and `/* */` for block comments:

```astra
// This is a comment
let x = 10  // Inline comment

/* Block comment
   spans multiple lines */
```

### Variables

Astra has two kinds of variable bindings:

##// Immutable Variables (`let`)

Use `let` for variables that won't change:

```astra
let name = "Alice"
let pi = 3.14159
let is_active = true

// name = "Bob"  // Error: cannot reassign immutable binding
```

##// Mutable Variables (`var`)

Use `var` for variables that need to change:

```astra
var counter = 0
counter = counter + 1  // OK

var message = "Hello"
message = "Goodbye"    // OK
```

##// When to Use Each

- Prefer `let` by default — immutability makes code easier to reason about
- Use `var` only when the value needs to change

### Basic Types

Astra has five basic types:

##// Integer (`int`)

64-bit signed integers:

```astra
let age = 25
let negative = -100
let big = 9223372036854775807  // Max int64
```

##// Float (`float`)

64-bit floating-point numbers:

```astra
let pi = 3.14159
let temperature = -40.5
let scientific = 1.5e10
```

##// Boolean (`bool`)

True or false values:

```astra
let is_valid = true
let has_error = false
```

##// String (`string`)

UTF-8 text sequences:

```astra
let greeting = "Hello, World!"
let name = "Alice"
let multiword = "This is a sentence."
```

##// None (`none`)

Represents the absence of a value:

```astra
let nothing = none
```

### Type Checking

Use the `type()` function to check a value's type:

```astra
print(type(42))        // "int"
print(type(3.14))      // "float"
print(type("hello"))   // "string"
print(type(true))      // "bool"
print(type(none))      // "none"
```

### Type Conversion

Convert between types using built-in functions:

```astra
// String to number
let num = to_int("42")       // 42
let dec = to_float("3.14")   // 3.14

// Number to string
let text = str(42)           // "42"
let float_text = str(3.14)   // "3.14"

// Boolean to string
let bool_text = str(true)    // "true"
```

### Operators

##// Arithmetic Operators

```astra
let a = 10
let b = 3

print(a + b)   // 13 (addition)
print(a - b)   // 7  (subtraction)
print(a * b)   // 30 (multiplication)
print(a / b)   // 3  (integer division)
print(a % b)   // 1  (modulo/remainder)
```

##// Comparison Operators

```astra
let x = 5
let y = 10

print(x == y)  // false (equal)
print(x != y)  // true  (not equal)
print(x < y)   // true  (less than)
print(x > y)   // false (greater than)
print(x <= y)  // true  (less than or equal)
print(x >= y)  // false (greater than or equal)
```

##// Logical Operators

```astra
let a = true
let b = false

print(a and b)   // false (logical AND)
print(a or b)    // true  (logical OR)
print(not a)     // false (logical NOT)
```

##// String Concatenation

Use `+` to concatenate strings:

```astra
let first = "Hello"
let second = "World"
let greeting = first + ", " + second + "!"
print(greeting)  // "Hello, World!"
```

You can also concatenate strings with other types:

```astra
let name = "Alice"
let age = 30
print(name + " is " + age + " years old")
// Output: Alice is 30 years old
```

### Operator Precedence

From highest to lowest:

1. Parentheses `()`
2. Unary operators: `not`, `-`
3. Multiplicative: `*`, `/`, `%`
4. Additive: `+`, `-`
5. Comparison: `<`, `>`, `<=`, `>=`
6. Equality: `==`, `!=`
7. Logical AND: `and`
8. Logical OR: `or`

Use parentheses to clarify complex expressions:

```astra
// Without parentheses
let result = 2 + 3 * 4  // 14 (multiplication first)

// With parentheses
let result = (2 + 3) * 4  // 20
```

### Examples

##// Temperature Converter

```astra
fn celsius_to_fahrenheit(c: float) -> float {
    return c * 9 / 5 + 32
}

let temp_c = 25.0
let temp_f = celsius_to_fahrenheit(temp_c)
print(temp_c + "°C = " + temp_f + "°F")
```

##// Simple Calculator

```astra
let a = 15
let b = 4

print("a = " + a)
print("b = " + b)
print("a + b = " + (a + b))
print("a - b = " + (a - b))
print("a * b = " + (a * b))
print("a / b = " + (a / b))
print("a % b = " + (a % b))
```

---

[← Getting Started](getting-started.md) | [Control Flow →](control-flow.md)
