# Astra Language Extension for Visual Studio Code

![Astra](images/astra-icon.png)

Language tooling for Astra files in VS Code, plus convenience commands to run and build with the Astra compiler.

## What This Extension Currently Provides

This README reflects the current implementation in `src/extension.ts` and `package.json`.

- Language registration for `.astra` files
- TextMate syntax highlighting (`syntaxes/astra.tmLanguage.json`)
- Snippets (`snippets/astra.json`)
- Language configuration (brackets, comments, folding markers, indentation)
- Command palette commands:
    - `Astra: Run Astra File`
    - `Astra: Build Astra Project`
- Right-click context menu action for running Astra files
- Keyboard shortcut for run:
    - `Ctrl+Shift+R` (Windows/Linux)
    - `Cmd+Shift+R` (macOS)
- Task provider for Astra tasks (`run` and `build`)
- Debugger type contribution (`astra`) with launch config schema/snippet
- Output channel named `Astra` for run/build logs

## What The Commands Do

### Run Astra File

When you run `Astra: Run Astra File`, the extension:

1. Validates there is an active editor and the file language is `astra`
2. Saves the file
3. Executes:

```bash
astra --interpret <current-file>
```

By default, `astra` is resolved from your PATH. If `astra.compilerPath` is set, that executable is used instead.

### Build Astra Project

When you run `Astra: Build Astra Project`, the extension executes in the workspace root:

```bash
astra --aot .
```

Again, this uses `astra.compilerPath` if provided, otherwise `astra` from PATH.

## Tasks

The extension contributes task type `astra` and provides these tasks:

- `Run` -> `astra --interpret "${file}"`
- `Build` -> `astra --aot .`

Use these from `Terminal: Run Task`.

## Settings

Contributed settings:

- `astra.compilerPath` (string, default `""`): Compiler executable path
- `astra.enableLinting` (boolean, default `true`)
- `astra.modulesPath` (string, default `""`)

Current behavior note:

- `astra.compilerPath` is actively used by commands/tasks.
- `astra.enableLinting` and `astra.modulesPath` are currently configuration placeholders and are not used by runtime logic yet.

## Debugging Status

The extension contributes an `astra` debug type and launch configuration template to VS Code. A full debug adapter implementation is not included in this package yet.

## Common Setup

## 1) Point VS Code to your Astra binary (optional)

If `astra` is not on PATH, set:

```json
{
    "astra.compilerPath": "/absolute/path/to/astra"
}
```

## 2) Run the current file

- Open any `.astra` file
- Run `Astra: Run Astra File`
- View output in the `Astra` output channel

## 3) Build a project

- Open the project folder in VS Code
- Run `Astra: Build Astra Project`

## Snippet Coverage

The snippet set includes templates for:

- Functions (`fn`, `fnv`, `async`, `fng`)
- Control flow (`if`, `ife`, `ifee`, `while`, `for`, `forr`, `forrs`, `forin`, `match`, `matchg`)
- Types and composition (`struct`, `class`, `classi`, `trait`, `impl`)
- Modules/imports (`import`, `importas`, `from`)
- Concurrency and async (`chan`, `spawn`, `await`)
- Collections (`arr`, `arrl`, `map`, `mapl`)
- IO helpers (`readfile`, `writefile`)
- Starter and utility patterns (`main`, `test`, `factorial`, `fib`, `fizzbuzz`)

## Development

From this folder:

```bash
npm install
npm run compile
```

To package a VSIX:

```bash
npm run package
```

Then install with `Extensions: Install from VSIX...`.

## Repository

Main Astra project: https://github.com/justcommiting/Astra
