# Functions

Functions in Astra are first-class citizens that support generics and async/await patterns.

## Basic Functions

### Function Declaration

Use `fn` to declare a function:

```astra
fn greet() {
    print("Hello!")
}

greet()  // Call the function
```

### Parameters

Functions can take parameters with type annotations:

```astra
fn greet(name: string) {
    print("Hello, " + name + "!")
}

greet("Alice")  // Output: Hello, Alice!
```

### Multiple Parameters

```astra
fn add(a: int, b: int) {
    print(a + b)
}

add(3, 5)  // Output: 8
```

### Return Values

Specify return type with `->`:

```astra
fn add(a: int, b: int) -> int {
    return a + b
}

let result = add(3, 5)
print(result)  // Output: 8
```

### Return Type Inference

For simple functions, the return type can be inferred:

```astra
fn double(x: int) -> int {
    return x * 2
}
```

## Recursion

Functions can call themselves:

```astra
fn factorial(n: int) -> int {
    if n <= 1 {
        return 1
    }
    return n * factorial(n - 1)
}

print(factorial(5))  // Output: 120
```

```astra
fn fibonacci(n: int) -> int {
    if n < 2 {
        return n
    }
    return fibonacci(n - 1) + fibonacci(n - 2)
}

for i in range(10) {
    print("fib(" + str(i) + ") = " + str(fibonacci(i)))
}
```

## Generic Functions

Astra supports generic type parameters for flexible, reusable functions.

### Single Type Parameter

```astra
fn identity<T>(x: T) -> T {
    return x
}

print(identity(42))       // 42
print(identity("hello"))  // hello
print(identity(true))     // true
```

### Multiple Type Parameters

```astra
fn make_pair<A, B>(first: A, second: B) -> array {
    return array(first, second)
}

let pair = make_pair("name", 42)
print(pair)  // ["name", 42]
```

### Generic Utility Functions

```astra
fn swap<T>(arr: array) -> array {
    if array_len(arr) >= 2 {
        let first = array_get(arr, 0)
        let second = array_get(arr, 1)
        return array(second, first)
    }
    return arr
}

let items = [1, 2]
print(swap(items))  // [2, 1]
```

```astra
fn default_value<T>(x: T, default: T) -> T {
    if x {
        return x
    }
    return default
}

print(default_value(5, 10))  // 5
print(default_value(0, 10))  // 10
```

## Async Functions

Astra supports async/await syntax for asynchronous operations.

> **Note:** The current implementation executes async functions synchronously. A full async runtime with event loop integration is planned for future releases.

### Async Function Declaration

Use `async fn` to declare an async function:

```astra
async fn fetch_data(url: string) -> string {
    sleep_ms(100)  // Simulate network delay
    return "Data from " + url
}
```

### Await Expression

Use `await` to wait for an async function's result:

```astra
async fn main() {
    let data = await fetch_data("http://api.example.com")
    print(data)
}
```

### Spawn for Concurrent Tasks

Use `spawn` to create concurrent tasks:

```astra
async fn compute(n: int) -> int {
    sleep_ms(50)
    return n * n
}

// Spawn multiple tasks
let task1 = spawn compute(5)
let task2 = spawn compute(7)
let task3 = spawn compute(9)

print(task1)  // 25
print(task2)  // 49
print(task3)  // 81
```

## Function Patterns

### Guard Functions

```astra
fn is_positive(n: int) -> bool {
    return n > 0
}

fn is_even(n: int) -> bool {
    return n % 2 == 0
}

let x = 4
if is_positive(x) and is_even(x) {
    print("x is positive and even")
}
```

### Factory Functions

```astra
fn create_greeting(prefix: string) -> string {
    return prefix + ", World!"
}

print(create_greeting("Hello"))    // Hello, World!
print(create_greeting("Goodbye"))  // Goodbye, World!
```

### Higher-Order Patterns

Use arrays to return multiple values:

```astra
fn min_max(arr: array) -> array {
    var min_val = array_get(arr, 0)
    var max_val = array_get(arr, 0)
    
    for i in range(1, array_len(arr)) {
        let val = array_get(arr, i)
        if val < min_val {
            min_val = val
        }
        if val > max_val {
            max_val = val
        }
    }
    
    return array(min_val, max_val)
}

let numbers = array(3, 1, 4, 1, 5, 9, 2, 6)
let result = min_max(numbers)
print("Min: " + str(array_get(result, 0)))  // Min: 1
print("Max: " + str(array_get(result, 1)))  // Max: 9
```

## Best Practices

### Keep Functions Small

Each function should do one thing well:

```astra
// Good: Focused functions
fn calculate_area(width: float, height: float) -> float {
    return width * height
}

fn calculate_perimeter(width: float, height: float) -> float {
    return 2 * (width + height)
}
```

### Use Descriptive Names

```astra
// Good: Clear naming
fn is_valid_email(email: string) -> bool {
    return contains(email, "@")
}

// Less clear
fn check(s: string) -> bool {
    return contains(s, "@")
}
```

### Document Complex Functions

```astra
// Calculates the nth Fibonacci number using iteration
// More efficient than recursive implementation for large n
fn fibonacci_iter(n: int) -> int {
    if n < 2 {
        return n
    }
    var a = 0
    var b = 1
    for i in range(2, n + 1) {
        let temp = a + b
        a = b
        b = temp
    }
    return b
}
```

---

[← Control Flow](control-flow.md) | [Memory Management →](memory-management.md)
