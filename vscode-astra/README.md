# Astra Language Support for VS Code

Syntax highlighting and code snippets for the Astra programming language.

## Features

- **Syntax Highlighting** for `.astra` files
- **Code Snippets** for common Astra patterns
- **Auto-closing brackets** and quotes
- **Comment toggling** with `//`
- **Folding regions** with `//region` / `//endregion`

## Installation

### From VSIX (Local Installation)

1. Open VS Code
2. Go to Extensions (Ctrl+Shift+X or Cmd+Shift+X)
3. Click the `...` menu and select "Install from VSIX..."
4. Select the `.vsix` file

### Manual Installation

1. Copy the `vscode-astra` folder to your VS Code extensions directory:
   - **macOS/Linux:** `~/.vscode/extensions/astra-language`
   - **Windows:** `%USERPROFILE%\.vscode\extensions\astra-language`

2. Reload VS Code

## Snippets

| Prefix     | Description                    |
|------------|--------------------------------|
| `fn`       | Function definition            |
| `let`      | Immutable variable             |
| `var`      | Mutable variable               |
| `if`       | If statement                   |
| `ife`      | If-else statement              |
| `ifelif`   | If-elif-else statement         |
| `while`    | While loop                     |
| `for`      | For loop with range            |
| `struct`   | Struct definition              |
| `class`    | Class definition               |
| `trait`    | Trait definition               |
| `impl`     | Impl block                     |
| `match`    | Match expression               |
| `print`    | Print statement                |
| `main`     | Main function template         |
| `async fn` | Async function                 |
| `region`   | Region block                   |

## Syntax Highlighting

The extension provides highlighting for:
- Keywords (`fn`, `let`, `var`, `if`, `while`, etc.)
- Types (`int`, `float`, `bool`, `string`, `array`, `map`)
- Functions and parameters
- Numbers (integer and float)
- Strings with escape sequences
- Comments (line and block)
- Operators

## Example

```astra
// Conway's Game of Life in Astra

fn create_grid(width: int, height: int) {
    let size = width * height
    var grid = []
    var i = 0
    while i < size {
        array_push_inplace(grid, 0)
        i = i + 1
    }
    return grid
}

fn main() {
    let grid = create_grid(20, 10)
    print("Grid created!")
}
```

## License

MIT
