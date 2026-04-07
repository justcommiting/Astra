/**
 * String.hpp - Standard library String module for Astra
 * 
 * Provides string manipulation functions:
 * - Basic: len, concat, repeat
 * - Case: upper, lower, capitalize, title
 * - Trimming: trim, ltrim, rtrim
 * - Search: contains, startswith, endswith, find, rfind
 * - Modification: replace, substr, split, join
 * - Conversion: to_int, to_float, to_bool
 */

#ifndef ASTRA_STDLIB_STRING_HPP
#define ASTRA_STDLIB_STRING_HPP

#include "runtime/Value.hpp"
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <sstream>

namespace astra {
namespace stdlib {

/**
 * String module - provides string manipulation functions for Astra.
 */
class String {
public:
    // ========================================================================
    // Basic string functions
    // ========================================================================
    
    /**
     * Get the length of a string.
     */
    static Value len(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(static_cast<int64_t>(0));
        }
        return Value(static_cast<int64_t>(args[0].asString().length()));
    }
    
    /**
     * Concatenate multiple strings.
     */
    static Value concat(const std::vector<Value>& args) {
        std::string result;
        for (const auto& arg : args) {
            result += arg.toString();
        }
        return Value(result);
    }
    
    /**
     * Repeat a string n times.
     */
    static Value repeat(const std::vector<Value>& args) {
        if (args.size() < 2) return args.empty() ? Value("") : args[0];
        
        std::string str = args[0].toString();
        int64_t count = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        
        if (count <= 0) return Value("");
        
        std::string result;
        result.reserve(str.length() * static_cast<size_t>(count));
        for (int64_t i = 0; i < count; ++i) {
            result += str;
        }
        return Value(result);
    }
    
    /**
     * Get a character at a specific index (returns string of length 1).
     */
    static Value char_at(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) return Value("");
        
        const std::string& str = args[0].asString();
        int64_t index = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        
        // Handle negative indices (from end)
        if (index < 0) {
            index = static_cast<int64_t>(str.length()) + index;
        }
        
        if (index < 0 || static_cast<size_t>(index) >= str.length()) {
            return Value("");
        }
        
        return Value(std::string(1, str[static_cast<size_t>(index)]));
    }
    
    // ========================================================================
    // Case conversion functions
    // ========================================================================
    
    /**
     * Convert string to uppercase.
     */
    static Value upper(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        std::transform(str.begin(), str.end(), str.begin(), 
            [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        return Value(str);
    }
    
    /**
     * Convert string to lowercase.
     */
    static Value lower(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        std::transform(str.begin(), str.end(), str.begin(), 
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return Value(str);
    }
    
    /**
     * Capitalize first character.
     */
    static Value capitalize(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        if (!str.empty()) {
            str[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(str[0])));
            for (size_t i = 1; i < str.length(); ++i) {
                str[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(str[i])));
            }
        }
        return Value(str);
    }
    
    /**
     * Title case: capitalize first letter of each word.
     */
    static Value title(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        bool capitalize_next = true;
        
        for (size_t i = 0; i < str.length(); ++i) {
            unsigned char c = static_cast<unsigned char>(str[i]);
            if (std::isspace(c)) {
                capitalize_next = true;
            } else if (capitalize_next) {
                str[i] = static_cast<char>(std::toupper(c));
                capitalize_next = false;
            } else {
                str[i] = static_cast<char>(std::tolower(c));
            }
        }
        return Value(str);
    }
    
    /**
     * Swap case of each character.
     */
    static Value swapcase(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        for (size_t i = 0; i < str.length(); ++i) {
            unsigned char c = static_cast<unsigned char>(str[i]);
            if (std::isupper(c)) {
                str[i] = static_cast<char>(std::tolower(c));
            } else if (std::islower(c)) {
                str[i] = static_cast<char>(std::toupper(c));
            }
        }
        return Value(str);
    }
    
    // ========================================================================
    // Trimming functions
    // ========================================================================
    
    /**
     * Trim whitespace from both ends.
     */
    static Value trim(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        
        // Trim leading
        size_t start = 0;
        while (start < str.length() && std::isspace(static_cast<unsigned char>(str[start]))) {
            ++start;
        }
        
        // Trim trailing
        size_t end = str.length();
        while (end > start && std::isspace(static_cast<unsigned char>(str[end - 1]))) {
            --end;
        }
        
        return Value(str.substr(start, end - start));
    }
    
    /**
     * Trim whitespace from left side.
     */
    static Value ltrim(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        size_t start = 0;
        while (start < str.length() && std::isspace(static_cast<unsigned char>(str[start]))) {
            ++start;
        }
        
        return Value(str.substr(start));
    }
    
    /**
     * Trim whitespace from right side.
     */
    static Value rtrim(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        size_t end = str.length();
        while (end > 0 && std::isspace(static_cast<unsigned char>(str[end - 1]))) {
            --end;
        }
        
        return Value(str.substr(0, end));
    }
    
    // ========================================================================
    // Search functions
    // ========================================================================
    
    /**
     * Check if string contains substring.
     */
    static Value contains(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) return Value(false);
        
        const std::string& str = args[0].asString();
        std::string substr = args[1].toString();
        
        return Value(str.find(substr) != std::string::npos);
    }
    
