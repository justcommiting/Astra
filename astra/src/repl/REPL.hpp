/**
 * REPL.hpp - Interactive Read-Eval-Print Loop for Astra
 *
 * Provides:
 * - Interactive prompt with >>> (first line) and ... (continuation) indicators
 * - Multiline input support for functions, blocks, etc.
 * - Automatic result printing for expressions
 * - Variable and function definitions persist across lines
 * - Built-in commands: exit, quit, help, clear
 * - Command history (if readline available)
 * - Basic syntax highlighting hints
 */

#ifndef ASTRA_REPL_HPP
#define ASTRA_REPL_HPP

#include "interpreter/Interpreter.hpp"
#include "error/ErrorReporter.hpp"
#include "lexer/Lexer.hpp"
#include "parser/Parser.hpp"
#include "parser/AST.hpp"
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <cstdlib>

#ifdef USE_READLINE
#include <readline/readline.h>
#include <readline/history.h>
#endif

namespace astra {

/**
 * Interactive REPL for the Astra language.
 */
class REPL {
public:
    REPL() : running_(true) {
        printBanner();
    }

    /**
     * Run the REPL loop.
     */
    void run() {
        while (running_) {
            std::string input = readInput();

            if (input.empty()) {
                continue;
            }

            // Check for REPL commands
            if (processCommand(input)) {
                continue;
            }

            // Evaluate the input
            evaluate(input);
        }
    }

    /**
     * Stop the REPL.
     */
    void stop() {
        running_ = false;
    }

private:
    Interpreter interpreter_;
    bool running_;
    std::string buffer_;  // Accumulator for multiline input
    // Keep parsed programs alive for the full REPL session because
    // function objects currently capture AST node references.
    std::vector<Program> retainedPrograms_;

    /**
     * Print welcome banner.
     */
    void printBanner() {
        std::cout << "\n";
        std::cout << "     AAAAA   SSSSS  TTTTT  RRRR    AAAAA\n";
        std::cout << "    AA   AA SS        T    R   RR AA   AA\n";
        std::cout << "    AAAAAAA  SSSSS    T    RRRR   AAAAAAA\n";
        std::cout << "    AA   AA      SS   T    R  RR  AA   AA\n";
        std::cout << "    AA   AA  SSSSS    T    R   RR AA   AA\n";
        std::cout << "\n";
        std::cout << "Astra Programming Language v0.1.0\n";
        std::cout << "Type 'help' for commands, 'exit' to quit\n\n";
    }

    /**
     * Read a line of input from the user.
     * Handles multiline input for functions, blocks, etc.
     */
    std::string readInput() {
        std::string line;
        const char* prompt = buffer_.empty() ? ">>> " : "... ";

#ifdef USE_READLINE
        char* input = readline(prompt);
        if (input == nullptr) {
            std::cout << "\n";
            stop();
            return "";
        }
        line = input;
        if (!line.empty()) {
            add_history(line.c_str());
        }
        free(input);
#else
        std::cout << prompt;
        std::cout.flush();
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            stop();
            return "";
        }
#endif

        return line;
    }

    /**
     * Process REPL-specific commands.
     * Returns true if the command was handled.
     */
    bool processCommand(const std::string& input) {
        if (input == "exit" || input == "quit" || input == ":q" || input == ":quit") {
            stop();
            return true;
        }

        if (input == "help" || input == ":h" || input == ":help") {
            printHelp();
            return true;
        }

        if (input == "clear" || input == ":clear" || input == ":cls") {
#ifdef _WIN32
            system("cls");
#else
            system("clear");
#endif
            printBanner();
            return true;
        }

        if (input == "vars" || input == ":vars") {
            std::cout << "Defined variables and functions are available in the interpreter.\n";
            return true;
        }

        return false;
    }

    /**
     * Print help information.
     */
    void printHelp() {
        std::cout << "\nAstra REPL Commands:\n";
        std::cout << "  exit, quit, :q      Exit the REPL\n";
        std::cout << "  help, :h            Show this help\n";
        std::cout << "  clear, :clear       Clear the screen\n";
        std::cout << "  vars                Show defined variables\n";
        std::cout << "\nExamples:\n";
        std::cout << "  >>> let x = 42\n";
        std::cout << "  >>> x + 10\n";
        std::cout << "  52\n";
        std::cout << "  >>> fn add(a, b) { return a + b }\n";
        std::cout << "  >>> add(3, 4)\n";
        std::cout << "  7\n";
        std::cout << "\n";
    }

