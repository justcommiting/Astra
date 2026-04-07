# Standard Library Reference

Astra includes a comprehensive standard library with commonly needed functions. All functions are globally available without importing.

## Math Functions

### Basic Math

| Function | Description | Example |
|----------|-------------|---------|
| `abs(x)` | Absolute value | `abs(-5)` → `5` |
| `min(a, b, ...)` | Minimum value | `min(3, 1, 4)` → `1` |
| `max(a, b, ...)` | Maximum value | `max(3, 1, 4)` → `4` |
| `clamp(x, low, high)` | Clamp value to range | `clamp(15, 0, 10)` → `10` |
| `sign(x)` | Sign of number (-1, 0, or 1) | `sign(-10)` → `-1` |

### Trigonometry

| Function | Description | Example |
|----------|-------------|---------|
| `sin(x)` | Sine (radians) | `sin(0)` → `0.0` |
| `cos(x)` | Cosine (radians) | `cos(0)` → `1.0` |
| `tan(x)` | Tangent (radians) | `tan(0)` → `0.0` |
| `asin(x)` | Arc sine | `asin(0)` → `0.0` |
| `acos(x)` | Arc cosine | `acos(1)` → `0.0` |
| `atan(x)` | Arc tangent | `atan(0)` → `0.0` |
| `PI()` | Pi constant | `PI()` → `3.14159...` |

### Exponential and Logarithmic

| Function | Description | Example |
|----------|-------------|---------|
| `pow(base, exp)` | Exponentiation | `pow(2, 10)` → `1024.0` |
| `sqrt(x)` | Square root | `sqrt(16)` → `4.0` |
| `exp(x)` | e^x | `exp(1)` → `2.718...` |
| `log(x)` | Natural logarithm | `log(E())` → `1.0` |
| `log10(x)` | Base-10 logarithm | `log10(100)` → `2.0` |
| `E()` | Euler's number | `E()` → `2.718...` |

### Rounding

| Function | Description | Example |
|----------|-------------|---------|
| `floor(x)` | Round down | `floor(3.7)` → `3` |
| `ceil(x)` | Round up | `ceil(3.2)` → `4` |
| `round(x)` | Round to nearest | `round(3.5)` → `4` |
| `trunc(x)` | Truncate decimal | `trunc(-3.7)` → `-3` |

### Usage Examples

```astra
// Calculate distance between two points
fn distance(x1: float, y1: float, x2: float, y2: float) -> float {
    let dx = x2 - x1
    let dy = y2 - y1
    return sqrt(dx * dx + dy * dy)
}

print(distance(0.0, 0.0, 3.0, 4.0))  // 5.0

// Calculate circle area
fn circle_area(radius: float) -> float {
    return PI() * radius * radius
}

print(circle_area(5.0))  // 78.53981...
```

## String Functions

### Length and Access

| Function | Description | Example |
|----------|-------------|---------|
| `len(s)` | String length | `len("hello")` → `5` |
| `char_at(s, i)` | Character at index | `char_at("hello", 0)` → `"h"` |

### Case Conversion

| Function | Description | Example |
|----------|-------------|---------|
| `upper(s)` | To uppercase | `upper("hello")` → `"HELLO"` |
| `lower(s)` | To lowercase | `lower("HELLO")` → `"hello"` |
| `capitalize(s)` | Capitalize first | `capitalize("hello")` → `"Hello"` |
| `title(s)` | Title case | `title("hello world")` → `"Hello World"` |

### Trimming

| Function | Description | Example |
|----------|-------------|---------|
| `trim(s)` | Trim both ends | `trim("  hi  ")` → `"hi"` |
| `ltrim(s)` | Trim left | `ltrim("  hi  ")` → `"hi  "` |
| `rtrim(s)` | Trim right | `rtrim("  hi  ")` → `"  hi"` |

### Search

| Function | Description | Example |
|----------|-------------|---------|
| `contains(s, sub)` | Contains substring | `contains("hello", "ll")` → `true` |
| `startswith(s, prefix)` | Starts with | `startswith("hello", "he")` → `true` |
| `endswith(s, suffix)` | Ends with | `endswith("hello", "lo")` → `true` |
| `find(s, sub)` | Find index (-1 if not found) | `find("hello", "l")` → `2` |

### Modification

| Function | Description | Example |
|----------|-------------|---------|
| `replace(s, old, new)` | Replace all occurrences | `replace("hello", "l", "L")` → `"heLLo"` |
| `substr(s, start, len)` | Extract substring | `substr("hello", 1, 3)` → `"ell"` |
| `reverse(s)` | Reverse string | `reverse("hello")` → `"olleh"` |
| `repeat(s, n)` | Repeat n times | `repeat("ab", 3)` → `"ababab"` |

