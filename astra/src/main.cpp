/**
 * main.cpp - Astra compiler entry point
 *
 * The Astra compiler supports:
 * - Running via JIT (when LLVM is available)
 * - Falling back to interpreter when LLVM is not available
 * - Compiling to an executable binary
 * - Interactive REPL
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstring>

#include "lexer/Lexer.hpp"
#include "lexer/Token.hpp"
#include "parser/Parser.hpp"
#include "parser/AST.hpp"
#include "error/ErrorReporter.hpp"
#include "interpreter/Interpreter.hpp"
#include "semantic/Infer.hpp"
#include "debug/DebugLogger.hpp"
#include "codegen/LLVMEmitter.hpp"
#include "codegen/AOTCompiler.hpp"
#include "runtime/ARC.hpp"
#include "repl/REPL.hpp"

#ifdef ASTRA_HAS_LLVM
#include "codegen/JIT.hpp"
#include "codegen/LLVMSuppress.hpp"
ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_ostream.h>
ASTRA_LLVM_SUPPRESS_WARNINGS_END
#endif

namespace astra {

/**
 * Read entire file contents into a string.
 */
std::string readFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + filename);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

/**
 * Print version information.
 */
void printVersion() {
    std::cout << "Astra Programming Language v0.1.0\n";
#ifdef ASTRA_HAS_LLVM
    std::cout << "LLVM backend enabled (JIT and AOT compilation available)\n";
#else
    std::cout << "Interpreter mode (LLVM not available)\n";
#endif
}

/**
 * Print usage information with clear sections.
 */
void printUsage(const char* programName) {
    std::cout << "\n";
    std::cout << "Astra Programming Language\n";
    std::cout << "==========================\n\n";

    std::cout << "Usage: " << programName << " <command> [options]\n\n";

    std::cout << "Commands:\n";
    std::cout << "  run <file>           Run a program (default command)\n";
    std::cout << "  compile <file>       Compile to executable\n";
    std::cout << "  repl                 Start interactive REPL\n";
    std::cout << "  help                 Show this help message\n\n";

    std::cout << "Run options:\n";
    std::cout << "  --tokens             Print tokens\n";
    std::cout << "  --ast                Print AST\n";
    std::cout << "  --ir                 Print LLVM IR\n";
    std::cout << "  --interpret          Force interpreter mode\n";
    std::cout << "  --debug[=level]      Debug output (error, warn, info, verbose, trace, arc)\n\n";

    std::cout << "Compile options:\n";
    std::cout << "  -o <file>            Output file (default: input without .astra)\n";
    std::cout << "  -O<n>                Optimization: 0, 1, 2, 3 (default: 2)\n\n";

    std::cout << "Global options:\n";
    std::cout << "  --help, -h           Show this help\n";
    std::cout << "  --version, -v        Show version\n\n";

    std::cout << "Examples:\n";
    std::cout << "  " << programName << " run hello.astra\n";
    std::cout << "  " << programName << " hello.astra           # same as 'run'\n";
    std::cout << "  " << programName << " compile app.astra -o app\n";
    std::cout << "  " << programName << " repl\n";
    std::cout << "  " << programName << " run script.astra arg1 arg2\n";
    std::cout << "  " << programName << " run --debug=verbose script.astra\n";
    std::cout << "\n";
}

/**
 * Print tokens for debugging.
 */
void printTokens(const std::vector<Token>& tokens) {
    std::cout << "\n=== Tokens ===\n";
    for (const auto& token : tokens) {
        std::cout << "[" << tokenTypeToString(token.type) << "]";
        if (!token.lexeme.empty()) {
            std::cout << " '" << token.lexeme << "'";
        }
        std::cout << " at line " << token.location.line
                  << ", col " << token.location.column << "\n";
    }
    std::cout << "==============\n\n";
}

/**
 * Print AST for debugging.
 */
