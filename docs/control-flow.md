# Control Flow

Astra provides several control flow constructs: conditionals, loops, and pattern matching.

## Conditionals

### If Statement

The basic `if` statement:

```astra
let temperature = 25

if temperature > 30 {
    print("It's hot!")
}
```

### If-Else

Add an `else` clause for alternative behavior:

```astra
let age = 17

if age >= 18 {
    print("You can vote")
} else {
    print("You cannot vote yet")
}
```

### If-Elif-Else

Chain multiple conditions with `elif`:

```astra
let score = 85

if score >= 90 {
    print("Grade: A")
} elif score >= 80 {
    print("Grade: B")
} elif score >= 70 {
    print("Grade: C")
} elif score >= 60 {
    print("Grade: D")
} else {
    print("Grade: F")
}
```

### Nested Conditionals

Conditionals can be nested:

```astra
let x = 10
let y = 20

if x > 0 {
    print("x is positive")
    if y > x {
        print("y is greater than x")
    }
}
```

### Logical Operators in Conditions

Combine conditions using `and`, `or`, and `not`:

```astra
let age = 25
let has_license = true

if age >= 18 and has_license {
    print("Can drive!")
}

let is_weekend = true
let is_holiday = false

if is_weekend or is_holiday {
    print("Day off!")
}

let is_raining = false

if not is_raining {
    print("No umbrella needed")
}
```

## Loops

### While Loop

Repeat while a condition is true:

```astra
var i = 0
while i < 5 {
    print(i)
    i = i + 1
}
// Output: 0, 1, 2, 3, 4
```

### For Loop with Range

The most common loop pattern uses `range()`:

```astra
// range(end) - 0 to end-1
for i in range(5) {
    print(i)
}
// Output: 0, 1, 2, 3, 4

// range(start, end) - start to end-1
for i in range(5, 10) {
    print(i)
}
// Output: 5, 6, 7, 8, 9

// range(start, end, step) - with custom step
for i in range(0, 10, 2) {
    print(i)
}
// Output: 0, 2, 4, 6, 8
```

### For Loop over Strings

Iterate over characters in a string:

```astra
for c in "Hello" {
    print(c)
}
// Output:
// H
// e
// l
// l
// o
```

### Break Statement

Exit a loop early with `break`:

```astra
for i in range(10) {
    if i == 5 {
        break
    }
    print(i)
}
// Output: 0, 1, 2, 3, 4
```

### Continue Statement

Skip to the next iteration with `continue`:

```astra
for i in range(10) {
    if i % 2 == 0 {
        continue  // Skip even numbers
    }
    print(i)
}
// Output: 1, 3, 5, 7, 9
```

### Nested Loops

Loops can be nested for multi-dimensional iteration:

```astra
// Multiplication table
for i in range(1, 4) {
    for j in range(1, 4) {
        print(str(i) + " x " + str(j) + " = " + str(i * j))
    }
}
```

## Pattern Matching

The `match` expression provides powerful pattern matching.

### Basic Pattern Matching

Match against literal values:

```astra
fn describe_number(n: int) -> string {
    return match n {
        0 => "zero",
        1 => "one",
        2 => "two",
        _ => "many"  // Wildcard catches everything else
    }
}

print(describe_number(0))   // "zero"
print(describe_number(1))   // "one"
print(describe_number(42))  // "many"
```

### String Pattern Matching

```astra
fn greet(name: string) -> string {
    return match name {
        "Alice" => "Hello, Admin!",
        "Bob" => "Hello, User!",
        _ => "Hello, Guest!"
    }
}
```

### Pattern Matching with Guards

Add conditions to patterns using `if`:

```astra
fn classify(value: int) -> string {
    return match value {
        n if n < 0 => "negative",
        n if n == 0 => "zero",
        n if n > 100 => "large",
        _ => "normal positive"
    }
}

print(classify(-5))   // "negative"
print(classify(0))    // "zero"
print(classify(50))   // "normal positive"
print(classify(200))  // "large"
```

### Variable Binding in Patterns

Bind matched values to variables:

```astra
fn describe_value(val: int) -> string {
    return match val {
        0 => "zero",
        n if n > 0 => "positive: " + str(n),
        n => "negative: " + str(n)
    }
}
```

### Array Destructuring

Match and destructure arrays:

```astra
let point = [10, 20]

let description = match point {
    [0, 0] => "origin",
    [x, 0] => "on x-axis at " + str(x),
    [0, y] => "on y-axis at " + str(y),
    [x, y] => "at (" + str(x) + ", " + str(y) + ")"
}

print(description)  // "at (10, 20)"
```

## Common Patterns

### FizzBuzz

```astra
for n in range(1, 21) {
    let fizz = (n % 3) == 0
    let buzz = (n % 5) == 0
    
    if fizz and buzz {
        print("FizzBuzz")
    } elif fizz {
        print("Fizz")
    } elif buzz {
        print("Buzz")
    } else {
        print(n)
    }
}
```

### Sum of Numbers

```astra
var sum = 0
for i in range(1, 101) {
    sum = sum + i
}
print("Sum of 1-100: " + str(sum))  // 5050
```

### Find Maximum

```astra
let numbers = array(3, 7, 2, 9, 1, 5)
var max_val = array_get(numbers, 0)

for i in range(1, array_len(numbers)) {
    let num = array_get(numbers, i)
    if num > max_val {
        max_val = num
    }
}
print("Maximum: " + str(max_val))  // 9
```

---

[← Language Basics](language-basics.md) | [Functions →](functions.md)
