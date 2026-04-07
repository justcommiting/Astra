/**
 * Math.hpp - Standard library Math module for Astra
 * 
 * Provides mathematical functions and constants:
 * - Basic: abs, min, max, clamp
 * - Trigonometric: sin, cos, tan, asin, acos, atan, atan2
 * - Exponential: exp, log, log10, pow, sqrt
 * - Rounding: floor, ceil, round, trunc
 * - Constants: PI, E, INF, NAN
 */

#ifndef ASTRA_STDLIB_MATH_HPP
#define ASTRA_STDLIB_MATH_HPP

#include "runtime/Value.hpp"
#include <cmath>
#include <limits>
#include <algorithm>

namespace astra {
namespace stdlib {

/**
 * Math module - provides mathematical functions for Astra.
 */
class Math {
public:
    // Mathematical constants
    static constexpr double PI = 3.14159265358979323846;
    static constexpr double E = 2.71828182845904523536;
    static constexpr double INF = std::numeric_limits<double>::infinity();
    
    // ========================================================================
    // Basic functions
    // ========================================================================
    
    /**
     * Absolute value.
     */
    static Value abs(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        const Value& v = args[0];
        
        if (v.isInt()) {
            int64_t val = v.asInt();
            return Value(val < 0 ? -val : val);
        }
        return Value(std::abs(v.toNumber()));
    }
    
    /**
     * Minimum of two or more values.
     */
    static Value min(const std::vector<Value>& args) {
        if (args.empty()) return Value(INF);
        
        double result = args[0].toNumber();
        for (size_t i = 1; i < args.size(); ++i) {
            result = std::min(result, args[i].toNumber());
        }
        
        // Return int if all args were ints
        bool allInts = std::all_of(args.begin(), args.end(), 
            [](const Value& v) { return v.isInt(); });
        if (allInts) {
            return Value(static_cast<int64_t>(result));
        }
        return Value(result);
    }
    
    /**
     * Maximum of two or more values.
     */
    static Value max(const std::vector<Value>& args) {
        if (args.empty()) return Value(-INF);
        
        double result = args[0].toNumber();
        for (size_t i = 1; i < args.size(); ++i) {
            result = std::max(result, args[i].toNumber());
        }
        
        // Return int if all args were ints
        bool allInts = std::all_of(args.begin(), args.end(), 
            [](const Value& v) { return v.isInt(); });
        if (allInts) {
            return Value(static_cast<int64_t>(result));
        }
        return Value(result);
    }
    
    /**
     * Clamp a value between min and max.
     */
    static Value clamp(const std::vector<Value>& args) {
        if (args.size() < 3) return args.empty() ? Value(0.0) : args[0];
        
        double val = args[0].toNumber();
        double lo = args[1].toNumber();
        double hi = args[2].toNumber();
        
        double result = std::max(lo, std::min(val, hi));
        
        if (args[0].isInt() && args[1].isInt() && args[2].isInt()) {
            return Value(static_cast<int64_t>(result));
        }
        return Value(result);
    }
    
    // ========================================================================
    // Trigonometric functions
    // ========================================================================
    
    /**
     * Sine (radians).
     */
    static Value sin(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        return Value(std::sin(args[0].toNumber()));
    }
    
    /**
     * Cosine (radians).
     */
    static Value cos(const std::vector<Value>& args) {
        if (args.empty()) return Value(1.0);
        return Value(std::cos(args[0].toNumber()));
    }
    
    /**
     * Tangent (radians).
     */
    static Value tan(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        return Value(std::tan(args[0].toNumber()));
    }
    
    /**
     * Arcsine (returns radians).
     */
    static Value asin(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        return Value(std::asin(args[0].toNumber()));
    }
    
    /**
     * Arccosine (returns radians).
     */
    static Value acos(const std::vector<Value>& args) {
        if (args.empty()) return Value(PI / 2);
        return Value(std::acos(args[0].toNumber()));
    }
    
    /**
     * Arctangent (returns radians).
     */
    static Value atan(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        return Value(std::atan(args[0].toNumber()));
    }
    
    /**
     * Arctangent of y/x (returns radians).
     */
    static Value atan2(const std::vector<Value>& args) {
        if (args.size() < 2) return Value(0.0);
        return Value(std::atan2(args[0].toNumber(), args[1].toNumber()));
    }
    
    /**
     * Convert degrees to radians.
     */
    static Value radians(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        return Value(args[0].toNumber() * PI / 180.0);
    }
    
    /**
     * Convert radians to degrees.
     */
    static Value degrees(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        return Value(args[0].toNumber() * 180.0 / PI);
    }
    