void printAST(const Program& program) {
    std::cout << "\n=== AST ===\n";
    std::cout << "Program with " << program.statements.size() << " statements\n\n";

    for (size_t i = 0; i < program.statements.size(); i++) {
        std::cout << "  [" << (i + 1) << "] ";
        std::visit([](const auto& stmt) {
            using T = std::decay_t<decltype(*stmt)>;
            if constexpr (std::is_same_v<T, LetStmt>) {
                std::cout << "let " << stmt->name;
            } else if constexpr (std::is_same_v<T, VarStmt>) {
                std::cout << "var " << stmt->name;
            } else if constexpr (std::is_same_v<T, FunctionDef>) {
                if (stmt->isAsync) std::cout << "async ";
                std::cout << "fn " << stmt->name;
                if (!stmt->genericParams.empty()) {
                    std::cout << "<";
                    bool first = true;
                    for (const auto& gp : stmt->genericParams) {
                        if (!first) std::cout << ", ";
                        std::cout << gp.name;
                        first = false;
                    }
                    std::cout << ">";
                }
                std::cout << "(";
                bool first = true;
                for (const auto& param : stmt->parameters) {
                    if (!first) std::cout << ", ";
                    std::cout << param.name << ": " << param.type.name;
                    first = false;
                }
                std::cout << ")";
                if (stmt->returnType) {
                    std::cout << " -> " << stmt->returnType->name;
                }
            } else if constexpr (std::is_same_v<T, ReturnStmt>) {
                std::cout << "return";
            } else if constexpr (std::is_same_v<T, PrintStmt>) {
                std::cout << "print";
            } else if constexpr (std::is_same_v<T, IfStmt>) {
                std::cout << "if";
            } else if constexpr (std::is_same_v<T, WhileStmt>) {
                std::cout << "while";
            } else if constexpr (std::is_same_v<T, ForStmt>) {
                std::cout << "for " << stmt->variable;
            } else if constexpr (std::is_same_v<T, ExprStmt>) {
                std::cout << "expression";
            } else if constexpr (std::is_same_v<T, BlockStmt>) {
                std::cout << "block";
            } else if constexpr (std::is_same_v<T, AssignStmt>) {
                std::cout << "assign " << stmt->name;
            } else if constexpr (std::is_same_v<T, RegionStmt>) {
                std::cout << "region";
            } else if constexpr (std::is_same_v<T, BreakStmt>) {
                std::cout << "break";
            } else if constexpr (std::is_same_v<T, ContinueStmt>) {
                std::cout << "continue";
            } else if constexpr (std::is_same_v<T, ImportStmt>) {
                std::cout << "import " << stmt->modulePath;
            } else if constexpr (std::is_same_v<T, StructDef>) {
                std::cout << "struct " << stmt->name;
            } else if constexpr (std::is_same_v<T, ClassDef>) {
                std::cout << "class " << stmt->name;
            } else if constexpr (std::is_same_v<T, TraitDef>) {
                std::cout << "trait " << stmt->name;
            } else if constexpr (std::is_same_v<T, ImplBlock>) {
                std::cout << "impl " << stmt->targetType;
            }
        }, program.statements[i]);
        std::cout << "\n";
    }
    std::cout << "=============\n\n";
}

/**
 * Run type inference and checking on a program.
 * Returns true if there are type errors, false otherwise.
 */
bool runTypeInference(Program& program, const std::string& source, const std::string& filename) {
    TypeInference inferrer;
    inferrer.inferProgram(program);

    if (inferrer.hasErrors()) {
        ErrorReporter reporter;
        reporter.setSource(source, filename);
        for (const auto& error : inferrer.getErrors()) {
            reporter.report(error);
        }
        reporter.printAll();
        return true;  // Has errors
    }

    return false;  // No errors
}

/**
 * Run a program from source code.
 */
