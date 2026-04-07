/**
 * Array.hpp - Standard library Array module for Astra
 * 
 * Provides bounds-checked array operations for memory-safe collection handling:
 * - Creation: array, array_of
 * - Access: array_get, array_set (bounds-checked)
 * - Modification: array_push, array_pop, array_insert, array_remove
 * - Query: array_len, array_empty, array_contains, array_find
 * - Transformation: array_map, array_filter, array_slice, array_concat
 * 
 * All access operations are bounds-checked to prevent buffer overflows.
 */

#ifndef ASTRA_STDLIB_ARRAY_HPP
#define ASTRA_STDLIB_ARRAY_HPP

#include "runtime/Value.hpp"
#include <vector>
#include <stdexcept>
#include <algorithm>

namespace astra {
namespace stdlib {

/**
 * IndexOutOfBoundsError - thrown when array access is out of bounds.
 * This ensures memory safety by preventing invalid memory access.
 */
class IndexOutOfBoundsError : public std::runtime_error {
public:
    IndexOutOfBoundsError(int64_t index, size_t size)
        : std::runtime_error("Index " + std::to_string(index) + 
                            " out of bounds for array of size " + std::to_string(size)),
          index_(index), size_(size) {}
    
    int64_t index() const { return index_; }
    size_t size() const { return size_; }
    
private:
    int64_t index_;
    size_t size_;
};

/**
 * Array module - provides bounds-checked array operations for Astra.
 * 
 * Memory Safety Features:
 * - All index access is bounds-checked
 * - Negative indices are supported (from end of array)
 * - Invalid operations throw descriptive errors
 */
class Array {
public:
    // ========================================================================
    // Array Creation
    // ========================================================================
    
    /**
     * Create an empty array.
     * Usage: array() -> []
     */
    static Value array(const std::vector<Value>& args) {
        std::vector<Value> elements;
        for (const auto& arg : args) {
            elements.push_back(arg);
        }
        return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
    }
    
    /**
     * Create an array filled with a value.
     * Usage: array_of(value, count) -> [value, value, ...]
     */
    static Value array_of(const std::vector<Value>& args) {
        if (args.size() < 2) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }
        
        Value fillValue = args[0];
        int64_t count = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        
        if (count < 0) count = 0;
        
        std::vector<Value> elements;
        elements.reserve(static_cast<size_t>(count));
        for (int64_t i = 0; i < count; ++i) {
            elements.push_back(fillValue);
        }
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
    }
    
    // ========================================================================
    // Bounds-Checked Access (Memory Safety)
    // ========================================================================
    
    /**
     * Get element at index with bounds checking.
     * Usage: array_get(arr, index) -> element
     * 
     * Throws IndexOutOfBoundsError if index is invalid.
     * Supports negative indices (from end).
     */
    static Value array_get(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isArray()) {
            return Value(); // Return none for invalid input
        }
        
        const auto& elements = args[0].arrayObject()->elements();
        int64_t index = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        
        // Handle negative indices (from end)
        if (index < 0) {
            index = static_cast<int64_t>(elements.size()) + index;
        }
        
        // Bounds check for memory safety
        if (index < 0 || static_cast<size_t>(index) >= elements.size()) {
            throw IndexOutOfBoundsError(args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber()), 
                                       elements.size());
        }
        
