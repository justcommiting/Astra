/**
 * ErrorReporter.hpp - Enhanced error reporting for Astra
 * 
 * Provides:
 * - Structured error types (lexer, parser, semantic, runtime)
 * - Source context display (show code with error markers)
 * - Colored output support
 * - Error suggestions and hints
 */

#ifndef ASTRA_ERROR_REPORTER_HPP
#define ASTRA_ERROR_REPORTER_HPP

#include "lexer/Token.hpp"
#include <string>
#include <vector>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <optional>

namespace astra {

/**
 * Error severity levels.
 */
enum class ErrorSeverity {
    Note,       // Informational note
    Warning,    // Non-fatal warning
    Error,      // Recoverable error
    Fatal       // Unrecoverable error
};

/**
 * Error categories for better organization.
 */
enum class ErrorCategory {
    Lexer,      // Tokenization errors
    Parser,     // Syntax errors
    Semantic,   // Type errors, undeclared variables, etc.
    Runtime     // Runtime errors (division by zero, etc.)
};

/**
 * Structured error with full context.
 */
struct AstraError {
    ErrorSeverity severity;
    ErrorCategory category;
    std::string message;
    SourceLocation location;
    std::optional<std::string> hint;
    std::optional<std::string> suggestion;
    
    AstraError(ErrorSeverity sev, ErrorCategory cat, const std::string& msg, 
               SourceLocation loc)
        : severity(sev), category(cat), message(msg), location(loc) {}
    
    AstraError& withHint(const std::string& h) {
        hint = h;
        return *this;
    }
    
    AstraError& withSuggestion(const std::string& s) {
        suggestion = s;
        return *this;
    }
};

/**
 * Error reporter for collecting and displaying errors.
 */
class ErrorReporter {
public:
    /// Default maximum number of errors before stopping collection
    static constexpr size_t DEFAULT_MAX_ERRORS = 50;
    
    ErrorReporter() : useColors_(true), maxErrors_(DEFAULT_MAX_ERRORS) {}
    
    /**
     * Set whether to use ANSI colors in output.
     */
    void setUseColors(bool use) { useColors_ = use; }
    
    /**
     * Set the maximum number of errors to collect.
     */
    void setMaxErrors(size_t max) { maxErrors_ = max; }
    
    /**
     * Set the source code for context display.
     */
    void setSource(const std::string& source, const std::string& filename = "") {
        source_ = source;
        filename_ = filename;
        
        // Split source into lines for display
        lines_.clear();
        std::istringstream stream(source);
        std::string line;
        while (std::getline(stream, line)) {
            lines_.push_back(line);
        }
    }
    
    /**
     * Report an error.
     */
    void report(const AstraError& error) {
        if (errors_.size() >= maxErrors_) return;
        errors_.push_back(error);
    }
    
    /**
     * Create and report a lexer error.
     */
    void lexerError(const std::string& message, SourceLocation loc) {
        report(AstraError(ErrorSeverity::Error, ErrorCategory::Lexer, message, loc));
    }
    
    /**
     * Create and report a parser error.
     */
    void parserError(const std::string& message, SourceLocation loc) {
        report(AstraError(ErrorSeverity::Error, ErrorCategory::Parser, message, loc));
    }
    
    /**
     * Create and report a semantic error.
     */
    void semanticError(const std::string& message, SourceLocation loc) {
        report(AstraError(ErrorSeverity::Error, ErrorCategory::Semantic, message, loc));
    }
    
    /**
     * Create and report a runtime error.
     */
    void runtimeError(const std::string& message, SourceLocation loc) {
        report(AstraError(ErrorSeverity::Error, ErrorCategory::Runtime, message, loc));
    }
    
    /**
     * Create and report a warning.
     */
    void warning(ErrorCategory cat, const std::string& message, SourceLocation loc) {
        report(AstraError(ErrorSeverity::Warning, cat, message, loc));
    }
    
    /**
     * Create and report a note.
     */
    void note(const std::string& message, SourceLocation loc) {
        report(AstraError(ErrorSeverity::Note, ErrorCategory::Semantic, message, loc));
    }
    
