/**
 * DebugLogger.hpp - Debug logging utility for Astra
 * 
 * Provides configurable debug output for interpretation and compilation.
 * Supports different verbosity levels for detailed tracing.
 */

#ifndef ASTRA_DEBUG_LOGGER_HPP
#define ASTRA_DEBUG_LOGGER_HPP

#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <chrono>

namespace astra {

/**
 * Debug verbosity levels.
 */
enum class DebugLevel {
    None = 0,      // No debug output
    Error = 1,     // Only errors
    Warning = 2,   // Warnings and errors
    Info = 3,      // Informational messages
    Verbose = 4,   // Detailed execution trace
    Trace = 5      // Very detailed trace (every operation)
};

/**
 * Debug category for organizing output.
 */
enum class DebugCategory {
    Lexer,         // Tokenization
    Parser,        // AST parsing
    Interpreter,   // Interpretation
    Codegen,       // Code generation
    Runtime,       // Runtime operations
    General        // General messages
};

/**
 * Global debug logger for Astra.
 * 
 * Usage:
 *   DEBUG_LOG(DebugLevel::Info, DebugCategory::Interpreter, 
 *             "Executing statement: " << stmtName);
 */
class DebugLogger {
public:
    /**
     * Get the global logger instance.
     */
    static DebugLogger& instance() {
        static DebugLogger logger;
        return logger;
    }
    
    /**
     * Set the global debug level.
     */
    void setLevel(DebugLevel level) {
        currentLevel_ = level;
    }
    
    /**
     * Get the current debug level.
     */
    DebugLevel getLevel() const {
        return currentLevel_;
    }
    
    /**
     * Enable or disable colored output.
     */
    void setUseColors(bool use) {
        useColors_ = use;
    }
    
    /**
     * Enable or disable timestamps.
     */
    void setShowTimestamps(bool show) {
        showTimestamps_ = show;
    }
    
    /**
     * Enable or disable category labels.
     */
    void setShowCategories(bool show) {
        showCategories_ = show;
    }
    
    /**
     * Check if a message at the given level should be logged.
     */
    bool shouldLog(DebugLevel level) const {
        return static_cast<int>(level) <= static_cast<int>(currentLevel_);
    }
    
    /**
     * Log a message at the specified level and category.
     */
    void log(DebugLevel level, DebugCategory category, const std::string& message) {
        if (!shouldLog(level)) return;
        
        std::ostringstream out;
        
        // Add timestamp if enabled
        if (showTimestamps_) {
            auto now = std::chrono::system_clock::now();
            auto time = std::chrono::system_clock::to_time_t(now);
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) % 1000;
            
            out << "[" << std::put_time(std::localtime(&time), "%H:%M:%S")
                << "." << std::setfill('0') << std::setw(3) << ms.count() << "] ";
        }
        
        // Add level indicator with color
        out << colorForLevel(level) << "[" << levelString(level) << "]" << reset() << " ";
        
        // Add category if enabled
        if (showCategories_) {
            out << colorForCategory(category) << "[" << categoryString(category) << "]" 
                << reset() << " ";
        }
        
        // Add the message
        out << message << "\n";
        
        // Output to stderr for debug messages
        std::cerr << out.str();
    }
    
    /**
     * Log an indented message (for nested operations).
     */
    void logIndented(DebugLevel level, DebugCategory category, 
                     const std::string& message, int indent = 1) {
        if (!shouldLog(level)) return;
        
        std::string indentStr(indent * 2, ' ');
        log(level, category, indentStr + message);
    }
    
private:
    DebugLevel currentLevel_ = DebugLevel::None;  // Current verbosity level
    bool useColors_ = true;                        // Enable ANSI color codes
    bool showTimestamps_ = false;                  // Show timestamp in output
    bool showCategories_ = true;                   // Show category labels
    
    DebugLogger() = default;
    DebugLogger(const DebugLogger&) = delete;
    DebugLogger& operator=(const DebugLogger&) = delete;
    
    std::string levelString(DebugLevel level) const {
        switch (level) {
            case DebugLevel::None: return "NONE";
            case DebugLevel::Error: return "ERROR";
            case DebugLevel::Warning: return "WARN";
            case DebugLevel::Info: return "INFO";
            case DebugLevel::Verbose: return "DEBUG";
            case DebugLevel::Trace: return "TRACE";
        }
        return "?";
    }
    
    std::string categoryString(DebugCategory category) const {
        switch (category) {
            case DebugCategory::Lexer: return "Lexer";
            case DebugCategory::Parser: return "Parser";
            case DebugCategory::Interpreter: return "Interp";
            case DebugCategory::Codegen: return "Codegen";
            case DebugCategory::Runtime: return "Runtime";
            case DebugCategory::General: return "General";
        }
        return "?";
    }
    
    std::string colorForLevel(DebugLevel level) const {
        if (!useColors_) return "";
        switch (level) {
            case DebugLevel::Error: return "\033[1;31m";   // Bold red
            case DebugLevel::Warning: return "\033[33m";   // Yellow
            case DebugLevel::Info: return "\033[32m";      // Green
            case DebugLevel::Verbose: return "\033[36m";   // Cyan
            case DebugLevel::Trace: return "\033[2;37m";   // Dim white
            default: return "";
        }
    }
    
    std::string colorForCategory(DebugCategory category) const {
        if (!useColors_) return "";
        switch (category) {
            case DebugCategory::Lexer: return "\033[35m";      // Magenta
            case DebugCategory::Parser: return "\033[34m";     // Blue
            case DebugCategory::Interpreter: return "\033[36m"; // Cyan
            case DebugCategory::Codegen: return "\033[33m";    // Yellow
            case DebugCategory::Runtime: return "\033[32m";    // Green
            case DebugCategory::General: return "\033[37m";    // White
        }
        return "";
    }
    
    std::string reset() const {
        return useColors_ ? "\033[0m" : "";
    }
};

/**
 * Convenience macros for debug logging.
 */
#define DEBUG_LOG(level, category, message) \
    do { \
        if (astra::DebugLogger::instance().shouldLog(level)) { \
            std::ostringstream __debug_stream; \
            __debug_stream << message; \
            astra::DebugLogger::instance().log(level, category, __debug_stream.str()); \
        } \
    } while(0)

#define DEBUG_LOG_INDENT(level, category, message, indent) \
    do { \
        if (astra::DebugLogger::instance().shouldLog(level)) { \
            std::ostringstream __debug_stream; \
            __debug_stream << message; \
            astra::DebugLogger::instance().logIndented(level, category, __debug_stream.str(), indent); \
        } \
    } while(0)

/**
 * RAII helper for logging function entry/exit.
 */
class DebugScope {
public:
    DebugScope(DebugLevel level, DebugCategory category, const std::string& name)
        : level_(level), category_(category), name_(name) {
        DEBUG_LOG(level_, category_, "Entering: " << name_);
    }
    
    ~DebugScope() {
        DEBUG_LOG(level_, category_, "Exiting: " << name_);
    }
    
private:
    DebugLevel level_;
    DebugCategory category_;
    std::string name_;
};

#define DEBUG_SCOPE(level, category, name) \
    astra::DebugScope __debug_scope(level, category, name)

} // namespace astra

#endif // ASTRA_DEBUG_LOGGER_HPP
