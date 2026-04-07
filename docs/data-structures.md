# Data Structures

Astra provides built-in data structures with memory-safe operations: arrays, maps, and strings.

## Arrays

Arrays are ordered, indexable collections with bounds-checked access.

### Creating Arrays

```astra
# Using array() function
let numbers = array(1, 2, 3, 4, 5)

# Using array literal syntax
let fruits = ["apple", "banana", "cherry"]

# Empty array
let empty = array()
```

### Array Access

All access is bounds-checked for safety:

```astra
let arr = array(10, 20, 30, 40, 50)

# Positive indices (0-based)
print(array_get(arr, 0))   # 10
print(array_get(arr, 2))   # 30

# Negative indices (from end)
print(array_get(arr, -1))  # 50 (last element)
print(array_get(arr, -2))  # 40 (second to last)

# Safe access with default value
print(array_get_or(arr, 100, -1))  # -1 (out of bounds returns default)
```

### Array Length

```astra
let arr = array(1, 2, 3, 4, 5)
print(array_len(arr))  # 5

let empty = array()
print(array_len(empty))  # 0
```

### Array Modification (Immutable)

Arrays use immutable semantics—modifications return new arrays:

```astra
let arr = array(1, 2, 3)

# Push adds element to end (returns new array)
let arr2 = array_push(arr, 4)
print(arr)   # [1, 2, 3] - unchanged
print(arr2)  # [1, 2, 3, 4]

# Pop removes last element (returns new array)
let arr3 = array_pop(arr2)
print(arr3)  # [1, 2, 3]

# Set element at index (returns new array)
let arr4 = array_set(arr, 1, 99)
print(arr4)  # [1, 99, 3]
```

### Array Slicing

```astra
let arr = array(0, 1, 2, 3, 4, 5)

# Slice from index 1 to 4 (exclusive)
let slice = array_slice(arr, 1, 4)
print(slice)  # [1, 2, 3]

# Slice from index 2 to end
let rest = array_slice(arr, 2, array_len(arr))
print(rest)  # [2, 3, 4, 5]
```

### Array Search

```astra
let arr = array("apple", "banana", "cherry")

# Check if array contains value
print(array_contains(arr, "banana"))  # true
print(array_contains(arr, "grape"))   # false

# Find index of value (-1 if not found)
print(array_find(arr, "cherry"))  # 2
print(array_find(arr, "grape"))   # -1
```

### Array Transformation

```astra
let arr = array(1, 2, 3, 4, 5)

# Reverse array
let reversed = array_reverse(arr)
print(reversed)  # [5, 4, 3, 2, 1]

# Join array elements into string
let joined = array_join(arr, ", ")
print(joined)  # "1, 2, 3, 4, 5"
```

### Iterating Arrays

```astra
let arr = array("a", "b", "c")

# Using index-based loop
for i in range(array_len(arr)) {
    print(str(i) + ": " + array_get(arr, i))
}
# Output:
# 0: a
# 1: b
# 2: c
```

## Maps (Dictionaries)

Maps are key-value collections with efficient lookup.

### Creating Maps

```astra
# Empty map
let empty = map()

# Map with initial values
let person = map_from("name", "Alice", "age", 30, "city", "NYC")

# Map literal syntax
let config = {
    "host": "localhost",
    "port": 5432,
    "debug": true
}
```

### Map Access

```astra
let person = map_from("name", "Alice", "age", 30)

# Get value (throws KeyError if missing)
let name = map_get(person, "name")  # "Alice"

# Get with default value (safe)
let job = map_get_or(person, "job", "Unknown")  # "Unknown"

# Check if key exists
print(map_has(person, "name"))   # true
print(map_has(person, "email"))  # false
```

### Map Modification (Immutable)

Maps use immutable semantics:

```astra
let person = map_from("name", "Alice", "age", 30)

# Set value (returns new map)
let updated = map_set(person, "job", "Engineer")
print(person)   # Original unchanged
print(updated)  # Includes "job"

# Remove key (returns new map)
let smaller = map_remove(updated, "age")
print(smaller)  # Has "name" and "job", no "age"
```

