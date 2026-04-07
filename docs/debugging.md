# Debugging in Astra

Astra provides comprehensive debug logging for both interpretation and compilation to help developers understand program execution and diagnose issues.

## Debug Levels

The debug system supports multiple verbosity levels:

| Level | Value | Description |
|-------|-------|-------------|
| `none` | 0 | No debug output (default) |
| `error` | 1 | Only critical errors |
| `warn` | 2 | Warnings and errors |
| `info` | 3 | High-level informational messages |
| `verbose` | 4 | Detailed execution trace |
| `trace` | 5 | Very detailed trace (every operation) |

## Command Line Usage

Enable debug logging using the `--debug` flag:

```bash
// Default level (info)
./astra --debug script.astra

// Specify a level
./astra --debug=verbose script.astra
./astra --debug=trace script.astra

// With interpreter mode
./astra --interpret --debug=verbose script.astra

// With JIT compilation
./astra --debug=info script.astra
```

## Debug Categories

Debug messages are organized by category:

- **Lexer**: Tokenization process
- **Parser**: AST construction
- **Interpreter**: Statement execution and expression evaluation
- **Codegen**: LLVM IR generation
- **Runtime**: Runtime operations
- **General**: Miscellaneous messages

## Example Output

Given this simple Astra program:

```astra
fn factorial(n: int) -> int {
    if n <= 1 {
        return 1
    }
    return n * factorial(n - 1)
}

let x = 5
let result = factorial(x)
print("Result: " + str(result))
```

### Info Level (`--debug=info`)

Shows high-level program flow:

```
[INFO] [Interp] Starting program execution with 4 statements
[INFO] [Interp] Defining function: factorial with 1 parameters
Result: 120
[INFO] [Interp] Program execution completed
```

### Verbose Level (`--debug=verbose`)

Includes detailed execution steps:

```
[INFO] [Interp] Starting program execution with 4 statements
[INFO] [Interp] Defining function: factorial with 1 parameters
[DEBUG] [Interp] Declaring immutable variable: x
[DEBUG] [Interp] Declaring immutable variable: result
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[DEBUG] [Interp] Function factorial completed
[DEBUG] [Interp] Function factorial completed
[DEBUG] [Interp] Function factorial completed
[DEBUG] [Interp] Function factorial completed
[DEBUG] [Interp] Function factorial completed
[DEBUG] [Interp] Executing print statement
Result: 120
[INFO] [Interp] Program execution completed
```

### Trace Level (`--debug=trace`)

Shows every operation with values:

```
[INFO] [Interp] Starting program execution with 4 statements
[INFO] [Interp] Defining function: factorial with 1 parameters
[DEBUG] [Interp] Declaring immutable variable: x
[TRACE] [Interp] Variable x = 5
[DEBUG] [Interp] Declaring immutable variable: result
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[TRACE] [Interp]   Parameter n = 5
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[TRACE] [Interp]   Parameter n = 4
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[TRACE] [Interp]   Parameter n = 3
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[TRACE] [Interp]   Parameter n = 2
[DEBUG] [Interp] Calling function: factorial with 1 arguments
[TRACE] [Interp]   Parameter n = 1
[TRACE] [Interp] Function factorial returned: 1
[DEBUG] [Interp] Function factorial completed
[TRACE] [Interp] Function factorial returned: 2
[DEBUG] [Interp] Function factorial completed
[TRACE] [Interp] Function factorial returned: 6
[DEBUG] [Interp] Function factorial completed
[TRACE] [Interp] Function factorial returned: 24
[DEBUG] [Interp] Function factorial completed
[TRACE] [Interp] Function factorial returned: 120
[DEBUG] [Interp] Function factorial completed
[TRACE] [Interp] Variable result = 120
[DEBUG] [Interp] Executing print statement
[TRACE] [Interp] Calling builtin function: str with 1 args
[TRACE] [Interp] Builtin str returned: 120
[TRACE] [Interp] Printing value: Result: 120
Result: 120
[INFO] [Interp] Program execution completed
```

## Code Generation Debug Output

When using LLVM JIT or AOT compilation, debug output shows IR generation:

```bash
./astra --debug=verbose script.astra
```

Output:
```
[INFO] [Codegen] Starting LLVM IR generation for program with 4 statements
[DEBUG] [Codegen] Created main function entry point
[INFO] [Codegen] Generating IR for function: factorial with 1 parameters
[TRACE] [Codegen]   Parameter: n : int
[TRACE] [Codegen]   Return type: int
[DEBUG] [Codegen] Emitting let statement: x
[DEBUG] [Codegen] Emitting let statement: result
[DEBUG] [Codegen] Emitting print statement
[INFO] [Codegen] Completed LLVM IR generation
```

## Using Debug in Development

### Debugging Failed Tests

```bash
// Run with verbose debug to see execution details
./astra --interpret --debug=verbose failing_test.astra
```

### Understanding Program Flow

```bash
// Use info level for high-level overview
./astra --debug=info complex_program.astra
```

### Tracking Variable Values

```bash
// Use trace level to see all variable assignments
./astra --interpret --debug=trace data_processing.astra
```

### Debugging Compiler Issues

```bash
// Show IR generation steps
./astra --debug=verbose --ir problem.astra
```

## Programmatic Usage

In C++ code, you can use the debug logger directly:

```cpp
#include "debug/DebugLogger.hpp"

// Set debug level
DebugLogger::instance().setLevel(DebugLevel::Verbose);

// Log messages
DEBUG_LOG(DebugLevel::Info, DebugCategory::General, "Message: " << value);

// Log with indentation
DEBUG_LOG_INDENT(DebugLevel::Verbose, DebugCategory::Interpreter, 
                 "Nested operation", 2);

// RAII scope logging
DEBUG_SCOPE(DebugLevel::Verbose, DebugCategory::Codegen, "compile_function");
```

## Configuration Options

The debug logger can be configured:

```cpp
auto& logger = DebugLogger::instance();

// Enable/disable colors
logger.setUseColors(true);

// Show/hide timestamps
logger.setShowTimestamps(true);

// Show/hide category labels
logger.setShowCategories(true);
```

## Best Practices

1. **Start with `info` level** for general overview
2. **Use `verbose` for debugging** specific issues
3. **Reserve `trace` for deep investigation** of complex problems
4. **Combine with `--ast` or `--ir`** flags for complete picture
5. **Redirect stderr** to capture debug output: `./astra --debug=trace script.astra 2> debug.log`

## See Also

- [Getting Started](getting-started.md)
- [Language Basics](language-basics.md)
- [Building Astra](../README.md#building-astra)
