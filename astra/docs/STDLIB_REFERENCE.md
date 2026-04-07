# Astra Standard Library Reference

## Overview

The Astra standard library provides essential functionality for common programming tasks. All functions are available by default in every Astra program.

---

## Math Functions

Numerical operations and mathematical functions.

### `abs(x)` → number
Returns the absolute value of x.

```astra
abs(-5)    # 5
abs(3.14)  # 3.14
```

### `min(a, b)` → number
Returns the smaller of two values.

```astra
min(3, 7)   # 3
min(-1, 5)  # -1
```

### `max(a, b)` → number
Returns the larger of two values.

```astra
max(3, 7)   # 7
max(-1, 5)  # 5
```

### `sqrt(x)` → float
Returns the square root of x.

```astra
sqrt(16)    # 4.0
sqrt(2.25)  # 1.5
```

### `pow(base, exponent)` → number
Returns base raised to the power of exponent.

```astra
pow(2, 3)    # 8
pow(10, 2)   # 100
pow(2, -1)   # 0.5
```

### `sin(x)` → float
Returns the sine of x (x in radians).

```astra
sin(0)          # 0.0
sin(3.14159/2)  # ~1.0
```

### `cos(x)` → float
Returns the cosine of x (x in radians).

```astra
cos(0)          # 1.0
cos(3.14159)    # ~-1.0
```

### `tan(x)` → float
Returns the tangent of x (x in radians).

```astra
tan(0)          # 0.0
tan(3.14159/4)  # ~1.0
```

### `log(x)` → float
Returns the natural logarithm of x.

```astra
log(1)     # 0.0
log(2.718) # ~1.0
```

### `log10(x)` → float
Returns the base-10 logarithm of x.

```astra
log10(10)    # 1.0
log10(100)   # 2.0
```

### `floor(x)` → int
Returns the largest integer less than or equal to x.

```astra
floor(3.7)   # 3
floor(-1.2)  # -2
```

### `ceil(x)` → int
Returns the smallest integer greater than or equal to x.

```astra
ceil(3.2)    # 4
ceil(-1.8)   # -1
```

### `round(x)` → int
Returns the nearest integer to x.

```astra
round(3.5)   # 4
round(3.4)   # 3
```

---

## String Functions

String manipulation and processing.

### `len(s)` → int
Returns the length of a string.

```astra
len("hello")  # 5
len("")       # 0
```

### `concat(a, b)` → string
Concatenates two strings.

```astra
concat("Hello, ", "World!")  # "Hello, World!"
```

### `upper(s)` → string
Converts a string to uppercase.

```astra
upper("hello")  # "HELLO"
```

### `lower(s)` → string
Converts a string to lowercase.

```astra
lower("HELLO")  # "hello"
```

### `split(s, delimiter)` → array
Splits a string by delimiter into an array.

```astra
split("a,b,c", ",")  # ["a", "b", "c"]
```

### `join(arr, separator)` → string
Joins an array of strings with a separator.

```astra
join(["a", "b", "c"], "-")  # "a-b-c"
```

### `replace(s, old, new)` → string
Replaces all occurrences of old with new.

```astra
replace("hello world", "world", "Astra")  # "hello Astra"
```

### `substr(s, start, length)` → string
Extracts a substring.

```astra
substr("hello", 1, 3)  # "ell"
```

### `trim(s)` → string
Removes leading and trailing whitespace.

```astra
trim("  hello  ")  # "hello"
```

### `index_of(s, substring)` → int
Returns the index of the first occurrence, or -1 if not found.

```astra
index_of("hello", "ll")  # 2
index_of("hello", "x")   # -1
```

---

## Array Functions

Array manipulation and processing.

### `push(arr, value)`
Appends a value to an array.

```astra
let arr = [1, 2]
push(arr, 3)  # arr is now [1, 2, 3]
```

### `pop(arr)` → value
Removes and returns the last element.

```astra
let arr = [1, 2, 3]
let last = pop(arr)  # 3, arr is now [1, 2]
```

### `insert(arr, index, value)`
Inserts a value at the specified index.

```astra
let arr = [1, 2, 4]
insert(arr, 2, 3)  # arr is now [1, 2, 3, 4]
```

### `remove(arr, index)` → value
Removes and returns the element at index.

```astra
let arr = [1, 2, 3]
remove(arr, 1)  # 2, arr is now [1, 3]
```

### `slice(arr, start, end)` → array
Returns a portion of the array.

```astra
slice([1, 2, 3, 4, 5], 1, 3)  # [2, 3]
```

### `map(arr, fn)` → array
Applies a function to each element.

```astra
map([1, 2, 3], fn(x) => x * 2)  # [2, 4, 6]
```

### `filter(arr, fn)` → array
Keeps elements where fn returns true.

```astra
filter([1, 2, 3, 4], fn(x) => x > 2)  # [3, 4]
```

### `reduce(arr, fn, initial)` → value
Reduces array to a single value.

```astra
reduce([1, 2, 3, 4], fn(acc, x) => acc + x, 0)  # 10
```

### `reverse(arr)` → array
Returns a reversed copy of the array.

```astra
reverse([1, 2, 3])  # [3, 2, 1]
```

### `sort(arr)` → array
Returns a sorted copy of the array.

```astra
sort([3, 1, 2])  # [1, 2, 3]
```

### `contains(arr, value)` → bool
Checks if array contains a value.

```astra
contains([1, 2, 3], 2)  # true
contains([1, 2, 3], 5)  # false
```

---

## Map Functions

Map (dictionary) operations.

### `has(map, key)` → bool
Checks if a key exists in the map.

```astra
has({"a": 1}, "a")  # true
has({"a": 1}, "b")  # false
```

### `keys(map)` → array
Returns all keys as an array.

