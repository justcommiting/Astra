/**
 * Interpreter.hpp - AST interpreter header for the Astra language
 * 
 * Includes support for built-in standard library functions.
 */

#ifndef ASTRA_INTERPRETER_HPP
#define ASTRA_INTERPRETER_HPP

#include "parser/AST.hpp"
#include "runtime/Builtins.hpp"
#include "runtime/Value.hpp"
#include <memory>
#include <unordered_map>
#include <vector>
#include <string>
#include <stdexcept>
#include <sstream>

namespace astra {

/**
 * Runtime error thrown during interpretation.
 * Supports full source location information and code snippets for debugging.
 */
class RuntimeError : public std::runtime_error {
public:
    explicit RuntimeError(const std::string& message)
        : std::runtime_error(message),
          errorType_("Runtime Error"),
          filename_(""),
          line_(0),
          column_(0),
          codeSnippet_("") {}

    RuntimeError(const std::string& message, const std::string& file, int line, int column = 0)
        : std::runtime_error(message),
          errorType_("Runtime Error"),
          filename_(file),
          line_(line),
          column_(column),
          codeSnippet_("") {}

    RuntimeError(const std::string& message, const std::string& file, int line, int column,
                 const std::string& codeSnippet)
        : std::runtime_error(message),
          errorType_("Runtime Error"),
          filename_(file),
          line_(line),
          column_(column),
          codeSnippet_(codeSnippet) {}

    /**
     * Set the error type (e.g., "IndexOutOfBounds", "NullReference", "TypeError").
     */
    RuntimeError& withErrorType(const std::string& type) {
        errorType_ = type;
        return *this;
    }

    /**
     * Set the source filename.
     */
    RuntimeError& withLocation(const std::string& file, int line, int column = 0) {
        filename_ = file;
        line_ = line;
        column_ = column;
        return *this;
    }

    /**
     * Set the code snippet for context.
     */
    RuntimeError& withCodeSnippet(const std::string& snippet) {
        codeSnippet_ = snippet;
        return *this;
    }

    /**
     * Get the error type.
     */
    const std::string& errorType() const { return errorType_; }

    /**
     * Get the source filename.
     */
    const std::string& filename() const { return filename_; }

    /**
     * Get the source line number.
     */
    int line() const { return line_; }

    /**
     * Get the source column number.
     */
    int column() const { return column_; }

    /**
     * Get the code snippet.
     */
    const std::string& codeSnippet() const { return codeSnippet_; }

    /**
     * Format the full error message with location and code snippet.
     * Example format:
     * Error: Index out of bounds
     *  --> main.astra:12:5
     *   |
     * 12 | let x = arr[10]
     *   |         ^^^^^^^ index 10 out of bounds (length: 5)
     */
    std::string format() const {
        std::ostringstream out;

        // Error header
        out << "\033[1;31mError\033[0m: " << errorType_ << "\n";

        // Location
        if (!filename_.empty() && line_ > 0) {
            out << " --> " << filename_ << ":" << line_;
            if (column_ > 0) {
                out << ":" << column_;
            }
            out << "\n";

            // Code snippet display
            if (!codeSnippet_.empty()) {
                // Calculate line number width
                size_t lineNumWidth = std::to_string(line_).length();
                if (lineNumWidth < 5) lineNumWidth = 5;

                // Show the code line
                out << std::string(lineNumWidth, ' ') << " | " << codeSnippet_ << "\n";

                // Show the marker
                out << std::string(lineNumWidth, ' ') << " | ";
                size_t col = column_ > 0 ? column_ - 1 : 0;
                for (size_t i = 0; i < col && i < codeSnippet_.length(); ++i) {
                    out << (codeSnippet_[i] == '\t' ? "\t" : " ");
                }

                // Add caret and additional message
                out << "\033[1;31m^\033[0m";

                // Add additional context after the caret if message has more info
                std::string msg = what();
                if (!msg.empty()) {
                    out << " " << msg;
                }
                out << "\n";
            } else {
                // No code snippet, just show the message
                out << "   | " << what() << "\n";
            }
        } else {
            // No location info, just show the message
            out << "   | " << what() << "\n";
        }

        return out.str();
    }