### Map Information

```astra
let person = map_from("name", "Alice", "age", 30, "city", "NYC")

# Length
print(map_len(person))    # 3

# Check if empty
print(map_empty(person))  # false
print(map_empty(map()))   # true

# Get all keys
let keys = map_keys(person)
print(keys)  # ["name", "age", "city"]

# Get all values
let values = map_values(person)
print(values)  # ["Alice", 30, "NYC"]

# Get all entries as array of [key, value] pairs
let entries = map_entries(person)
```

### Map Operations

```astra
let map1 = map_from("a", 1, "b", 2)
let map2 = map_from("b", 3, "c", 4)

# Merge maps (second overrides first)
let merged = map_merge(map1, map2)
print(merged)  # {"a": 1, "b": 3, "c": 4}

# Clear all entries
let cleared = map_clear(merged)
print(map_len(cleared))  # 0
```

## Strings

Strings are UTF-8 encoded text sequences.

### String Basics

```astra
let greeting = "Hello, World!"

# Length
print(len(greeting))  # 13

# Character access
print(char_at(greeting, 0))   # "H"
print(char_at(greeting, -1))  # "!"

# Concatenation
let full = "Hello" + ", " + "World!"
```

### String Case Conversion

```astra
print(upper("hello"))        # "HELLO"
print(lower("HELLO"))        # "hello"
print(capitalize("hello"))   # "Hello"
print(title("hello world"))  # "Hello World"
```

### String Trimming

```astra
let padded = "   hello   "

print(trim(padded))   # "hello"
print(ltrim(padded))  # "hello   "
print(rtrim(padded))  # "   hello"
```

### String Search

```astra
let text = "The quick brown fox"

print(contains(text, "quick"))     # true
print(startswith(text, "The"))     # true
print(endswith(text, "fox"))       # true
print(find(text, "quick"))         # 4 (index)
print(find(text, "slow"))          # -1 (not found)
```

### String Modification

```astra
print(replace("hello", "l", "L"))        # "heLLo"
print(substr("hello world", 0, 5))       # "hello"
print(reverse("hello"))                   # "olleh"
print(repeat("ab", 3))                    # "ababab"
```

### String Padding

```astra
print(lpad("5", 3, "0"))    # "005"
print(rpad("hi", 5, "."))   # "hi..."
```

### String Type Checking

```astra
print(isdigit("123"))      # true
print(isdigit("12a"))      # false
print(isalpha("abc"))      # true
print(isalnum("abc123"))   # true
print(isspace("   "))      # true
```

### Iterating Strings

```astra
for c in "Hello" {
    print(c)
}
# Output: H, e, l, l, o
```

## Working with Data Structures

### Array of Maps

```astra
let users = array(
    map_from("name", "Alice", "age", 30),
    map_from("name", "Bob", "age", 25),
    map_from("name", "Charlie", "age", 35)
)

for i in range(array_len(users)) {
    let user = array_get(users, i)
    let name = map_get(user, "name")
    let age = map_get(user, "age")
    print(name + " is " + str(age) + " years old")
}
```

### Map with Array Values

```astra
let inventory = map_from(
    "fruits", array("apple", "banana", "cherry"),
    "vegetables", array("carrot", "broccoli"),
    "dairy", array("milk", "cheese", "yogurt")
)

let fruits = map_get(inventory, "fruits")
print("First fruit: " + array_get(fruits, 0))  # "apple"
```

### Processing Collections

```astra
# Sum all numbers in array
fn sum_array(arr: array) -> int {
    var total = 0
    for i in range(array_len(arr)) {
        total = total + array_get(arr, i)
    }
    return total
}

let numbers = array(1, 2, 3, 4, 5)
print("Sum: " + str(sum_array(numbers)))  # Sum: 15
```

---

[← Memory Management](memory-management.md) | [Types →](types.md)