    /**
     * Check if input is likely incomplete and needs more lines.
     * Uses simple heuristics: unmatched braces, brackets, etc.
     */
    bool isIncomplete(const std::string& input) {
        // Skip empty lines and comments
        if (input.empty() || input[0] == '#') {
            return false;
        }

        int braceCount = 0;
        int bracketCount = 0;
        int parenCount = 0;
        bool inString = false;
        char stringChar = 0;

        for (size_t i = 0; i < input.size(); ++i) {
            char c = input[i];

            // Handle string literals
            if ((c == '"' || c == '\'') && (i == 0 || input[i-1] != '\\')) {
                if (!inString) {
                    inString = true;
                    stringChar = c;
                } else if (c == stringChar) {
                    inString = false;
                }
                continue;
            }

            if (inString) continue;

            // Count delimiters
            if (c == '{') braceCount++;
            else if (c == '}') braceCount--;
            else if (c == '[') bracketCount++;
            else if (c == ']') bracketCount--;
            else if (c == '(') parenCount++;
            else if (c == ')') parenCount--;
        }

        // Incomplete if delimiters are unbalanced
        if (braceCount != 0 || bracketCount != 0 || parenCount != 0) {
            return true;
        }

        // Check for keywords that typically start multiline blocks
        // and don't have a closing brace on the same line
        if (input.find("fn ") != std::string::npos ||
            input.find("fn(") != std::string::npos ||
            input.find("struct ") != std::string::npos ||
            input.find("class ") != std::string::npos ||
            input.find("trait ") != std::string::npos ||
            input.find("impl ") != std::string::npos ||
            input.find("if ") != std::string::npos ||
            input.find("while ") != std::string::npos ||
            input.find("for ") != std::string::npos ||
            input.find("match ") != std::string::npos) {
            // If line ends with { or ->, definitely need more
            std::string trimmed = input;
            while (!trimmed.empty() && (trimmed.back() == ' ' || trimmed.back() == '\t')) {
                trimmed.pop_back();
            }
            if (!trimmed.empty() && (trimmed.back() == '{' || trimmed.back() == ':')) {
                return true;
            }
            // Check if there's no closing brace
            if (braceCount == 0 && input.find('{') != std::string::npos) {
                // Has opening brace but might be on next line
                // Check if there's content after the brace
                size_t bracePos = input.find('{');
                std::string afterBrace = input.substr(bracePos + 1);
                bool hasContent = false;
                for (char c : afterBrace) {
                    if (c != ' ' && c != '\t' && c != '\n') {
                        hasContent = true;
                        break;
                    }
                }
                if (!hasContent) {
                    return true;
                }
            }
        }

        return false;
    }

    /**
     * Evaluate input and print result.
     */
    void evaluate(const std::string& input) {
        // Accumulate input for multiline support
        if (!buffer_.empty()) {
            buffer_ += "\n" + input;
        } else {
            buffer_ = input;
        }

        // Check if we need more input
        if (isIncomplete(buffer_)) {
            return;  // Wait for more input
        }

        try {
            // Try to parse as a complete program
            Lexer lexer(buffer_, "<repl>");
            std::vector<Token> tokens = lexer.tokenize();

            // Check for lexer errors
            for (const auto& token : tokens) {
                if (token.type == TokenType::Error) {
                    std::cerr << "Lexer error at line " << token.location.line
                             << ", column " << token.location.column
                             << ": " << token.lexeme << "\n";
                    buffer_.clear();
                    return;
                }
            }

            Parser parser(std::move(tokens), buffer_);
            Program program = parser.parse();

            if (parser.hasErrors()) {
                // Check if it might be just an expression (not a statement)
                // Try wrapping it as an expression statement
                std::string wrapped = buffer_ + "\n";
                Lexer lexer2(wrapped, "<repl>");
                std::vector<Token> tokens2 = lexer2.tokenize();
                Parser parser2(std::move(tokens2), wrapped);
                Program program2 = parser2.parse();

                if (parser2.hasErrors()) {
                    ErrorReporter reporter;
                    reporter.setSource(buffer_, "<repl>");
                    for (const auto& err : parser2.getErrors()) {
                        reporter.report(err);
                    }
                    reporter.printAll();
                    buffer_.clear();
                    return;
                }

                program = std::move(program2);
            }

            // Keep AST alive across REPL entries so stored function definitions
            // remain valid when called from later inputs.
            retainedPrograms_.push_back(std::move(program));
            Value result = interpreter_.execute(retainedPrograms_.back());

            // Print the result if it's not none (from an expression)
            if (!result.isNone()) {
                std::cout << result.toString() << "\n";
            }

            // Clear buffer for next input
            buffer_.clear();

        } catch (const RuntimeError& e) {
            std::cerr << "\033[1;31mRuntime Error\033[0m: " << e.what() << "\n";
            if (!e.filename().empty() && e.line() > 0) {
                std::cerr << "  at " << e.filename() << ":" << e.line() << "\n";
            }
            buffer_.clear();
        } catch (const std::exception& e) {
            std::cerr << "\033[1;31mError\033[0m: " << e.what() << "\n";
            buffer_.clear();
        }
    }
};

} // namespace astra

#endif // ASTRA_REPL_HPP