    /**
     * Check if string starts with prefix.
     */
    static Value startswith(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) return Value(false);
        
        const std::string& str = args[0].asString();
        std::string prefix = args[1].toString();
        
        if (prefix.length() > str.length()) return Value(false);
        return Value(str.compare(0, prefix.length(), prefix) == 0);
    }
    
    /**
     * Check if string ends with suffix.
     */
    static Value endswith(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) return Value(false);
        
        const std::string& str = args[0].asString();
        std::string suffix = args[1].toString();
        
        if (suffix.length() > str.length()) return Value(false);
        return Value(str.compare(str.length() - suffix.length(), suffix.length(), suffix) == 0);
    }
    
    /**
     * Find first occurrence of substring. Returns -1 if not found.
     */
    static Value find(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) return Value(static_cast<int64_t>(-1));
        
        const std::string& str = args[0].asString();
        std::string substr = args[1].toString();
        
        size_t start = 0;
        if (args.size() >= 3) {
            start = static_cast<size_t>(args[2].toNumber());
        }
        
        size_t pos = str.find(substr, start);
        if (pos == std::string::npos) {
            return Value(static_cast<int64_t>(-1));
        }
        return Value(static_cast<int64_t>(pos));
    }
    
    /**
     * Find last occurrence of substring. Returns -1 if not found.
     */
    static Value rfind(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) return Value(static_cast<int64_t>(-1));
        
        const std::string& str = args[0].asString();
        std::string substr = args[1].toString();
        
        size_t pos = str.rfind(substr);
        if (pos == std::string::npos) {
            return Value(static_cast<int64_t>(-1));
        }
        return Value(static_cast<int64_t>(pos));
    }
    
    /**
     * Count occurrences of substring.
     */
    static Value count(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString()) return Value(static_cast<int64_t>(0));
        
        const std::string& str = args[0].asString();
        std::string substr = args[1].toString();
        
        if (substr.empty()) return Value(static_cast<int64_t>(str.length() + 1));
        
        int64_t count = 0;
        size_t pos = 0;
        while ((pos = str.find(substr, pos)) != std::string::npos) {
            ++count;
            pos += substr.length();
        }
        
        return Value(count);
    }
    
    // ========================================================================
    // Modification functions
    // ========================================================================
    
    /**
     * Replace all occurrences of a substring.
     */
    static Value replace(const std::vector<Value>& args) {
        if (args.size() < 3 || !args[0].isString()) {
            return args.empty() ? Value("") : args[0];
        }
        
        std::string str = args[0].asString();
        std::string old_str = args[1].toString();
        std::string new_str = args[2].toString();
        
        if (old_str.empty()) return Value(str);
        
        size_t pos = 0;
        while ((pos = str.find(old_str, pos)) != std::string::npos) {
            str.replace(pos, old_str.length(), new_str);
            pos += new_str.length();
        }
        
        return Value(str);
    }
    
    /**
     * Get a substring.
     */
    static Value substr(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) return Value("");
        
        const std::string& str = args[0].asString();
        
        int64_t start = 0;
        if (args.size() >= 2) {
            start = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        }
        
        // Handle negative start (from end)
        if (start < 0) {
            start = static_cast<int64_t>(str.length()) + start;
            if (start < 0) start = 0;
        }
        
        if (static_cast<size_t>(start) >= str.length()) {
            return Value("");
        }
        
        size_t length = str.length() - static_cast<size_t>(start);
        if (args.size() >= 3) {
            int64_t len_arg = args[2].isInt() ? args[2].asInt() : static_cast<int64_t>(args[2].toNumber());
            if (len_arg < 0) {
                length = 0;
            } else {
                length = static_cast<size_t>(len_arg);
            }
        }
        
        return Value(str.substr(static_cast<size_t>(start), length));
    }
    
    /**
     * Split a string by delimiter.
     * 
     * NOTE: Currently returns only the first split element due to arrays
     * not being fully implemented. This is a temporary limitation.
     * 
     * @param str The string to split
     * @param delimiter The delimiter to split on (default: space)
     * @return First element before the delimiter (temporary)
     */
    static Value split(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) return Value("");
        
        const std::string& str = args[0].asString();
        std::string delimiter = " ";
        if (args.size() >= 2) {
            delimiter = args[1].toString();
        }
        
        // NOTE: Returns only the first split element until arrays are implemented
        size_t pos = str.find(delimiter);
        if (pos == std::string::npos) {
            return Value(str);
        }
        return Value(str.substr(0, pos));
    }
    
    /**
     * Reverse a string.
     */
    static Value reverse(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        std::reverse(str.begin(), str.end());
        return Value(str);
    }
    
    /**
     * Pad string on the left to reach specified width.
     */
    static Value lpad(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        size_t width = 0;
        std::string pad = " ";
        
        if (args.size() >= 2) {
            width = static_cast<size_t>(args[1].toNumber());
        }
        if (args.size() >= 3) {
            pad = args[2].toString();
            if (pad.empty()) pad = " ";
        }
        
        if (str.length() >= width) return Value(str);
        
        std::string result;
        size_t padding_needed = width - str.length();
        while (result.length() < padding_needed) {
            result += pad;
        }
        result = result.substr(0, padding_needed) + str;
        
        return Value(result);
    }
    
    /**
     * Pad string on the right to reach specified width.
     */
    static Value rpad(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        std::string str = args[0].toString();
        size_t width = 0;
        std::string pad = " ";
        
        if (args.size() >= 2) {
            width = static_cast<size_t>(args[1].toNumber());
        }
        if (args.size() >= 3) {
            pad = args[2].toString();
            if (pad.empty()) pad = " ";
        }
        
        if (str.length() >= width) return Value(str);
        
        std::string result = str;
        while (result.length() < width) {
            result += pad;
        }
        
        return Value(result.substr(0, width));
    }
    
    // ========================================================================
    // Type checking functions
    // ========================================================================
    
    /**
     * Check if string contains only digits.
     */
    static Value isdigit(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) return Value(false);
        
        const std::string& str = args[0].asString();
        if (str.empty()) return Value(false);
        
        return Value(std::all_of(str.begin(), str.end(), 
            [](unsigned char c) { return std::isdigit(c) != 0; }));
    }
    
    /**
     * Check if string contains only alphabetic characters.
     */
    static Value isalpha(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) return Value(false);
        
        const std::string& str = args[0].asString();
        if (str.empty()) return Value(false);
        
        return Value(std::all_of(str.begin(), str.end(), 
            [](unsigned char c) { return std::isalpha(c) != 0; }));
    }
    
    /**
     * Check if string contains only alphanumeric characters.
     */
    static Value isalnum(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) return Value(false);
        
        const std::string& str = args[0].asString();
        if (str.empty()) return Value(false);
        
        return Value(std::all_of(str.begin(), str.end(), 
            [](unsigned char c) { return std::isalnum(c) != 0; }));
    }
    
    /**
     * Check if string contains only whitespace.
     */
    static Value isspace(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) return Value(false);
        
        const std::string& str = args[0].asString();
        if (str.empty()) return Value(false);
        
        return Value(std::all_of(str.begin(), str.end(), 
            [](unsigned char c) { return std::isspace(c) != 0; }));
    }
    
    /**
     * Check if string is lowercase.
     */
    static Value islower(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) return Value(false);
        
        const std::string& str = args[0].asString();
        if (str.empty()) return Value(false);
        
        bool has_lower = false;
        for (unsigned char c : str) {
            if (std::isupper(c)) return Value(false);
            if (std::islower(c)) has_lower = true;
        }
        return Value(has_lower);
    }
    
    /**
     * Check if string is uppercase.
     */
    static Value isupper(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) return Value(false);
        
        const std::string& str = args[0].asString();
        if (str.empty()) return Value(false);
        
        bool has_upper = false;
        for (unsigned char c : str) {
            if (std::islower(c)) return Value(false);
            if (std::isupper(c)) has_upper = true;
        }
        return Value(has_upper);
    }
    
    // ========================================================================
    // Conversion functions
    // ========================================================================
    
    /**
     * Convert string to integer.
     */
    static Value to_int(const std::vector<Value>& args) {
        if (args.empty()) return Value(static_cast<int64_t>(0));
        
        if (args[0].isInt()) return args[0];
        if (args[0].isFloat()) return Value(static_cast<int64_t>(args[0].asFloat()));
        if (args[0].isBool()) return Value(static_cast<int64_t>(args[0].asBool() ? 1 : 0));
        
        if (args[0].isString()) {
            try {
                return Value(static_cast<int64_t>(std::stoll(args[0].asString())));
            } catch (...) {
                return Value(static_cast<int64_t>(0));
            }
        }
        
        return Value(static_cast<int64_t>(0));
    }
    
    /**
     * Convert string to float.
     */
    static Value to_float(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        
        if (args[0].isFloat()) return args[0];
        if (args[0].isInt()) return Value(static_cast<double>(args[0].asInt()));
        if (args[0].isBool()) return Value(args[0].asBool() ? 1.0 : 0.0);
        
        if (args[0].isString()) {
            try {
                return Value(std::stod(args[0].asString()));
            } catch (...) {
                return Value(0.0);
            }
        }
        
        return Value(0.0);
    }
    
    /**
     * Get ASCII/Unicode code point of first character.
     */
    static Value ord(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) return Value(static_cast<int64_t>(0));
        
        const std::string& str = args[0].asString();
        if (str.empty()) return Value(static_cast<int64_t>(0));
        
        return Value(static_cast<int64_t>(static_cast<unsigned char>(str[0])));
    }
    
    /**
     * Get character from ASCII code point.
     * 
     * NOTE: Currently only supports ASCII (0-127). Values outside this range
     * return an empty string. Full Unicode support is planned for a future release.
     * 
     * @param code ASCII code point (0-127)
     * @return Single character string, or empty string if code is out of range
     */
    static Value chr(const std::vector<Value>& args) {
        if (args.empty()) return Value("");
        
        int64_t code = args[0].isInt() ? args[0].asInt() : static_cast<int64_t>(args[0].toNumber());
        
        if (code < 0 || code > 127) {
            return Value("");  // ASCII only - Unicode support planned
        }
        
        return Value(std::string(1, static_cast<char>(code)));
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_STRING_HPP