    /**
     * Get the formatted message or just the base message if formatting fails.
     */
    std::string fullMessage() const {
        try {
            return format();
        } catch (...) {
            return what();
        }
    }

private:
    std::string errorType_;
    std::string filename_;
    int line_;
    int column_;
    std::string codeSnippet_;
};

/**
 * Exception for return statements to unwind the stack.
 */
class ReturnValue : public std::exception {
public:
    Value value;
    
    explicit ReturnValue(Value v) : value(std::move(v)) {}
};

/**
 * Exceptions used to unwind to the nearest loop for break/continue.
 */
class BreakSignal : public std::exception {};
class ContinueSignal : public std::exception {};

/**
 * Environment for variable storage.
 * Parent links are shared so active child scopes keep their ancestors alive
 * even if exception unwinding resets interpreter state out of order.
 */
class Environment {
public:
    Environment() = default;
    explicit Environment(std::shared_ptr<Environment> parent)
        : parent_(std::move(parent)) {}
    
    /**
     * Define a new variable in the current scope.
     * @param name Variable name
     * @param value Initial value
     * @param isMutable Whether the variable can be reassigned (var vs let)
     */
    void define(const std::string& name, const Value& value, bool isMutable = true) {
        variables_[name] = value;
        mutability_[name] = isMutable;
    }
    
    /**
     * Get a variable value, searching up the scope chain.
     */
    Value get(const std::string& name) const {
        auto it = variables_.find(name);
        if (it != variables_.end()) {
            return it->second;
        }
        if (parent_) {
            return parent_->get(name);
        }
        throw RuntimeError("Undefined variable: " + name);
    }
    
    /**
     * Check if a variable is mutable, searching up the scope chain.
     */
    bool isMutable(const std::string& name) const {
        auto it = mutability_.find(name);
        if (it != mutability_.end()) {
            return it->second;
        }
        if (parent_) {
            return parent_->isMutable(name);
        }
        throw RuntimeError("Undefined variable: " + name);
    }
    
    /**
     * Assign to an existing variable.
     * Throws RuntimeError if the variable is immutable.
     */
    void assign(const std::string& name, const Value& value) {
        auto it = variables_.find(name);
        if (it != variables_.end()) {
            // Check mutability before assignment
            auto mutIt = mutability_.find(name);
            if (mutIt != mutability_.end() && !mutIt->second) {
                throw RuntimeError("Cannot assign to immutable variable '" + name + 
                                  "'. Variables declared with 'let', loop variables, and function parameters are immutable. " +
                                  "Use 'var' for mutable variables that need to be reassigned.");
            }
            it->second = value;
            return;
        }
        if (parent_) {
            parent_->assign(name, value);
            return;
        }
        throw RuntimeError("Undefined variable: " + name);
    }
    
    /**
     * Check if a variable exists.
     */
    bool exists(const std::string& name) const {
        if (variables_.count(name)) return true;
        if (parent_) return parent_->exists(name);
        return false;
    }
    
private:
    std::unordered_map<std::string, Value> variables_;
    std::unordered_map<std::string, bool> mutability_;  // Track which variables are mutable
    std::shared_ptr<Environment> parent_;
};

/**
 * Interpreter for the Astra language.
 * Walks the AST and executes statements.
 */
class Interpreter {
public:
    Interpreter();
    
    /**
     * Execute a program.
     * Returns the value of the last expression statement, or None if no expression.
     */
    Value execute(const Program& program);
    
    /**
     * Execute a single statement.
     */
    void executeStatement(const Stmt& stmt);
    
    /**
     * Evaluate an expression and return its value.
     */
    Value evaluate(const Expr& expr);
    
    /**
     * Call an Astra function with arguments.
     */
    Value callAstraFunction(const FunctionDef& func, const std::vector<Value>& args);
    
