# Modules and Imports

Astra provides a module system for organizing code into reusable components.

## Module Basics

Modules are `.astra` files that contain functions, types, and other definitions.

### Project Structure

Organize your project with modules in a `modules/` directory:

```
my_project/
├── modules/
│   ├── math_utils.astra
│   ├── string_utils.astra
│   └── data/
│       └── formats.astra
├── main.astra
└── tests/
    └── test_math.astra
```

### Creating a Module

Create a file in the `modules/` directory:

```astra
// modules/math_utils.astra

fn square(x: int) -> int {
    return x * x
}

fn cube(x: int) -> int {
    return x * x * x
}

fn double(x: int) -> int {
    return x * 2
}

fn sum_to_n(n: int) -> int {
    var total = 0
    for i in range(1, n + 1) {
        total = total + i
    }
    return total
}
```

## Import Syntax

Astra supports several import styles.

### Import Entire Module

Import all definitions from a module:

```astra
import math_utils

// Use with module prefix
let result = math_utils.square(5)
print(result)  // 25
```

### Import with Dotted Path

Import modules from subdirectories:

```astra
import data.formats

// Use with full path prefix
let json = data.formats.parse_json("{}")
```

### Import with Alias

Give a module a shorter name:

```astra
import math_utils as math

// Use with alias
let result = math.square(5)
```

### Import Specific Items

Import specific functions or types from a module:

```astra
from math_utils import square, cube

// Use directly without prefix
let a = square(5)   // 25
let b = cube(3)     // 27
```

### Import with Item Aliases

Rename imported items:

```astra
from math_utils import square as sq, cube as cb

let a = sq(5)  // 25
let b = cb(3)  // 27
```

### Wildcard Import

Import everything from a module:

```astra
from math_utils import *

// All functions available without prefix
let a = square(5)
let b = cube(3)
let c = double(10)
```

> **Note:** Use wildcard imports sparingly as they can make code harder to understand.

## Built-in Modules

Astra's standard library is always available without importing.

### Pre-loaded Functions

These functions are available globally:

```astra
// Math functions (always available)
print(sqrt(16))      // 4.0
print(abs(-5))       // 5
print(min(3, 5))     // 3

// String functions (always available)
print(upper("hello"))  // "HELLO"
print(len("hello"))    // 5

// Array functions (always available)
print(array_len([1, 2, 3]))  // 3

// Map functions (always available)
print(map_len(map()))  // 0
```

### Standard Library Categories

The built-in standard library includes:

| Category | Example Functions |
|----------|-------------------|
| Math | `sqrt`, `pow`, `sin`, `cos`, `abs`, `min`, `max` |
| Strings | `len`, `upper`, `lower`, `trim`, `replace` |
| Arrays | `array_len`, `array_get`, `array_push`, `array_slice` |
| Maps | `map_get`, `map_set`, `map_keys`, `map_merge` |
| File I/O | `read_file`, `write_file`, `file_exists` |
| Type | `type`, `str`, `to_int`, `to_float` |

See the [Standard Library](standard-library.md) reference for the complete list.

## Module Best Practices

### Single Responsibility

Each module should focus on one area:

```astra
// Good: Focused module
// modules/validation.astra
fn is_valid_email(email: string) -> bool {
    return contains(email, "@")
}

fn is_valid_phone(phone: string) -> bool {
    return len(phone) == 10 and isdigit(phone)
}
```

### Clear Naming

Use descriptive module names:

```
modules/
├── user_auth.astra       // Authentication logic
├── data_validation.astra // Input validation
├── file_utils.astra      // File operations
└── http_client.astra     // HTTP requests
```

### Avoid Circular Dependencies

Don't create circular imports between modules:

```astra
// Bad: Circular dependency
// module_a.astra imports from module_b
// module_b.astra imports from module_a

// Good: Extract shared code to a third module
// shared.astra - common utilities
// module_a.astra - imports from shared
// module_b.astra - imports from shared
```

### Prefer Explicit Imports

Import only what you need:

```astra
// Good: Explicit imports
from math_utils import square, cube

// Avoid: Wildcard imports make dependencies unclear
from math_utils import *
```

## Creating Reusable Modules

### Example: String Utilities

```astra
// modules/string_utils.astra

fn is_empty(s: string) -> bool {
    return len(s) == 0
}

fn is_blank(s: string) -> bool {
    return len(trim(s)) == 0
}

fn truncate(s: string, max_len: int) -> string {
    if len(s) <= max_len {
        return s
    }
    return substr(s, 0, max_len - 3) + "..."
}

fn capitalize_words(s: string) -> string {
    return title(s)
}
```

### Example: Data Validation

```astra
// modules/validation.astra

fn is_valid_email(email: string) -> bool {
    if len(email) < 5 {
        return false
    }
    if not contains(email, "@") {
        return false
    }
    if not contains(email, ".") {
        return false
    }
    return true
}

fn is_valid_age(age: int) -> bool {
    return age >= 0 and age <= 150
}

fn is_valid_username(username: string) -> bool {
    if len(username) < 3 {
        return false
    }
    if len(username) > 20 {
        return false
    }
    return isalnum(username)
}
```

### Using Your Modules

```astra
// main.astra
from string_utils import truncate, is_blank
from validation import is_valid_email, is_valid_username

let email = "alice@example.com"
let username = "alice123"

if is_valid_email(email) {
    print("Valid email!")
}

if is_valid_username(username) {
    print("Valid username!")
}

let long_text = "This is a very long string that needs truncation"
print(truncate(long_text, 20))  // "This is a very lo..."
```

## Module Loading

Astra searches for modules in this order:

1. `modules/` directory relative to the current file
2. Standard library (built-in)

### File Resolution

```astra
import math_utils
// Looks for: modules/math_utils.astra

import data.formats
// Looks for: modules/data/formats.astra
```

---

[← Types](types.md) | [Standard Library →](standard-library.md)