int runProgram(const std::string& source, const std::string& filename,
               const std::vector<std::string>& programArgs,
               bool printTokensFlag, bool printAstFlag, bool printIrFlag,
               bool forceInterpret) {
    std::vector<Token> tokens;
    Program program;

    try {
        // Lexing
        Lexer lexer(source, filename);
        tokens = lexer.tokenize();

        if (printTokensFlag) {
            printTokens(tokens);
        }

        // Check for lexer errors
        for (const auto& token : tokens) {
            if (token.type == TokenType::Error) {
                std::cerr << "Lexer error at line " << token.location.line
                         << ", column " << token.location.column
                         << ": " << token.lexeme << "\n";
                return 1;
            }
        }
    } catch (const std::out_of_range& e) {
        std::cerr << "Error during lexing: " << e.what() << "\n";
        return 1;
    } catch (const RuntimeError& e) {
        std::cerr << e.format();
        return 1;
    }

    try {
        // Parsing
        Parser parser(std::move(tokens), source);
        program = parser.parse();

        if (parser.hasErrors()) {
            ErrorReporter reporter;
            reporter.setSource(source, filename);
            for (const auto& err : parser.getErrors()) {
                reporter.report(err);
            }
            reporter.printAll();
            return 1;
        }

        // Type inference and checking
        if (runTypeInference(program, source, filename)) {
            return 1;  // Type errors found
        }

        if (printAstFlag) {
            printAST(program);
        }
    } catch (const std::out_of_range& e) {
        std::cerr << "Error during parsing: " << e.what() << "\n";
        return 1;
    } catch (const RuntimeError& e) {
        std::cerr << e.format();
        return 1;
    }

    // Print IR if requested (LLVM only)
#ifdef ASTRA_HAS_LLVM
    if (printIrFlag) {
        try {
            std::cout << "\n=== Generated LLVM IR ===\n";
            std::cout << generateIRString(program, filename) << "\n";
            std::cout << "=========================\n\n";
        } catch (const std::exception& e) {
            std::cerr << "Error generating LLVM IR: " << e.what() << "\n";
            return 1;
        }
    }

    // Use JIT if available and not forced to interpret
    if (!forceInterpret) {
        try {
            initializeLLVMTargets();
            auto [context, module] = generateIR(program, filename);

            auto jitOrErr = AstraJIT::create();
            if (!jitOrErr) {
                std::cerr << "Warning: Could not create JIT, falling back to interpreter\n";
                Interpreter interpreter;
                interpreter.setProgramArgs(programArgs);
                interpreter.execute(program);
                return 0;
            }

            auto& jit = *jitOrErr;

            if (auto err = jit->addModule(std::move(context), std::move(module))) {
                std::cerr << "Warning: Could not add module to JIT, using interpreter\n";
                Interpreter interpreter;
                interpreter.setProgramArgs(programArgs);
                interpreter.execute(program);
                return 0;
            }

            return jit->runMain();
        } catch (const std::out_of_range& e) {
            std::cerr << "Error during JIT compilation: " << e.what() << "\n";
            return 1;
        } catch (const std::exception& e) {
            std::cerr << "Error during JIT compilation: " << e.what() << "\n";
            return 1;
        }
    }
#endif

    // Use interpreter
    try {
        Interpreter interpreter;
        interpreter.setProgramArgs(programArgs);
        interpreter.execute(program);
    } catch (const std::out_of_range& e) {
        std::cerr << "Error during interpretation: " << e.what() << "\n";
        return 1;
    } catch (const RuntimeError& e) {
        std::cerr << e.format();
        return 1;
    }

    return 0;
}

/**
 * Compile a program to executable.
 */
