/**
 * Builtins.cpp - Built-in functions and operations for Astra
 * 
 * Provides:
 * - print() function
 * - Type conversion functions
 * - Basic I/O operations
 */

#include "runtime/Value.hpp"
#include <iostream>
#include <sstream>
#include <cmath>
#include <limits>

namespace astra {

/**
 * Built-in function registry.
 */
class Builtins {
public:
    /**
     * Print a value to stdout.
     */
    static void print(const Value& value) {
        std::cout << value.toString() << std::endl;
    }
    
    /**
     * Print multiple values to stdout.
     */
    static void print(const std::vector<Value>& values) {
        bool first = true;
        for (const auto& value : values) {
            if (!first) std::cout << " ";
            std::cout << value.toString();
            first = false;
        }
        std::cout << std::endl;
    }
    
    /**
     * Convert a value to integer.
     */
    static Value toInt(const Value& value) {
        switch (value.type()) {
            case Value::Type::Int:
                return value;
            case Value::Type::Float:
                return Value(static_cast<int64_t>(value.asFloat()));
            case Value::Type::Bool:
                return Value(static_cast<int64_t>(value.asBool() ? 1 : 0));
            case Value::Type::String:
                try {
                    return Value(static_cast<int64_t>(std::stoll(value.asString())));
                } catch (...) {
                    return Value(static_cast<int64_t>(0));
                }
            default:
                return Value(static_cast<int64_t>(0));
        }
    }
    
    /**
     * Convert a value to float.
     */
    static Value toFloat(const Value& value) {
        switch (value.type()) {
            case Value::Type::Int:
                return Value(static_cast<double>(value.asInt()));
            case Value::Type::Float:
                return value;
            case Value::Type::Bool:
                return Value(value.asBool() ? 1.0 : 0.0);
            case Value::Type::String:
                try {
                    return Value(std::stod(value.asString()));
                } catch (...) {
                    return Value(0.0);
                }
            default:
                return Value(0.0);
        }
    }
    
    /**
     * Convert a value to boolean.
     */
    static Value toBool(const Value& value) {
        return Value(value.toBool());
    }
    
    /**
     * Convert a value to string.
     */
    static Value toString(const Value& value) {
        return Value(value.toString());
    }
    
    /**
     * Get the type of a value as a string.
     */
    static Value typeOf(const Value& value) {
        switch (value.type()) {
            case Value::Type::None: return Value("none");
            case Value::Type::Int: return Value("int");
            case Value::Type::Float: return Value("float");
            case Value::Type::Bool: return Value("bool");
            case Value::Type::String: return Value("string");
            case Value::Type::Array: return Value("array");
            case Value::Type::Map: return Value("map");
            case Value::Type::Function: return Value("function");
            case Value::Type::Grid: return Value("grid");
        }
        return Value("unknown");
    }
    
    /**
     * Get the length of a value (for strings and arrays).
     */
    static Value len(const Value& value) {
        switch (value.type()) {
            case Value::Type::String:
                return Value(static_cast<int64_t>(value.asString().length()));
            case Value::Type::Array:
                return Value(static_cast<int64_t>(value.arrayObject()->size()));
            default:
                return Value(static_cast<int64_t>(0));
        }
    }
    
    // Math functions
    
    static Value abs(const Value& value) {
        if (value.isInt()) {
            int64_t v = value.asInt();
            return Value(v < 0 ? -v : v);
        } else if (value.isFloat()) {
            return Value(std::abs(value.asFloat()));
        }
        return Value(0.0);
    }
    
    static Value min(const Value& a, const Value& b) {
        double va = a.toNumber();
        double vb = b.toNumber();
        if (a.isInt() && b.isInt()) {
            return Value(static_cast<int64_t>(va < vb ? va : vb));
        }
        return Value(va < vb ? va : vb);
    }
    
    static Value max(const Value& a, const Value& b) {
        double va = a.toNumber();
        double vb = b.toNumber();
        if (a.isInt() && b.isInt()) {
            return Value(static_cast<int64_t>(va > vb ? va : vb));
        }
        return Value(va > vb ? va : vb);
    }
    
    static Value sqrt(const Value& value) {
        return Value(std::sqrt(value.toNumber()));
    }
    
    static Value pow(const Value& base, const Value& exp) {
        return Value(std::pow(base.toNumber(), exp.toNumber()));
    }
};

/**
 * Binary operation helpers.
 */
class Operations {
public:
    // Arithmetic
    
