/**
 * IO.hpp - Standard library I/O module for Astra
 * 
 * Provides file I/O functions (all static utility methods):
 * - read_file(path) - Read entire file contents
 * - write_file(path, content) - Write content to file
 * - append_file(path, content) - Append content to file
 * - read_lines(path) - Read file as array of lines
 * - write_lines(path, lines) - Write array of lines to file
 * - file_exists(path) - Check if file exists
 * - delete_file(path) - Delete a file
 * - rename_file(old, new) - Rename/move a file
 */

#ifndef ASTRA_STDLIB_IO_HPP
#define ASTRA_STDLIB_IO_HPP

#include "runtime/Value.hpp"
#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>

namespace astra {
namespace stdlib {

/**
 * IO module - provides file I/O functions for Astra.
 */
class IO {
public:
    /**
     * Read entire file contents as a string.
     * Returns empty string if file doesn't exist or cannot be read.
     */
    static Value read_file(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value("");
        }
        
        const std::string& path = args[0].asString();
        std::ifstream file(path);
        
        if (!file.is_open()) {
            return Value("");
        }
        
        std::stringstream buffer;
        buffer << file.rdbuf();
        return Value(buffer.str());
    }
    
    /**
     * Write content to a file (creates or overwrites).
     * Returns true on success, false on failure.
     */
    static Value write_file(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) {
            return Value(false);
        }
        
        const std::string& path = args[0].asString();
        std::string content = args[1].toString();
        
        std::ofstream file(path);
        if (!file.is_open()) {
            return Value(false);
        }
        
        file << content;
        return Value(true);
    }
    
    /**
     * Append content to a file (creates if doesn't exist).
     * Returns true on success, false on failure.
     */
    static Value append_file(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) {
            return Value(false);
        }
        
        const std::string& path = args[0].asString();
        std::string content = args[1].toString();
        
        std::ofstream file(path, std::ios::app);
        if (!file.is_open()) {
            return Value(false);
        }
        
        file << content;
        return Value(true);
    }
    
    /**
     * Read lines from a file as an array.
     * Returns all lines as an array of strings.
     */
    static Value read_lines(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value("");
        }
        
        const std::string& path = args[0].asString();
        std::ifstream file(path);
        
        if (!file.is_open()) {
            return Value("");
        }
        
        // Read all lines into an array
        std::vector<Value> lines;
        std::string line;
        while (std::getline(file, line)) {
            lines.push_back(Value(line));
        }

        return Value(ArcPtr<ArrayObject>(new ArrayObject(lines)));
    }
    
    /**
     * Write lines to a file from an array.
     * Each element is written on its own line.
     */
    static Value write_lines(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) {
            return Value(false);
        }
        
        const std::string& path = args[0].asString();
        std::ofstream file(path);
        
        if (!file.is_open()) {
            return Value(false);
        }
        
        if (args[1].isArray()) {
            for (const auto& elem : args[1].asArray()) {
                file << elem.toString() << "\n";
            }
        } else {
            file << args[1].toString() << "\n";
        }
        
        return Value(true);
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_IO_HPP
