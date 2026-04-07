/**
 * Builtins.hpp - Built-in functions for the Astra language
 *
 * Provides the standard library functions that are automatically
 * available in every Astra program.
 */

#ifndef ASTRA_BUILTINS_HPP
#define ASTRA_BUILTINS_HPP

#include "runtime/Value.hpp"
#include <string>
#include <vector>
#include <functional>
#include <unordered_map>

namespace astra {

/**
 * Built-in function type.
 */
using BuiltinFunction = std::function<Value(const std::vector<Value>&)>;

/**
 * Registry of all built-in functions.
 */
class BuiltinRegistry {
public:
    /**
     * Get the singleton instance.
     */
    static BuiltinRegistry& instance() {
        static BuiltinRegistry registry;
        return registry;
    }

    /**
     * Register a built-in function.
     */
    void registerBuiltin(const std::string& name, BuiltinFunction func) {
        builtins_[name] = func;
    }

    /**
     * Get a built-in function by name.
     * Returns nullptr if not found.
     */
    BuiltinFunction getBuiltin(const std::string& name) const {
        auto it = builtins_.find(name);
        if (it != builtins_.end()) {
            return it->second;
        }
        return nullptr;
    }

    /**
     * Check if a built-in exists.
     */
    bool hasBuiltin(const std::string& name) const {
        return builtins_.find(name) != builtins_.end();
    }

    /**
     * Get all registered builtin names.
     */
    std::vector<std::string> getBuiltinNames() const {
        std::vector<std::string> names;
        for (const auto& [name, _] : builtins_) {
            names.push_back(name);
        }
        return names;
    }

private:
    BuiltinRegistry() = default;
    std::unordered_map<std::string, BuiltinFunction> builtins_;
};

/**
 * Initialize all built-in functions.
 * Called once at program startup.
 */
void initializeBuiltins();

// ============================================================================
// Built-in function implementations
// ============================================================================

namespace builtins {

/**
 * print(value) - Print a value to stdout.
 */
Value print(const std::vector<Value>& args);

/**
 * len(array|string) - Return the length of an array or string.
 */
Value len(const std::vector<Value>& args);

/**
 * str(value) - Convert a value to a string.
 */
Value str(const std::vector<Value>& args);

/**
 * int(value) - Convert a value to an integer.
 */
Value int_(const std::vector<Value>& args);

/**
 * float(value) - Convert a value to a float.
 */
Value float_(const std::vector<Value>& args);

/**
 * bool(value) - Convert a value to a boolean.
 */
Value bool_(const std::vector<Value>& args);

/**
 * type(value) - Return the type name of a value.
 */
Value type(const std::vector<Value>& args);

/**
 * args() - Return command-line arguments as an array.
 */
Value args(const std::vector<Value>& args);

/**
 * arg_count() - Return the number of command-line arguments.
 */
Value arg_count(const std::vector<Value>& args);

/**
 * arg(index) - Get a command-line argument by index.
 */
Value arg(const std::vector<Value>& args);

/**
 * range(start, end) - Generate a range of integers.
 */
Value range(const std::vector<Value>& args);

/**
 * array(size) - Create an array of given size (initialized to none).
 */
Value array(const std::vector<Value>& args);

/**
 * push(array, value) - Append a value to an array.
 */
Value push(const std::vector<Value>& args);

/**
 * pop(array) - Remove and return the last element of an array.
 */
Value pop(const std::vector<Value>& args);

/**
 * insert(array, index, value) - Insert a value at an index.
 */
Value insert(const std::vector<Value>& args);

/**
 * remove(array, index) - Remove an element at an index.
 */
Value remove(const std::vector<Value>& args);

/**
 * keys(map) - Get all keys from a map.
 */
Value keys(const std::vector<Value>& args);

/**
 * values(map) - Get all values from a map.
 */
Value values(const std::vector<Value>& args);

/**
 * has(map, key) - Check if a map has a key.
 */
Value has(const std::vector<Value>& args);

/**
 * error(message) - Raise a runtime error.
 */
Value error(const std::vector<Value>& args);

/**
 * panic(message) - Panic and abort execution.
 */
Value panic(const std::vector<Value>& args);

} // namespace builtins

} // namespace astra

#endif // ASTRA_BUILTINS_HPP