    static Value add(const Value& left, const Value& right) {
        // String concatenation
        if (left.isString() || right.isString()) {
            return Value(left.toString() + right.toString());
        }
        
        // Numeric addition
        if (left.isFloat() || right.isFloat()) {
            return Value(left.toNumber() + right.toNumber());
        }
        
        if (left.isInt() && right.isInt()) {
            return Value(left.asInt() + right.asInt());
        }
        
        return Value(left.toNumber() + right.toNumber());
    }
    
    static Value sub(const Value& left, const Value& right) {
        if (left.isFloat() || right.isFloat()) {
            return Value(left.toNumber() - right.toNumber());
        }
        
        if (left.isInt() && right.isInt()) {
            return Value(left.asInt() - right.asInt());
        }
        
        return Value(left.toNumber() - right.toNumber());
    }
    
    static Value mul(const Value& left, const Value& right) {
        if (left.isFloat() || right.isFloat()) {
            return Value(left.toNumber() * right.toNumber());
        }
        
        if (left.isInt() && right.isInt()) {
            return Value(left.asInt() * right.asInt());
        }
        
        return Value(left.toNumber() * right.toNumber());
    }
    
    static Value div(const Value& left, const Value& right) {
        double divisor = right.toNumber();
        if (divisor == 0.0) {
            // Return infinity for division by zero
            return Value(std::numeric_limits<double>::infinity());
        }
        
        return Value(left.toNumber() / divisor);
    }
    
    static Value mod(const Value& left, const Value& right) {
        if (left.isInt() && right.isInt()) {
            int64_t divisor = right.asInt();
            if (divisor == 0) {
                return Value(static_cast<int64_t>(0));
            }
            return Value(left.asInt() % divisor);
        }
        
        return Value(std::fmod(left.toNumber(), right.toNumber()));
    }
    
    static Value neg(const Value& value) {
        if (value.isInt()) {
            return Value(-value.asInt());
        }
        return Value(-value.toNumber());
    }
    
    // Comparison
    
    static Value eq(const Value& left, const Value& right) {
        if (left.type() != right.type()) {
            // Different types are not equal (except numeric comparison)
            if (left.isNumeric() && right.isNumeric()) {
                return Value(left.toNumber() == right.toNumber());
            }
            return Value(false);
        }
        
        switch (left.type()) {
            case Value::Type::None:
                return Value(true);
            case Value::Type::Int:
                return Value(left.asInt() == right.asInt());
            case Value::Type::Float:
                return Value(left.asFloat() == right.asFloat());
            case Value::Type::Bool:
                return Value(left.asBool() == right.asBool());
            case Value::Type::String:
                return Value(left.asString() == right.asString());
            default:
                return Value(false);
        }
    }
    
    static Value neq(const Value& left, const Value& right) {
        return Value(!eq(left, right).asBool());
    }
    
    static Value lt(const Value& left, const Value& right) {
        if (left.isString() && right.isString()) {
            return Value(left.asString() < right.asString());
        }
        return Value(left.toNumber() < right.toNumber());
    }
    
    static Value lte(const Value& left, const Value& right) {
        if (left.isString() && right.isString()) {
            return Value(left.asString() <= right.asString());
        }
        return Value(left.toNumber() <= right.toNumber());
    }
    
    static Value gt(const Value& left, const Value& right) {
        if (left.isString() && right.isString()) {
            return Value(left.asString() > right.asString());
        }
        return Value(left.toNumber() > right.toNumber());
    }
    
    static Value gte(const Value& left, const Value& right) {
        if (left.isString() && right.isString()) {
            return Value(left.asString() >= right.asString());
        }
        return Value(left.toNumber() >= right.toNumber());
    }
    
    // Logical
    
    static Value logicalAnd(const Value& left, const Value& right) {
        return Value(left.toBool() && right.toBool());
    }
    
    static Value logicalOr(const Value& left, const Value& right) {
        return Value(left.toBool() || right.toBool());
    }
    
    static Value logicalNot(const Value& value) {
        return Value(!value.toBool());
    }
};

// Anchor symbol so this translation unit always emits at least one symbol.
// This avoids ranlib warnings when all implementation details are internal-only.
extern "C" void astra_builtins_object_anchor() {}

} // namespace astra