    /**
     * Check if there are any errors.
     */
    bool hasErrors() const {
        for (const auto& err : errors_) {
            if (err.severity == ErrorSeverity::Error || 
                err.severity == ErrorSeverity::Fatal) {
                return true;
            }
        }
        return false;
    }
    
    /**
     * Get error count.
     */
    size_t errorCount() const {
        size_t count = 0;
        for (const auto& err : errors_) {
            if (err.severity == ErrorSeverity::Error || 
                err.severity == ErrorSeverity::Fatal) {
                ++count;
            }
        }
        return count;
    }
    
    /**
     * Get warning count.
     */
    size_t warningCount() const {
        size_t count = 0;
        for (const auto& err : errors_) {
            if (err.severity == ErrorSeverity::Warning) {
                ++count;
            }
        }
        return count;
    }
    
    /**
     * Get all errors.
     */
    const std::vector<AstraError>& errors() const { return errors_; }
    
    /**
     * Clear all errors.
     */
    void clear() { errors_.clear(); }
    
    /**
     * Format a single error for display.
     */
    std::string format(const AstraError& error) const {
        std::ostringstream out;
        
        // Error header with location
        out << colorFor(error.severity);
        out << severityString(error.severity) << reset();
        
        if (!error.location.filename.empty()) {
            out << " " << error.location.filename;
        }
        out << ":" << error.location.line << ":" << error.location.column;
        out << ": " << colorFor(error.severity) << error.message << reset() << "\n";
        
        // Show source context
        if (error.location.line > 0 && error.location.line <= lines_.size()) {
            size_t lineIdx = error.location.line - 1;
            
            // Show preceding line for context (if available)
            if (lineIdx > 0) {
                out << dim() << formatLineNumber(error.location.line - 1) 
                    << " | " << lines_[lineIdx - 1] << reset() << "\n";
            }
            
            // Show error line
            out << formatLineNumber(error.location.line) 
                << " | " << lines_[lineIdx] << "\n";
            
            // Show error marker
            out << std::string(formatLineNumber(error.location.line).length(), ' ')
                << " | ";
            
            // Position the caret
            size_t col = error.location.column > 0 ? error.location.column - 1 : 0;
            for (size_t i = 0; i < col && i < lines_[lineIdx].length(); ++i) {
                out << (lines_[lineIdx][i] == '\t' ? '\t' : ' ');
            }
            out << colorFor(error.severity) << "^" << reset() << "\n";
        }
        
        // Show hint if available
        if (error.hint) {
            out << cyan() << "note: " << reset() << *error.hint << "\n";
        }
        
        // Show suggestion if available
        if (error.suggestion) {
            out << green() << "suggestion: " << reset() << *error.suggestion << "\n";
        }
        
        return out.str();
    }
    
    /**
     * Format all errors for display.
     */
    std::string formatAll() const {
        std::ostringstream out;
        
        for (const auto& error : errors_) {
            out << format(error) << "\n";
        }
        
        // Summary
        size_t errs = errorCount();
        size_t warns = warningCount();
        
        if (errs > 0 || warns > 0) {
            out << "\n";
            if (errs > 0) {
                out << red() << errs << " error" << (errs > 1 ? "s" : "") << reset();
            }
            if (errs > 0 && warns > 0) {
                out << " and ";
            }
            if (warns > 0) {
                out << yellow() << warns << " warning" << (warns > 1 ? "s" : "") << reset();
            }
            out << " generated.\n";
        }
        
        return out.str();
    }
    
    /**
     * Print all errors to stderr.
     */
    void printAll() const {
        std::cerr << formatAll();
    }
    
private:
    std::vector<AstraError> errors_;
    std::vector<std::string> lines_;
    std::string source_;
    std::string filename_;
    bool useColors_;
    size_t maxErrors_;
    
    std::string severityString(ErrorSeverity severity) const {
        switch (severity) {
            case ErrorSeverity::Note: return "note";
            case ErrorSeverity::Warning: return "warning";
            case ErrorSeverity::Error: return "error";
            case ErrorSeverity::Fatal: return "fatal error";
        }
        return "error";
    }
    
    std::string categoryString(ErrorCategory category) const {
        switch (category) {
            case ErrorCategory::Lexer: return "lexer";
            case ErrorCategory::Parser: return "parser";
            case ErrorCategory::Semantic: return "semantic";
            case ErrorCategory::Runtime: return "runtime";
        }
        return "unknown";
    }
    