### Padding

| Function | Description | Example |
|----------|-------------|---------|
| `lpad(s, len, pad)` | Left pad | `lpad("5", 3, "0")` → `"005"` |
| `rpad(s, len, pad)` | Right pad | `rpad("hi", 5, ".")` → `"hi..."` |

### Type Checking

| Function | Description | Example |
|----------|-------------|---------|
| `isdigit(s)` | All digits | `isdigit("123")` → `true` |
| `isalpha(s)` | All letters | `isalpha("abc")` → `true` |
| `isalnum(s)` | All alphanumeric | `isalnum("abc123")` → `true` |
| `isspace(s)` | All whitespace | `isspace("   ")` → `true` |

### Character Conversion

| Function | Description | Example |
|----------|-------------|---------|
| `ord(c)` | Character to ASCII code | `ord("A")` → `65` |
| `chr(n)` | ASCII code to character | `chr(65)` → `"A"` |

### Usage Examples

```astra
// Validate email format (basic)
fn is_email(s: string) -> bool {
    return contains(s, "@") and contains(s, ".")
}

// Format name
fn format_name(first: string, last: string) -> string {
    return capitalize(lower(first)) + " " + upper(last)
}

print(format_name("ALICE", "smith"))  // "Alice SMITH"
```

## Array Functions

### Access and Information

| Function | Description | Example |
|----------|-------------|---------|
| `array_len(arr)` | Array length | `array_len([1,2,3])` → `3` |
| `array_get(arr, i)` | Get element (bounds-checked) | `array_get([1,2,3], 0)` → `1` |
| `array_get_or(arr, i, default)` | Get with default | `array_get_or([1,2], 5, -1)` → `-1` |

### Modification (returns new array)

| Function | Description | Example |
|----------|-------------|---------|
| `array_push(arr, val)` | Add to end | `array_push([1,2], 3)` → `[1,2,3]` |
| `array_pop(arr)` | Remove from end | `array_pop([1,2,3])` → `[1,2]` |
| `array_set(arr, i, val)` | Set at index | `array_set([1,2,3], 1, 9)` → `[1,9,3]` |

### Slicing and Combining

| Function | Description | Example |
|----------|-------------|---------|
| `array_slice(arr, start, end)` | Extract slice | `array_slice([0,1,2,3], 1, 3)` → `[1,2]` |
| `array_concat(a, b)` | Concatenate arrays | `array_concat([1,2], [3,4])` → `[1,2,3,4]` |

### Search

| Function | Description | Example |
|----------|-------------|---------|
| `array_contains(arr, val)` | Check if contains | `array_contains([1,2,3], 2)` → `true` |
| `array_find(arr, val)` | Find index (-1 if not found) | `array_find([1,2,3], 2)` → `1` |

### Transformation

| Function | Description | Example |
|----------|-------------|---------|
| `array_reverse(arr)` | Reverse array | `array_reverse([1,2,3])` → `[3,2,1]` |
| `array_join(arr, sep)` | Join to string | `array_join([1,2,3], ",")` → `"1,2,3"` |

### Usage Examples

```astra
// Find maximum in array
fn find_max(arr: array) -> int {
    var max_val = array_get(arr, 0)
    for i in range(1, array_len(arr)) {
        let val = array_get(arr, i)
        if val > max_val {
            max_val = val
        }
    }
    return max_val
}

let nums = array(3, 1, 4, 1, 5, 9)
print(find_max(nums))  // 9
```

## Map Functions

### Creation

| Function | Description | Example |
|----------|-------------|---------|
| `map()` | Create empty map | `map()` → `{}` |
| `map_from(k1, v1, ...)` | Create with entries | `map_from("a", 1)` → `{"a": 1}` |

### Access

| Function | Description | Example |
|----------|-------------|---------|
| `map_get(m, key)` | Get value (throws if missing) | `map_get(m, "a")` |
| `map_get_or(m, key, default)` | Get with default | `map_get_or(m, "x", 0)` |
| `map_has(m, key)` | Check key exists | `map_has(m, "a")` → `true/false` |

### Modification (returns new map)

| Function | Description | Example |
|----------|-------------|---------|
| `map_set(m, key, val)` | Set entry | `map_set(m, "b", 2)` |
| `map_remove(m, key)` | Remove entry | `map_remove(m, "a")` |
| `map_clear(m)` | Remove all entries | `map_clear(m)` |
| `map_merge(m1, m2)` | Merge maps (m2 overrides) | `map_merge(m1, m2)` |