int compileProgram(const std::string& source, const std::string& filename,
                   const std::string& outputFile, int optimizationLevel,
                   bool printTokensFlag, bool printAstFlag) {
#ifdef ASTRA_HAS_LLVM
    try {
        // Lexing
        Lexer lexer(source, filename);
        std::vector<Token> tokens = lexer.tokenize();

        if (printTokensFlag) {
            printTokens(tokens);
        }

        // Check for lexer errors
        for (const auto& token : tokens) {
            if (token.type == TokenType::Error) {
                std::cerr << "Lexer error at line " << token.location.line
                         << ", column " << token.location.column
                         << ": " << token.lexeme << "\n";
                return 1;
            }
        }

        // Parsing
        Parser parser(std::move(tokens), source);
        Program program = parser.parse();

        if (parser.hasErrors()) {
            ErrorReporter reporter;
            reporter.setSource(source, filename);
            for (const auto& err : parser.getErrors()) {
                reporter.report(err);
            }
            reporter.printAll();
            return 1;
        }

        // Type inference and checking
        if (runTypeInference(program, source, filename)) {
            return 1;  // Type errors found
        }

        if (printAstFlag) {
            printAST(program);
        }

        // Determine output filename
        std::string output = outputFile;
        if (output.empty()) {
            output = filename;
            size_t dotPos = output.rfind('.');
            if (dotPos != std::string::npos) {
                output = output.substr(0, dotPos);
            }
        }

        std::cout << "Compiling " << filename << " to " << output << "...\n";

        if (AOTCompiler::compile(program, output, optimizationLevel)) {
            std::cout << "Successfully compiled: " << output << "\n";
            return 0;
        } else {
            std::cerr << "Compilation failed: " << AOTCompiler::getLastError() << "\n";
            return 1;
        }

    } catch (const RuntimeError& e) {
        std::cerr << e.format();
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
#else
    (void)source;
    (void)filename;
    (void)outputFile;
    (void)optimizationLevel;
    (void)printTokensFlag;
    (void)printAstFlag;
    std::cerr << "Error: Compilation to executable requires LLVM support\n";
    std::cerr << "This build of Astra only supports interpretation.\n";
    return 1;
#endif
}

} // namespace astra

/**
 * Show error and usage for a specific issue.
 */
void showErrorAndUsage(const std::string& error, const char* programName) {
    std::cerr << "Error: " << error << "\n\n";
    std::cerr << "Usage: " << programName << " <command> [options]\n";
    std::cerr << "Commands: run, compile, repl, help\n";
    std::cerr << "Run '" << programName << " help' for more information.\n\n";
}

/**
 * Main entry point.
 */