        return elements[static_cast<size_t>(index)];
    }
    
    /**
     * Set element at index with bounds checking (returns new array - immutable).
     * Usage: array_set(arr, index, value) -> new_array
     * 
     * Returns a new array with the element set (copy-on-write semantics).
     * Throws IndexOutOfBoundsError if index is invalid.
     */
    static Value array_set(const std::vector<Value>& args) {
        if (args.size() < 3 || !args[0].isArray()) {
            return args.empty() ? Value(ArcPtr<ArrayObject>(new ArrayObject())) : args[0];
        }
        
        const auto& oldElements = args[0].arrayObject()->elements();
        int64_t index = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        Value newValue = args[2];
        
        // Handle negative indices
        if (index < 0) {
            index = static_cast<int64_t>(oldElements.size()) + index;
        }
        
        // Bounds check for memory safety
        if (index < 0 || static_cast<size_t>(index) >= oldElements.size()) {
            throw IndexOutOfBoundsError(args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber()),
                                       oldElements.size());
        }
        
        // Create new array (copy-on-write)
        std::vector<Value> newElements = oldElements;
        newElements[static_cast<size_t>(index)] = newValue;
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(newElements)));
    }
    
    /**
     * Safe get with default value (no exception thrown).
     * Usage: array_get_or(arr, index, default) -> element or default
     */
    static Value array_get_or(const std::vector<Value>& args) {
        if (args.size() < 3 || !args[0].isArray()) {
            return args.size() >= 3 ? args[2] : Value();
        }
        
        const auto& elements = args[0].arrayObject()->elements();
        int64_t index = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        
        // Handle negative indices
        if (index < 0) {
            index = static_cast<int64_t>(elements.size()) + index;
        }
        
        // Return default if out of bounds (safe alternative)
        if (index < 0 || static_cast<size_t>(index) >= elements.size()) {
            return args[2];
        }
        
        return elements[static_cast<size_t>(index)];
    }
    
    // ========================================================================
    // Array Modification (Returns New Arrays - Immutable Style)
    // ========================================================================

    /**
     * Add element to end of array.
     * Usage: array_push(arr, element) -> new_array
     */
    static Value array_push(const std::vector<Value>& args) {
        std::vector<Value> elements;

        if (!args.empty() && args[0].isArray()) {
            elements = args[0].arrayObject()->elements();
        }

        if (args.size() >= 2) {
            elements.push_back(args[1]);
        }

        return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
    }

    // ========================================================================
    // Array Modification (In-Place - Mutable Style)
    // ========================================================================
    // These functions modify arrays in-place when the array is uniquely owned
    // (copy-on-write semantics). Returns the same array reference.

    /**
     * Add element to end of array in-place.
     * Usage: array_push_inplace(arr, element) -> arr (modified)
     * Modifies the array in-place using copy-on-write semantics.
     */
    static Value array_push_inplace(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            return Value();
        }

        auto arrayObj = args[0].arrayObject();

        // Get mutable elements (copy-on-write happens in ArcPtr if not unique)
        auto& elements = arrayObj->mutableElements();

        if (args.size() >= 2) {
            elements.push_back(args[1]);
        }

        return args[0];  // Return same array reference
    }
    
    /**
     * Remove and return last element.
     * Usage: array_pop(arr) -> new_array (last element removed)
     */
    static Value array_pop(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }
        
        std::vector<Value> elements = args[0].arrayObject()->elements();
        if (!elements.empty()) {
            elements.pop_back();
        }
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
    }
    
    /**
     * Get the last element of array.
     * Usage: array_last(arr) -> element
     * Throws IndexOutOfBoundsError if array is empty.
     */
    static Value array_last(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            throw IndexOutOfBoundsError(-1, 0);
        }
        
        const auto& elements = args[0].arrayObject()->elements();
        if (elements.empty()) {
            throw IndexOutOfBoundsError(-1, 0);
        }
        
        return elements.back();
    }
    
    /**
     * Get the first element of array.
     * Usage: array_first(arr) -> element
     * Throws IndexOutOfBoundsError if array is empty.
     */
    static Value array_first(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            throw IndexOutOfBoundsError(0, 0);
        }
        
        const auto& elements = args[0].arrayObject()->elements();
        if (elements.empty()) {
            throw IndexOutOfBoundsError(0, 0);
        }
        
        return elements.front();
    }
    
    /**
     * Insert element at index (bounds-checked).
     * Usage: array_insert(arr, index, element) -> new_array
     */
    static Value array_insert(const std::vector<Value>& args) {
        if (args.size() < 3 || !args[0].isArray()) {
            return args.empty() ? Value(ArcPtr<ArrayObject>(new ArrayObject())) : args[0];
        }
        
        std::vector<Value> elements = args[0].arrayObject()->elements();
        int64_t index = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        
        // Handle negative indices
        if (index < 0) {
            index = static_cast<int64_t>(elements.size()) + index + 1;
        }
        
        // Clamp to valid range for insert
        if (index < 0) index = 0;
        if (static_cast<size_t>(index) > elements.size()) {
            index = static_cast<int64_t>(elements.size());
        }
        
        elements.insert(elements.begin() + index, args[2]);
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
    }
    
    /**
     * Remove element at index (bounds-checked).
     * Usage: array_remove(arr, index) -> new_array
     */
    static Value array_remove(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isArray()) {
            return args.empty() ? Value(ArcPtr<ArrayObject>(new ArrayObject())) : args[0];
        }
        
        std::vector<Value> elements = args[0].arrayObject()->elements();
        int64_t index = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        
        // Handle negative indices
        if (index < 0) {
            index = static_cast<int64_t>(elements.size()) + index;
        }
        
        // Bounds check
        if (index < 0 || static_cast<size_t>(index) >= elements.size()) {
            throw IndexOutOfBoundsError(args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber()),
                                       elements.size());
        }
        
        elements.erase(elements.begin() + index);
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
    }
    
    // ========================================================================
    // Array Query Functions
    // ========================================================================
    
    /**
     * Get length of array.
     * Usage: array_len(arr) -> int
     */
    static Value array_len(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            return Value(static_cast<int64_t>(0));
        }
        return Value(static_cast<int64_t>(args[0].arrayObject()->elements().size()));
    }
    
    /**
     * Check if array is empty.
     * Usage: array_empty(arr) -> bool
     */
    static Value array_empty(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            return Value(true);
        }
        return Value(args[0].arrayObject()->elements().empty());
    }
    
    /**
     * Check if array contains a value.
     * Usage: array_contains(arr, value) -> bool
     */
    static Value array_contains(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isArray()) {
            return Value(false);
        }
        
        const auto& elements = args[0].arrayObject()->elements();
        const Value& searchValue = args[1];
        
        for (const auto& elem : elements) {
            if (valuesEqual(elem, searchValue)) {
                return Value(true);
            }
        }
        
        return Value(false);
    }
    
    /**
     * Find index of value in array. Returns -1 if not found.
     * Usage: array_find(arr, value) -> int
     */
    static Value array_find(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isArray()) {
            return Value(static_cast<int64_t>(-1));
        }
        
        const auto& elements = args[0].arrayObject()->elements();
        const Value& searchValue = args[1];
        
        for (size_t i = 0; i < elements.size(); ++i) {
            if (valuesEqual(elements[i], searchValue)) {
                return Value(static_cast<int64_t>(i));
            }
        }
        
        return Value(static_cast<int64_t>(-1));
    }
    
    // ========================================================================
    // Array Transformation Functions
    // ========================================================================
    
    /**
     * Get a slice of the array (bounds-safe).
     * Usage: array_slice(arr, start, end) -> new_array
     * Negative indices count from end.
     */
    static Value array_slice(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }
        
        const auto& elements = args[0].arrayObject()->elements();
        int64_t start = 0;
        int64_t end = static_cast<int64_t>(elements.size());
        
        if (args.size() >= 2) {
            start = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        }
        if (args.size() >= 3) {
            end = args[2].isInt() ? args[2].asInt() : static_cast<int64_t>(args[2].toNumber());
        }
        
        // Handle negative indices
        if (start < 0) {
            start = static_cast<int64_t>(elements.size()) + start;
        }
        if (end < 0) {
            end = static_cast<int64_t>(elements.size()) + end;
        }
        
        // Clamp to valid range (safe - no exceptions)
        if (start < 0) start = 0;
        if (end < 0) end = 0;
        if (static_cast<size_t>(start) > elements.size()) {
            start = static_cast<int64_t>(elements.size());
        }
        if (static_cast<size_t>(end) > elements.size()) {
            end = static_cast<int64_t>(elements.size());
        }
        if (start > end) start = end;
        
        std::vector<Value> result(elements.begin() + start, elements.begin() + end);
        return Value(ArcPtr<ArrayObject>(new ArrayObject(result)));
    }
    
    /**
     * Concatenate two arrays.
     * Usage: array_concat(arr1, arr2) -> new_array
     */
    static Value array_concat(const std::vector<Value>& args) {
        std::vector<Value> result;
        
        for (const auto& arg : args) {
            if (arg.isArray()) {
                const auto& elements = arg.arrayObject()->elements();
                result.insert(result.end(), elements.begin(), elements.end());
            }
        }
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(result)));
    }
    
    /**
     * Reverse an array.
     * Usage: array_reverse(arr) -> new_array
     */
    static Value array_reverse(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }
        
        std::vector<Value> elements = args[0].arrayObject()->elements();
        std::reverse(elements.begin(), elements.end());
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
    }
    
    /**
     * Join array elements into a string.
     * Usage: array_join(arr, separator) -> string
     */
    static Value array_join(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            return Value("");
        }
        
        const auto& elements = args[0].arrayObject()->elements();
        std::string separator = "";
        if (args.size() >= 2) {
            separator = args[1].toString();
        }
        
        std::string result;
        bool first = true;
        for (const auto& elem : elements) {
            if (!first) result += separator;
            result += elem.toString();
            first = false;
        }
        
        return Value(result);
    }
    
private:
    /**
     * Helper to compare two values for equality.
     */
    static bool valuesEqual(const Value& a, const Value& b) {
        if (a.type() != b.type()) {
            // Allow numeric comparison across int/float
            if (a.isNumeric() && b.isNumeric()) {
                return a.toNumber() == b.toNumber();
            }
            return false;
        }
        
        switch (a.type()) {
            case Value::Type::None:
                return true;
            case Value::Type::Int:
                return a.asInt() == b.asInt();
            case Value::Type::Float:
                return a.asFloat() == b.asFloat();
            case Value::Type::Bool:
                return a.asBool() == b.asBool();
            case Value::Type::String:
                return a.asString() == b.asString();
            default:
                return false;
        }
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_ARRAY_HPP
