# Memory Management

Astra provides automatic, memory-safe memory management without garbage collection pauses. This guide explains how memory works in Astra.

## Overview

Astra achieves memory safety through two complementary mechanisms:

1. **Region-Based Memory Management** — For stack allocations with deterministic cleanup
2. **Automatic Reference Counting (ARC)** — For heap-allocated objects like strings and arrays

This combination provides:

- ✅ **No manual memory management** — You never call `free()` or `delete`
- ✅ **No garbage collection pauses** — Predictable performance
- ✅ **Deterministic cleanup** — Resources freed at known points
- ✅ **Memory safety** — No dangling pointers or use-after-free bugs

## Region-Based Memory Management

Regions provide explicit control over allocation lifetimes.

### Basic Regions

Use `region { }` blocks to define memory regions:

```astra
// Variables outside regions live for the program's duration
let global_value = 100

region {
    // Variables here are stack-allocated
    let x = 200
    let y = 300
    print(x + y)  // 500
}
// x and y are automatically freed here
// global_value is still accessible
```

### Nested Regions

Regions can be nested, with inner regions freed before outer ones:

```astra
region {
    let outer = 10
    print("outer = " + str(outer))
    
    region {
        let inner = 20
        print("inner = " + str(inner))
        print("can access outer = " + str(outer))
    }
    // inner is freed here
    
    print("back to outer region")
}
// outer is freed here
```

### Accessing Outer Variables

Code inside a region can access variables from outer scopes:

```astra
var result = 0

region {
    let x = 100
    let y = 200
    result = x + y  // Write to outer variable
}

print(result)  // 300 - result is still valid
```

### Benefits of Regions

| Benefit | Description |
|---------|-------------|
| **O(1) allocation** | Bump pointer allocation |
| **O(1) mass deallocation** | Free entire region at once |
| **No fragmentation** | Arena is freed as a unit |
| **Predictable** | Memory freed at scope exit |

## Automatic Reference Counting (ARC)

Heap-allocated objects (strings, arrays, functions) use ARC.

### How ARC Works

1. Each object has a reference count
2. When you create or copy a reference, the count increases
3. When a reference goes out of scope, the count decreases
4. When the count reaches zero, the object is freed

```astra
let name = "Alice"  // String created, refcount = 1
let copy = name     // Same string, refcount = 2
// ... use both variables ...
// When copy goes out of scope, refcount = 1
// When name goes out of scope, refcount = 0, string is freed
```

### Copy-on-Write Semantics

Astra uses copy-on-write for efficient shared data:

```astra
let arr1 = array(1, 2, 3)  // Array created
let arr2 = arr1            // arr2 shares the same data (cheap)

// Modifications create new arrays (no shared mutation)
let arr3 = array_push(arr1, 4)  // New array created
print(arr1)  // [1, 2, 3] - unchanged
print(arr3)  // [1, 2, 3, 4] - new array
```

### Thread-Safe Reference Counting

ARC in Astra uses atomic operations for the reference counting mechanism:

- Reference counts use atomic integers
- Reference counting operations are safe for concurrent access
- This prevents data races in the reference counting mechanism itself

> **Note:** While ARC operations are thread-safe, user code must still follow Astra's concurrency guidelines (using channels and message passing) to avoid data races in application logic.

## Memory Safety Guarantees

Astra provides several safety guarantees:

### No Null Pointer Dereference

The `none` type is distinct from other types, preventing null pointer issues:

```astra
let value = none
// Operations on none are type-checked
print(type(value))  // "none"
```

### No Use-After-Free

Region-based allocation ensures references cannot outlive their data:

```astra
region {
    let data = "temporary"
    // data is only accessible inside this region
}
// No way to access data here - it's out of scope
```

### No Double-Free

ARC and regions automatically manage deallocation:

```astra
let arr = array(1, 2, 3)
// The array is freed exactly once when arr goes out of scope
// You cannot manually free it again
```

### No Buffer Overflows

All array access is bounds-checked:

```astra
let arr = array(1, 2, 3, 4, 5)

print(array_get(arr, 0))   // Safe: returns 1
print(array_get(arr, -1))  // Safe: returns 5 (last element)

// array_get(arr, 100)  // Would throw IndexOutOfBoundsError

// Use safe alternatives for graceful handling
let value = array_get_or(arr, 100, -1)  // Returns -1 (default)
```

### No Data Races

Astra uses message passing for safe concurrency:

```astra
// Wrap values as messages for safe passing
let msg = message(42)
let value = unwrap(msg)

// Atomic operations for counters
let counter = atomic_inc(5)  // 6
```

## Memory Model Summary

| Allocation Type | Management | When Freed |
|-----------------|------------|------------|
| Local variables | Region | End of region/scope |
| Integers/Floats | Stack | End of scope |
| Strings | ARC | When refcount = 0 |
| Arrays | ARC | When refcount = 0 |
| Functions | ARC | When refcount = 0 |

## Best Practices

### Use Regions for Temporary Data

```astra
fn process_large_data() {
    region {
        // Temporary data allocated here
        let temp = array(1, 2, 3, 4, 5)
        let processed = transform(temp)
        save_result(processed)
    }
    // All temporary data freed immediately
}
```

### Prefer Immutable Bindings

```astra
// Good: immutable by default
let data = load_data()
let result = process(data)

// Only use var when needed
var counter = 0
while counter < 10 {
    counter = counter + 1
}
```

### Let ARC Handle Heap Objects

You don't need to think about memory management for strings and arrays:

```astra
fn create_greeting(name: string) -> string {
    return "Hello, " + name + "!"  // ARC handles the new string
}

let greeting = create_greeting("World")
// greeting is automatically freed when it goes out of scope
```

---

[← Functions](functions.md) | [Data Structures →](data-structures.md)