int main(int argc, char* argv[]) {
    using namespace astra;

    if (argc < 2) {
        printUsage(argv[0]);
        return 0;  // Show help, don't error
    }

    // Parse command/subcommand
    std::string command = argv[1];

    // Handle global flags first
    if (command == "--help" || command == "-h" || command == "help") {
        printUsage(argv[0]);
        return 0;
    }

    if (command == "--version" || command == "-v" || command == "version") {
        printVersion();
        return 0;
    }

    if (command == "repl") {
        REPL repl;
        repl.run();
        return 0;
    }

    if (command == "compile") {
        // compile <file> [-o output]
        if (argc < 3) {
            showErrorAndUsage("compile requires a source file", argv[0]);
            return 1;
        }

        std::string inputFile = argv[2];
        std::string outputFile;
        int optimizationLevel = 2;
        bool printTokensFlag = false;
        bool printAstFlag = false;

        // Parse compile-specific options
        for (int i = 3; i < argc; i++) {
            if (std::strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
                outputFile = argv[++i];
            } else if (std::strncmp(argv[i], "-O", 2) == 0 && std::strlen(argv[i]) == 3) {
                char level = argv[i][2];
                if (level >= '0' && level <= '3') {
                    optimizationLevel = level - '0';
                }
            } else if (std::strcmp(argv[i], "--tokens") == 0) {
                printTokensFlag = true;
            } else if (std::strcmp(argv[i], "--ast") == 0) {
                printAstFlag = true;
            } else if (argv[i][0] == '-') {
                std::cerr << "Warning: Unknown option '" << argv[i] << "'\n";
            }
        }

        // Read source file
        try {
            std::string source = readFile(inputFile);
            return compileProgram(source, inputFile, outputFile, optimizationLevel,
                                  printTokensFlag, printAstFlag);
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
            std::cerr << "Hint: Check that the file exists and is readable.\n";
            return 1;
        }
    }

    // Default: run command (or unknown command treated as filename)
    if (command == "run") {
        if (argc < 3) {
            showErrorAndUsage("run requires a source file", argv[0]);
            return 1;
        }
    }

    // Assume it's a filename if not a known command
    std::string inputFile;
    bool isRunCommand = (command == "run");
    int fileArgIndex = isRunCommand ? 2 : 1;

    if (fileArgIndex < argc && argv[fileArgIndex][0] != '-') {
        inputFile = argv[fileArgIndex];
    } else {
        showErrorAndUsage("No input file specified", argv[0]);
        return 1;
    }

    // Parse run options
    bool printTokensFlag = false;
    bool printAstFlag = false;
    bool printIrFlag = false;
    bool forceInterpret = false;
    std::vector<std::string> programArgs;

    for (int i = isRunCommand ? 3 : 2; i < argc; i++) {
        if (std::strcmp(argv[i], "--") == 0) {
            // Rest are program args
            for (int j = i + 1; j < argc; j++) {
                programArgs.push_back(argv[j]);
            }
            break;
        } else if (std::strcmp(argv[i], "--tokens") == 0) {
            printTokensFlag = true;
        } else if (std::strcmp(argv[i], "--ast") == 0) {
            printAstFlag = true;
        } else if (std::strcmp(argv[i], "--ir") == 0) {
            printIrFlag = true;
        } else if (std::strcmp(argv[i], "--interpret") == 0) {
            forceInterpret = true;
        } else if (std::strncmp(argv[i], "--debug", 7) == 0 &&
                   (argv[i][7] == '\0' || argv[i][7] == '=')) {
            DebugLevel level = DebugLevel::Info;
            if (argv[i][7] == '=') {
                const char* levelStr = argv[i] + 8;
                if (std::strcmp(levelStr, "error") == 0) {
                    level = DebugLevel::Error;
                } else if (std::strcmp(levelStr, "warn") == 0 ||
                          std::strcmp(levelStr, "warning") == 0) {
                    level = DebugLevel::Warning;
                } else if (std::strcmp(levelStr, "info") == 0) {
                    level = DebugLevel::Info;
                } else if (std::strcmp(levelStr, "verbose") == 0 ||
                          std::strcmp(levelStr, "debug") == 0) {
                    level = DebugLevel::Verbose;
                } else if (std::strcmp(levelStr, "trace") == 0) {
                    level = DebugLevel::Trace;
                } else if (std::strcmp(levelStr, "arc") == 0) {
                    ARCDebugConfig::instance().setEnabled(true);
                    ARCDebugConfig::instance().setTraceAllocations(true);
                    ARCDebugConfig::instance().setTraceRetainRelease(true);
                    ARCDebugConfig::instance().setTraceDeallocation(true);
                    continue;
                } else {
                    std::cerr << "Warning: Unknown debug level '" << levelStr
                              << "', using 'info'\n";
                }
            }
            DebugLogger::instance().setLevel(level);
        } else if (argv[i][0] != '-') {
            // Positional args after file are program args
            programArgs.push_back(argv[i]);
        } else if (argv[i][0] == '-') {
            std::cerr << "Warning: Unknown option '" << argv[i] << "'\n";
        }
    }

    // Read and run source file
    try {
        std::string source = readFile(inputFile);
        return runProgram(source, inputFile, programArgs,
                          printTokensFlag, printAstFlag, printIrFlag,
                          forceInterpret);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        std::cerr << "Hint: Check that the file exists and is readable.\n";
        return 1;
    }
}