    std::string formatLineNumber(size_t line) const {
        std::ostringstream out;
        out << std::setw(5) << line;
        return out.str();
    }
    
    // ANSI color codes
    std::string colorFor(ErrorSeverity severity) const {
        if (!useColors_) return "";
        switch (severity) {
            case ErrorSeverity::Note: return "\033[36m";      // Cyan
            case ErrorSeverity::Warning: return "\033[33m";   // Yellow
            case ErrorSeverity::Error: return "\033[31m";     // Red
            case ErrorSeverity::Fatal: return "\033[1;31m";   // Bold red
        }
        return "";
    }
    
    std::string reset() const { return useColors_ ? "\033[0m" : ""; }
    std::string red() const { return useColors_ ? "\033[31m" : ""; }
    std::string green() const { return useColors_ ? "\033[32m" : ""; }
    std::string yellow() const { return useColors_ ? "\033[33m" : ""; }
    std::string cyan() const { return useColors_ ? "\033[36m" : ""; }
    std::string dim() const { return useColors_ ? "\033[2m" : ""; }
};

/**
 * Helper functions for creating common error messages.
 */
namespace ErrorMessages {

inline AstraError undefinedVariable(const std::string& name, SourceLocation loc) {
    return AstraError(ErrorSeverity::Error, ErrorCategory::Semantic,
                      "undefined variable '" + name + "'", loc)
        .withHint("variables must be declared with 'let' or 'var' before use");
}

inline AstraError undefinedFunction(const std::string& name, SourceLocation loc) {
    return AstraError(ErrorSeverity::Error, ErrorCategory::Semantic,
                      "undefined function '" + name + "'", loc)
        .withHint("functions must be defined with 'fn' before calling");
}

inline AstraError typeMismatch(const std::string& expected, const std::string& actual, 
                                SourceLocation loc) {
    return AstraError(ErrorSeverity::Error, ErrorCategory::Semantic,
                      "type mismatch: expected '" + expected + "', got '" + actual + "'", loc);
}

inline AstraError cannotAssignToImmutable(const std::string& name, SourceLocation loc) {
    return AstraError(ErrorSeverity::Error, ErrorCategory::Semantic,
                      "cannot assign to immutable variable '" + name + "'", loc)
        .withHint("use 'var' instead of 'let' if you need to reassign this variable");
}

inline AstraError divisionByZero(SourceLocation loc) {
    return AstraError(ErrorSeverity::Error, ErrorCategory::Runtime,
                      "division by zero", loc);
}

inline AstraError unexpectedToken(const std::string& expected, const std::string& got, 
                                   SourceLocation loc) {
    return AstraError(ErrorSeverity::Error, ErrorCategory::Parser,
                      "expected " + expected + ", got '" + got + "'", loc);
}

inline AstraError invalidEscapeSequence(char c, SourceLocation loc) {
    return AstraError(ErrorSeverity::Error, ErrorCategory::Lexer,
                      std::string("invalid escape sequence '\\") + c + "'", loc)
        .withHint("valid escape sequences are: \\n, \\t, \\r, \\\\, \\\"");
}

inline AstraError unterminatedString(SourceLocation loc) {
    return AstraError(ErrorSeverity::Error, ErrorCategory::Lexer,
                      "unterminated string literal", loc)
        .withHint("add a closing '\"' to complete the string");
}

inline AstraError wrongNumberOfArguments(const std::string& name, size_t expected, 
                                          size_t actual, SourceLocation loc) {
    std::ostringstream msg;
    msg << "function '" << name << "' expects " << expected 
        << " argument" << (expected != 1 ? "s" : "") 
        << ", but got " << actual;
    return AstraError(ErrorSeverity::Error, ErrorCategory::Semantic, msg.str(), loc);
}

inline AstraError invalidOperator(const std::string& op, const std::string& type, 
                                   SourceLocation loc) {
    return AstraError(ErrorSeverity::Error, ErrorCategory::Semantic,
                      "invalid operator '" + op + "' for type '" + type + "'", loc);
}

} // namespace ErrorMessages

} // namespace astra

#endif // ASTRA_ERROR_REPORTER_HPP