    /**
     * Set command-line arguments for the program.
     * These can be accessed via the args() builtin function.
     */
    void setProgramArgs(const std::vector<std::string>& args);
    
    /**
     * Register a built-in function.
     */
    void registerBuiltin(const std::string& name, BuiltinFunction func);
    
    /**
     * Check if a built-in function exists.
     */
    bool hasBuiltin(const std::string& name) const;
    
    /**
     * Call a built-in function.
     */
    Value callBuiltin(const std::string& name, const std::vector<Value>& args);

    /**
     * Report whether execution is currently unwound to the global scope.
     * Useful for validating exception-safe scope restoration.
     */
    bool isAtGlobalScope() const {
        return currentEnv_ == globalEnv_ && currentSelf_ == nullptr;
    }
    
private:
    // Statement visitors
    void visit(const LetStmt& stmt);
    void visit(const VarStmt& stmt);
    void visit(const AssignStmt& stmt);
    void visit(const IndexAssignStmt& stmt);
    void visit(const ReturnStmt& stmt);
    void visit(const PrintStmt& stmt);
    void visit(const ExprStmt& stmt);
    void visit(const BlockStmt& stmt);
    void visit(const IfStmt& stmt);
    void visit(const WhileStmt& stmt);
    void visit(const ForStmt& stmt);
    void visit(const BreakStmt& stmt);
    void visit(const ContinueStmt& stmt);
    void visit(const FunctionDef& stmt);
    void visit(const RegionStmt& stmt);
    void visit(const ImportStmt& stmt);
    void visit(const StructDef& stmt);
    void visit(const ClassDef& stmt);
    void visit(const TraitDef& stmt);
    void visit(const ImplBlock& stmt);
    
    // Expression visitors
    Value visit(const IntLiteralExpr& expr);
    Value visit(const FloatLiteralExpr& expr);
    Value visit(const BoolLiteralExpr& expr);
    Value visit(const StringLiteralExpr& expr);
    Value visit(const NoneLiteralExpr& expr);
    Value visit(const IdentifierExpr& expr);
    Value visit(const BinaryExpr& expr);
    Value visit(const UnaryExpr& expr);
    Value visit(const CallExpr& expr);
    Value visit(const GroupExpr& expr);
    Value visit(const ArrayLiteralExpr& expr);
    Value visit(const MapLiteralExpr& expr);
    Value visit(const IndexExpr& expr);
    Value visit(const MatchExpr& expr);
    Value visit(const AwaitExpr& expr);
    Value visit(const SpawnExpr& expr);
    Value visit(const FieldAccessExpr& expr);
    Value visit(const NewExpr& expr);
    Value visit(const SelfExpr& expr);
    
    // Helper for binary operations
    Value applyBinaryOp(BinaryOp op, const Value& left, const Value& right, const SourceLocation& loc);
    
    // Pattern matching helper
    bool matchPattern(const Expr& pattern, const Value& value);
    
    // Initialize built-in functions
    void initBuiltins();
    
    // Load and execute module
    void loadModule(const std::string& modulePath);
    
    // Current environment
    std::shared_ptr<Environment> globalEnv_;
    std::shared_ptr<Environment> currentEnv_;
    
    // Store function definitions for calling
    std::unordered_map<std::string, const FunctionDef*> functions_;
    
    // Loaded modules cache
    std::unordered_map<std::string, bool> loadedModules_;
    
    // Type definitions (structs, classes, traits)
    std::unordered_map<std::string, const StructDef*> structs_;
    std::unordered_map<std::string, const ClassDef*> classes_;
    std::unordered_map<std::string, const TraitDef*> traits_;
    
    // Current self reference (for method calls)
    Value* currentSelf_ = nullptr;
    
    // Nesting depth of active loops.
    size_t loopDepth_ = 0;
    
    // Command-line arguments passed to the program
    std::vector<std::string> programArgs_;
    
    // Impl method registry: maps "TypeName.methodName" to method def
    std::unordered_map<std::string, const MethodDef*> implMethods_;
};

} // namespace astra

#endif // ASTRA_INTERPRETER_HPP