    // ========================================================================
    // Exponential and logarithmic functions
    // ========================================================================
    
    /**
     * e raised to the power x.
     */
    static Value exp(const std::vector<Value>& args) {
        if (args.empty()) return Value(1.0);
        return Value(std::exp(args[0].toNumber()));
    }
    
    /**
     * Natural logarithm.
     */
    static Value log(const std::vector<Value>& args) {
        if (args.empty()) return Value(-INF);
        return Value(std::log(args[0].toNumber()));
    }
    
    /**
     * Base-10 logarithm.
     */
    static Value log10(const std::vector<Value>& args) {
        if (args.empty()) return Value(-INF);
        return Value(std::log10(args[0].toNumber()));
    }
    
    /**
     * Base-2 logarithm.
     */
    static Value log2(const std::vector<Value>& args) {
        if (args.empty()) return Value(-INF);
        return Value(std::log2(args[0].toNumber()));
    }
    
    /**
     * Power: base^exponent.
     */
    static Value pow(const std::vector<Value>& args) {
        if (args.size() < 2) return Value(1.0);
        return Value(std::pow(args[0].toNumber(), args[1].toNumber()));
    }
    
    /**
     * Square root.
     */
    static Value sqrt(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        return Value(std::sqrt(args[0].toNumber()));
    }
    
    /**
     * Cube root.
     */
    static Value cbrt(const std::vector<Value>& args) {
        if (args.empty()) return Value(0.0);
        return Value(std::cbrt(args[0].toNumber()));
    }
    
    /**
     * Hypotenuse: sqrt(x^2 + y^2).
     */
    static Value hypot(const std::vector<Value>& args) {
        if (args.size() < 2) return args.empty() ? Value(0.0) : args[0];
        return Value(std::hypot(args[0].toNumber(), args[1].toNumber()));
    }
    
    // ========================================================================
    // Rounding functions
    // ========================================================================
    
    /**
     * Floor: largest integer <= x.
     */
    static Value floor(const std::vector<Value>& args) {
        if (args.empty()) return Value(static_cast<int64_t>(0));
        return Value(static_cast<int64_t>(std::floor(args[0].toNumber())));
    }
    
    /**
     * Ceiling: smallest integer >= x.
     */
    static Value ceil(const std::vector<Value>& args) {
        if (args.empty()) return Value(static_cast<int64_t>(0));
        return Value(static_cast<int64_t>(std::ceil(args[0].toNumber())));
    }
    
    /**
     * Round to nearest integer.
     */
    static Value round(const std::vector<Value>& args) {
        if (args.empty()) return Value(static_cast<int64_t>(0));
        return Value(static_cast<int64_t>(std::round(args[0].toNumber())));
    }
    
    /**
     * Truncate towards zero.
     */
    static Value trunc(const std::vector<Value>& args) {
        if (args.empty()) return Value(static_cast<int64_t>(0));
        return Value(static_cast<int64_t>(std::trunc(args[0].toNumber())));
    }
    
    // ========================================================================
    // Other mathematical functions
    // ========================================================================
    
    /**
     * Sign of a number: -1, 0, or 1.
     */
    static Value sign(const std::vector<Value>& args) {
        if (args.empty()) return Value(static_cast<int64_t>(0));
        double val = args[0].toNumber();
        if (val > 0) return Value(static_cast<int64_t>(1));
        if (val < 0) return Value(static_cast<int64_t>(-1));
        return Value(static_cast<int64_t>(0));
    }
    
    /**
     * Floating-point remainder (like fmod).
     */
    static Value fmod(const std::vector<Value>& args) {
        if (args.size() < 2) return Value(0.0);
        double divisor = args[1].toNumber();
        if (divisor == 0.0) return Value(std::numeric_limits<double>::quiet_NaN());
        return Value(std::fmod(args[0].toNumber(), divisor));
    }
    
    /**
     * Check if a value is NaN.
     */
    static Value isnan(const std::vector<Value>& args) {
        if (args.empty()) return Value(false);
        return Value(std::isnan(args[0].toNumber()));
    }
    
    /**
     * Check if a value is infinite.
     */
    static Value isinf(const std::vector<Value>& args) {
        if (args.empty()) return Value(false);
        return Value(std::isinf(args[0].toNumber()));
    }
    
    /**
     * Check if a value is finite (not NaN or Inf).
     */
    static Value isfinite(const std::vector<Value>& args) {
        if (args.empty()) return Value(true);
        return Value(std::isfinite(args[0].toNumber()));
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_MATH_HPP