```astra
keys({"a": 1, "b": 2})  # ["a", "b"]
```

### `values(map)` → array
Returns all values as an array.

```astra
values({"a": 1, "b": 2})  # [1, 2]
```

### `remove(map, key)`
Removes a key from the map.

```astra
let m = {"a": 1, "b": 2}
remove(m, "a")  # m is now {"b": 2}
```

### `merge(a, b)` → map
Merges two maps (b overrides a).

```astra
merge({"a": 1}, {"b": 2})  # {"a": 1, "b": 2}
```

### `size(map)` → int
Returns the number of entries.

```astra
size({"a": 1, "b": 2})  # 2
```

---

## I/O Functions

File input and output.

### `read_file(path)` → string
Reads the entire contents of a file.

```astra
let content = read_file("data.txt")
```

### `write_file(path, data)` → bool
Writes data to a file. Returns true on success.

```astra
write_file("output.txt", "Hello, World!")
```

### `read_lines(path)` → array
Reads a file as an array of lines.

```astra
let lines = read_lines("data.txt")
```

### `write_lines(path, lines)` → bool
Writes an array of lines to a file.

```astra
write_lines("output.txt", ["line 1", "line 2"])
```

### `print(value)`
Prints a value to stdout with a newline.

```astra
print("Hello, World!")
```

---

## Filesystem Functions

File and directory operations.

### `file_exists(path)` → bool
Checks if a file exists.

```astra
file_exists("data.txt")  # true or false
```

### `is_dir(path)` → bool
Checks if a path is a directory.

```astra
is_dir("/tmp")  # true
```

### `list_dir(path)` → array
Lists contents of a directory.

```astra
list_dir(".")  # ["file1.txt", "file2.txt", "subdir"]
```

### `mkdir(path)` → bool
Creates a directory.

```astra
mkdir("new_folder")
```

### `rename(old_path, new_path)` → bool
Renames a file or directory.

```astra
rename("old.txt", "new.txt")
```

### `delete(path)` → bool
Deletes a file or empty directory.

```astra
delete("temp.txt")
```

---

## JSON Functions

JSON parsing and serialization.

### `json_parse(str)` → map
Parses a JSON string into a map.

```astra
let data = json_parse("{\"name\": \"Alice\", \"age\": 30}")
```

### `json_stringify(obj)` → string
Converts a value to a JSON string.

```astra
json_stringify({"name": "Alice", "age": 30})  # '{"name":"Alice","age":30}'
```

---

## Async Functions

Asynchronous programming primitives.

### `sleep(ms)`
Pauses execution for milliseconds.

```astra
sleep(1000)  # Sleep for 1 second
```

### `spawn(fn)` → future
Spawns a concurrent task.

```astra
let future = spawn(heavy_computation)
```

### `await(future)` → value
Waits for a future to complete.

```astra
let result = await(future)
```

### `all(futures)` → array
Waits for all futures to complete.

```astra
let results = all([f1, f2, f3])
```

### `race(futures)` → value
Waits for the first future to complete.

```astra
let result = race([f1, f2, f3])
```

---

## Channel Functions

Message-passing concurrency.

### `channel(capacity)` → channel
Creates a new channel with optional buffering.

```astra
let ch = channel(10)  # Buffered channel
let ch = channel(0)   # Unbuffered channel
```

### `channel_send(ch, value)`
Sends a value on a channel.

```astra
channel_send(ch, "hello")
```

### `channel_recv(ch)` → value
Receives a value from a channel.

```astra
let msg = channel_recv(ch)
```

### `channel_close(ch)`
Closes a channel.

```astra
channel_close(ch)
```

### `channel_closed(ch)` → bool
Checks if a channel is closed.

```astra
if channel_closed(ch):
    print("Channel is closed")
```

---

## Type Functions

Runtime type inspection.

### `type(value)` → string
Returns the type name of a value.

```astra
type(42)        # "int"
type(3.14)      # "float"
type("hello")   # "string"
type([1, 2, 3]) # "array"
type(true)      # "bool"
```

### `int(value)` → int
Converts a value to an integer.

```astra
int("42")    # 42
int(3.14)    # 3
int(true)    # 1
```

### `float(value)` → float
Converts a value to a float.

```astra
float("3.14")  # 3.14
float(42)      # 42.0
```

### `string(value)` → string
Converts a value to a string.

```astra
string(42)      # "42"
string(true)    # "true"
string([1, 2])  # "[1, 2]"
```

---

## Error Handling

### `panic(message)`
Terminates the program with an error message.

```astra
if error_condition:
    panic("Something went wrong!")
```

### `error_code()` → int
Returns the last error code (0 = success).

```astra
let code = error_code()
```

---

## Environment Functions

### `args()` → array
Returns command-line arguments.

```astra
let argv = args()
```

### `arg_count()` → int
Returns the number of command-line arguments.

```astra
let argc = arg_count()
```

### `env(name)` → string
Gets an environment variable.

```astra
let home = env("HOME")
```

### `set_env(name, value)`
Sets an environment variable.

```astra
set_env("MY_VAR", "value")
```

---

## Time Functions

### `time()` → int
Returns the current Unix timestamp (milliseconds).

```astra
let now = time()
```

### `date()` → map
Returns the current date components.

```astra
let d = date()
# {"year": 2024, "month": 1, "day": 15, "hour": 10, "minute": 30, "second": 45}
```

---

## Random Functions

### `random()` → float
Returns a random float between 0 and 1.

```astra
let r = random()
```

### `random_int(min, max)` → int
Returns a random integer in range [min, max].

```astra
let dice = random_int(1, 6)
```

### `random_choice(arr)` → value
Returns a random element from an array.

```astra
let winner = random_choice(["Alice", "Bob", "Charlie"])
```