### Information

| Function | Description | Example |
|----------|-------------|---------|
| `map_len(m)` | Number of entries | `map_len(m)` → `3` |
| `map_empty(m)` | Check if empty | `map_empty(m)` → `true/false` |
| `map_keys(m)` | Get all keys | `map_keys(m)` → `["a", "b"]` |
| `map_values(m)` | Get all values | `map_values(m)` → `[1, 2]` |
| `map_entries(m)` | Get key-value pairs | `map_entries(m)` |

### Usage Examples

```astra
// Count word frequencies
fn word_count(words: array) -> map {
    var counts = map()
    for i in range(array_len(words)) {
        let word = array_get(words, i)
        let count = map_get_or(counts, word, 0)
        counts = map_set(counts, word, count + 1)
    }
    return counts
}
```

## File I/O Functions

### Reading

| Function | Description | Example |
|----------|-------------|---------|
| `read_file(path)` | Read entire file | `read_file("data.txt")` |
| `read_lines(path)` | Read as array of lines | `read_lines("data.txt")` |

### Writing

| Function | Description | Example |
|----------|-------------|---------|
| `write_file(path, content)` | Write to file | `write_file("out.txt", "Hello")` |
| `append_file(path, content)` | Append to file | `append_file("log.txt", "Entry\n")` |

### Usage Examples

```astra
// Read and process a file
let content = read_file("input.txt")
let processed = upper(content)
write_file("output.txt", processed)

// Log messages
fn log(message: string) {
    let timestamp = "2024-01-01"  // Would use real timestamp
    append_file("app.log", timestamp + ": " + message + "\n")
}
```

## Filesystem Functions

### Path Checking

| Function | Description | Example |
|----------|-------------|---------|
| `file_exists(path)` | Check if path exists | `file_exists("data.txt")` → `true/false` |
| `is_file(path)` | Check if is file | `is_file("data.txt")` → `true/false` |
| `is_dir(path)` | Check if is directory | `is_dir("folder")` → `true/false` |

### File Operations

| Function | Description | Example |
|----------|-------------|---------|
| `file_size(path)` | Get file size (bytes) | `file_size("data.txt")` |
| `delete_file(path)` | Delete file | `delete_file("old.txt")` |
| `copy_file(src, dst)` | Copy file | `copy_file("a.txt", "b.txt")` |
| `rename_path(old, new)` | Rename file/directory | `rename_path("old.txt", "new.txt")` |

### Directory Operations

| Function | Description | Example |
|----------|-------------|---------|
| `create_dir(path)` | Create directory | `create_dir("new_folder")` |
| `list_dir(path)` | List directory contents | `list_dir(".")` → `[...]` |
| `current_dir()` | Get current directory | `current_dir()` |

### Path Manipulation

| Function | Description | Example |
|----------|-------------|---------|
| `join_path(...)` | Join path components | `join_path("/home", "user")` → `"/home/user"` |
| `get_filename(path)` | Extract filename | `get_filename("/a/b.txt")` → `"b.txt"` |
| `get_extension(path)` | Extract extension | `get_extension("file.txt")` → `".txt"` |
| `get_parent(path)` | Get parent directory | `get_parent("/a/b/c")` → `"/a/b"` |

## Type Functions

| Function | Description | Example |
|----------|-------------|---------|
| `type(x)` | Get type name | `type(42)` → `"int"` |
| `str(x)` | Convert to string | `str(42)` → `"42"` |
| `to_int(s)` | Parse string to int | `to_int("42")` → `42` |
| `to_float(s)` | Parse string to float | `to_float("3.14")` → `3.14` |

## Utility Functions

| Function | Description | Example |
|----------|-------------|---------|
| `print(...)` | Print to stdout | `print("Hello")` |
| `sleep_ms(ms)` | Sleep for milliseconds | `sleep_ms(1000)` |

## Concurrency Functions

| Function | Description | Example |
|----------|-------------|---------|
| `message(val)` | Wrap value as message | `message(42)` |
| `unwrap(msg)` | Unwrap message value | `unwrap(msg)` → `42` |
| `atomic_inc(val)` | Atomic increment | `atomic_inc(5)` → `6` |
| `atomic_dec(val)` | Atomic decrement | `atomic_dec(5)` → `4` |
| `cas(ptr, old, new)` | Compare-and-swap | `cas(ref, 5, 6)` |

---

[← Modules](modules.md) | [Back to Documentation](README.md)
