/**
 * test_stdlib.cpp - Unit tests for the Astra standard library
 * 
 * Tests Math, String, Array, and Channel standard library functions.
 */

#include <catch2/catch_test_macros.hpp>
#include "stdlib/Math.hpp"
#include "stdlib/String.hpp"
#include "stdlib/Array.hpp"
#include "stdlib/Channel.hpp"
#include <cmath>

using namespace astra;
using namespace astra::stdlib;

// Helper for floating point comparison
static bool approxEqual(double a, double b, double epsilon = 0.0001) {
    return std::abs(a - b) < epsilon;
}

// ============================================================================
// Math function tests
// ============================================================================

TEST_CASE("Math::abs returns absolute value", "[stdlib][math]") {
    CHECK(Math::abs({Value(static_cast<int64_t>(-5))}).asInt() == 5);
    CHECK(Math::abs({Value(static_cast<int64_t>(5))}).asInt() == 5);
    CHECK(approxEqual(Math::abs({Value(-3.14)}).asFloat(), 3.14));
    CHECK(Math::abs({Value(0.0)}).asFloat() == 0.0);
}

TEST_CASE("Math::min returns minimum value", "[stdlib][math]") {
    CHECK(Math::min({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), Value(static_cast<int64_t>(3))}).asInt() == 1);
    CHECK(Math::min({Value(3.0), Value(1.0), Value(2.0)}).asFloat() == 1.0);
    CHECK(Math::min({Value(static_cast<int64_t>(5))}).asInt() == 5);
}

TEST_CASE("Math::max returns maximum value", "[stdlib][math]") {
    CHECK(Math::max({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), Value(static_cast<int64_t>(3))}).asInt() == 3);
    CHECK(Math::max({Value(3.0), Value(1.0), Value(2.0)}).asFloat() == 3.0);
}

TEST_CASE("Math::clamp clamps values correctly", "[stdlib][math]") {
    CHECK(Math::clamp({Value(static_cast<int64_t>(15)), Value(static_cast<int64_t>(0)), Value(static_cast<int64_t>(10))}).asInt() == 10);
    CHECK(Math::clamp({Value(static_cast<int64_t>(-5)), Value(static_cast<int64_t>(0)), Value(static_cast<int64_t>(10))}).asInt() == 0);
    CHECK(Math::clamp({Value(static_cast<int64_t>(5)), Value(static_cast<int64_t>(0)), Value(static_cast<int64_t>(10))}).asInt() == 5);
}

TEST_CASE("Math trigonometric functions work correctly", "[stdlib][math]") {
    CHECK(approxEqual(Math::sin({Value(0.0)}).asFloat(), 0.0));
    CHECK(approxEqual(Math::cos({Value(0.0)}).asFloat(), 1.0));
    CHECK(approxEqual(Math::tan({Value(0.0)}).asFloat(), 0.0));
}

TEST_CASE("Math::sqrt returns square root", "[stdlib][math]") {
    CHECK(approxEqual(Math::sqrt({Value(16.0)}).asFloat(), 4.0));
    CHECK(approxEqual(Math::sqrt({Value(2.0)}).asFloat(), 1.41421, 0.001));
}

TEST_CASE("Math::pow computes power", "[stdlib][math]") {
    CHECK(approxEqual(Math::pow({Value(2.0), Value(10.0)}).asFloat(), 1024.0));
    CHECK(approxEqual(Math::pow({Value(3.0), Value(2.0)}).asFloat(), 9.0));
}

TEST_CASE("Math rounding functions work correctly", "[stdlib][math]") {
    CHECK(Math::floor({Value(3.7)}).asInt() == 3);
    CHECK(Math::floor({Value(-3.7)}).asInt() == -4);
    CHECK(Math::ceil({Value(3.2)}).asInt() == 4);
    CHECK(Math::ceil({Value(-3.2)}).asInt() == -3);
    CHECK(Math::round({Value(3.5)}).asInt() == 4);
    CHECK(Math::round({Value(3.4)}).asInt() == 3);
    CHECK(Math::trunc({Value(3.7)}).asInt() == 3);
    CHECK(Math::trunc({Value(-3.7)}).asInt() == -3);
}

TEST_CASE("Math::sign returns sign of number", "[stdlib][math]") {
    CHECK(Math::sign({Value(static_cast<int64_t>(10))}).asInt() == 1);
    CHECK(Math::sign({Value(static_cast<int64_t>(-10))}).asInt() == -1);
    CHECK(Math::sign({Value(static_cast<int64_t>(0))}).asInt() == 0);
}

// ============================================================================
// String function tests
// ============================================================================

TEST_CASE("String::len returns string length", "[stdlib][string]") {
    CHECK(String::len({Value("hello")}).asInt() == 5);
    CHECK(String::len({Value("")}).asInt() == 0);
    CHECK(String::len({Value("hello world")}).asInt() == 11);
}

TEST_CASE("String::upper converts to uppercase", "[stdlib][string]") {
    CHECK(String::upper({Value("hello")}).asString() == "HELLO");
    CHECK(String::upper({Value("Hello World")}).asString() == "HELLO WORLD");
    CHECK(String::upper({Value("")}).asString() == "");
}

TEST_CASE("String::lower converts to lowercase", "[stdlib][string]") {
    CHECK(String::lower({Value("HELLO")}).asString() == "hello");
    CHECK(String::lower({Value("Hello World")}).asString() == "hello world");
}

TEST_CASE("String::capitalize capitalizes first character", "[stdlib][string]") {
    CHECK(String::capitalize({Value("hello")}).asString() == "Hello");
    CHECK(String::capitalize({Value("HELLO")}).asString() == "Hello");
    CHECK(String::capitalize({Value("hello world")}).asString() == "Hello world");
}

TEST_CASE("String::title converts to title case", "[stdlib][string]") {
    CHECK(String::title({Value("hello world")}).asString() == "Hello World");
    CHECK(String::title({Value("HELLO WORLD")}).asString() == "Hello World");
}

TEST_CASE("String::trim removes whitespace from both ends", "[stdlib][string]") {
    CHECK(String::trim({Value("  hello  ")}).asString() == "hello");
    CHECK(String::trim({Value("hello")}).asString() == "hello");
    CHECK(String::trim({Value("   ")}).asString() == "");
}

TEST_CASE("String::ltrim removes whitespace from left", "[stdlib][string]") {
    CHECK(String::ltrim({Value("  hello  ")}).asString() == "hello  ");
    CHECK(String::ltrim({Value("hello")}).asString() == "hello");
}

TEST_CASE("String::rtrim removes whitespace from right", "[stdlib][string]") {
    CHECK(String::rtrim({Value("  hello  ")}).asString() == "  hello");
    CHECK(String::rtrim({Value("hello")}).asString() == "hello");
}

TEST_CASE("String::contains checks for substring", "[stdlib][string]") {
    CHECK(String::contains({Value("hello world"), Value("world")}).asBool() == true);
    CHECK(String::contains({Value("hello world"), Value("foo")}).asBool() == false);
    CHECK(String::contains({Value("hello"), Value("")}).asBool() == true);
}

TEST_CASE("String::startswith checks prefix", "[stdlib][string]") {
    CHECK(String::startswith({Value("hello world"), Value("hello")}).asBool() == true);
    CHECK(String::startswith({Value("hello world"), Value("world")}).asBool() == false);
    CHECK(String::startswith({Value("hello"), Value("")}).asBool() == true);
}

TEST_CASE("String::endswith checks suffix", "[stdlib][string]") {
    CHECK(String::endswith({Value("hello world"), Value("world")}).asBool() == true);
    CHECK(String::endswith({Value("hello world"), Value("hello")}).asBool() == false);
}

TEST_CASE("String::find returns index of substring", "[stdlib][string]") {
    CHECK(String::find({Value("hello world"), Value("world")}).asInt() == 6);
    CHECK(String::find({Value("hello world"), Value("foo")}).asInt() == -1);
    CHECK(String::find({Value("hello hello"), Value("hello")}).asInt() == 0);
}

TEST_CASE("String::replace replaces substrings", "[stdlib][string]") {
    CHECK(String::replace({Value("hello"), Value("l"), Value("L")}).asString() == "heLLo");
    CHECK(String::replace({Value("hello world"), Value("world"), Value("astra")}).asString() == "hello astra");
}

TEST_CASE("String::substr returns substring", "[stdlib][string]") {
    CHECK(String::substr({Value("hello world"), Value(static_cast<int64_t>(0)), Value(static_cast<int64_t>(5))}).asString() == "hello");
    CHECK(String::substr({Value("hello world"), Value(static_cast<int64_t>(6))}).asString() == "world");
    CHECK(String::substr({Value("hello"), Value(static_cast<int64_t>(-2))}).asString() == "lo");
}

TEST_CASE("String::reverse reverses string", "[stdlib][string]") {
    CHECK(String::reverse({Value("hello")}).asString() == "olleh");
    CHECK(String::reverse({Value("")}).asString() == "");
    CHECK(String::reverse({Value("a")}).asString() == "a");
}

TEST_CASE("String::repeat repeats string", "[stdlib][string]") {
    CHECK(String::repeat({Value("ab"), Value(static_cast<int64_t>(3))}).asString() == "ababab");
    CHECK(String::repeat({Value("x"), Value(static_cast<int64_t>(0))}).asString() == "");
    CHECK(String::repeat({Value("hi"), Value(static_cast<int64_t>(1))}).asString() == "hi");
}

TEST_CASE("String type checking functions work correctly", "[stdlib][string]") {
    CHECK(String::isdigit({Value("123")}).asBool() == true);
    CHECK(String::isdigit({Value("12a")}).asBool() == false);
    CHECK(String::isalpha({Value("abc")}).asBool() == true);
    CHECK(String::isalpha({Value("abc1")}).asBool() == false);
    CHECK(String::isalnum({Value("abc123")}).asBool() == true);
    CHECK(String::isspace({Value("   ")}).asBool() == true);
    CHECK(String::isspace({Value("  a  ")}).asBool() == false);
}

TEST_CASE("String::ord and String::chr convert between chars and codes", "[stdlib][string]") {
    CHECK(String::ord({Value("A")}).asInt() == 65);
    CHECK(String::ord({Value("a")}).asInt() == 97);
    CHECK(String::chr({Value(static_cast<int64_t>(65))}).asString() == "A");
    CHECK(String::chr({Value(static_cast<int64_t>(97))}).asString() == "a");
}

TEST_CASE("String conversion functions work correctly", "[stdlib][string]") {
    CHECK(String::to_int({Value("42")}).asInt() == 42);
    CHECK(String::to_int({Value("-10")}).asInt() == -10);
    CHECK(approxEqual(String::to_float({Value("3.14")}).asFloat(), 3.14));
}

// ============================================================================
// Array function tests (bounds-checked collections)
// ============================================================================

TEST_CASE("Array::array creates arrays", "[stdlib][array]") {
    // Empty array
    auto result = Array::array({});
    CHECK(result.isArray());
    CHECK(Array::array_len({result}).asInt() == 0);
    
    // Array with elements
    result = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), Value(static_cast<int64_t>(3))});
    CHECK(result.isArray());
    CHECK(Array::array_len({result}).asInt() == 3);
}

TEST_CASE("Array::array_of creates filled arrays", "[stdlib][array]") {
    auto result = Array::array_of({Value(static_cast<int64_t>(42)), Value(static_cast<int64_t>(5))});
    CHECK(result.isArray());
    CHECK(Array::array_len({result}).asInt() == 5);
    CHECK(Array::array_get({result, Value(static_cast<int64_t>(0))}).asInt() == 42);
    CHECK(Array::array_get({result, Value(static_cast<int64_t>(4))}).asInt() == 42);
}

TEST_CASE("Array::array_get performs bounds-checked access", "[stdlib][array]") {
    auto arr = Array::array({Value(static_cast<int64_t>(10)), Value(static_cast<int64_t>(20)), Value(static_cast<int64_t>(30))});
    
    // Valid access
    CHECK(Array::array_get({arr, Value(static_cast<int64_t>(0))}).asInt() == 10);
    CHECK(Array::array_get({arr, Value(static_cast<int64_t>(1))}).asInt() == 20);
    CHECK(Array::array_get({arr, Value(static_cast<int64_t>(2))}).asInt() == 30);
    
    // Negative indices (from end)
    CHECK(Array::array_get({arr, Value(static_cast<int64_t>(-1))}).asInt() == 30);
    CHECK(Array::array_get({arr, Value(static_cast<int64_t>(-2))}).asInt() == 20);
    
    // Out of bounds throws
    CHECK_THROWS_AS(Array::array_get({arr, Value(static_cast<int64_t>(3))}), IndexOutOfBoundsError);
    CHECK_THROWS_AS(Array::array_get({arr, Value(static_cast<int64_t>(-4))}), IndexOutOfBoundsError);
}

TEST_CASE("Array::array_get_or returns default for out of bounds", "[stdlib][array]") {
    auto arr = Array::array({Value(static_cast<int64_t>(10)), Value(static_cast<int64_t>(20))});
    
    // Valid access returns element
    CHECK(Array::array_get_or({arr, Value(static_cast<int64_t>(0)), Value(static_cast<int64_t>(-1))}).asInt() == 10);
    
    // Out of bounds returns default
    CHECK(Array::array_get_or({arr, Value(static_cast<int64_t>(5)), Value(static_cast<int64_t>(-1))}).asInt() == -1);
    CHECK(Array::array_get_or({arr, Value(static_cast<int64_t>(-10)), Value("default")}).asString() == "default");
}

TEST_CASE("Array::array_set returns new array with updated element", "[stdlib][array]") {
    auto arr = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), Value(static_cast<int64_t>(3))});
    
    // Set element
    auto newArr = Array::array_set({arr, Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(99))});
    CHECK(Array::array_get({newArr, Value(static_cast<int64_t>(1))}).asInt() == 99);
    
    // Original array unchanged (copy-on-write)
    CHECK(Array::array_get({arr, Value(static_cast<int64_t>(1))}).asInt() == 2);
    
    // Out of bounds throws
    CHECK_THROWS_AS(Array::array_set({arr, Value(static_cast<int64_t>(10)), Value(static_cast<int64_t>(0))}), IndexOutOfBoundsError);
}

TEST_CASE("Array::array_push and array_pop work correctly", "[stdlib][array]") {
    auto arr = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2))});
    
    // Push adds to end
    auto pushed = Array::array_push({arr, Value(static_cast<int64_t>(3))});
    CHECK(Array::array_len({pushed}).asInt() == 3);
    CHECK(Array::array_get({pushed, Value(static_cast<int64_t>(-1))}).asInt() == 3);
    
    // Pop removes from end
    auto popped = Array::array_pop({pushed});
    CHECK(Array::array_len({popped}).asInt() == 2);
}

TEST_CASE("Array::array_first and array_last work correctly", "[stdlib][array]") {
    auto arr = Array::array({Value(static_cast<int64_t>(10)), Value(static_cast<int64_t>(20)), Value(static_cast<int64_t>(30))});
    
    CHECK(Array::array_first({arr}).asInt() == 10);
    CHECK(Array::array_last({arr}).asInt() == 30);
    
    // Empty array throws
    auto empty = Array::array({});
    CHECK_THROWS_AS(Array::array_first({empty}), IndexOutOfBoundsError);
    CHECK_THROWS_AS(Array::array_last({empty}), IndexOutOfBoundsError);
}

TEST_CASE("Array::array_contains and array_find work correctly", "[stdlib][array]") {
    auto arr = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), Value(static_cast<int64_t>(3))});
    
    CHECK(Array::array_contains({arr, Value(static_cast<int64_t>(2))}).asBool() == true);
    CHECK(Array::array_contains({arr, Value(static_cast<int64_t>(99))}).asBool() == false);
    
    CHECK(Array::array_find({arr, Value(static_cast<int64_t>(2))}).asInt() == 1);
    CHECK(Array::array_find({arr, Value(static_cast<int64_t>(99))}).asInt() == -1);
}

TEST_CASE("Array::array_slice creates safe subarray", "[stdlib][array]") {
    auto arr = Array::array({Value(static_cast<int64_t>(0)), Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), 
                             Value(static_cast<int64_t>(3)), Value(static_cast<int64_t>(4))});
    
    // Normal slice
    auto slice = Array::array_slice({arr, Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(4))});
    CHECK(Array::array_len({slice}).asInt() == 3);
    CHECK(Array::array_get({slice, Value(static_cast<int64_t>(0))}).asInt() == 1);
    
    // Negative indices
    slice = Array::array_slice({arr, Value(static_cast<int64_t>(-3)), Value(static_cast<int64_t>(-1))});
    CHECK(Array::array_len({slice}).asInt() == 2);
    
    // Out of bounds clamped (safe)
    slice = Array::array_slice({arr, Value(static_cast<int64_t>(-100)), Value(static_cast<int64_t>(100))});
    CHECK(Array::array_len({slice}).asInt() == 5);
}

TEST_CASE("Array::array_concat joins arrays", "[stdlib][array]") {
    auto arr1 = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2))});
    auto arr2 = Array::array({Value(static_cast<int64_t>(3)), Value(static_cast<int64_t>(4))});
    
    auto result = Array::array_concat({arr1, arr2});
    CHECK(Array::array_len({result}).asInt() == 4);
    CHECK(Array::array_get({result, Value(static_cast<int64_t>(0))}).asInt() == 1);
    CHECK(Array::array_get({result, Value(static_cast<int64_t>(3))}).asInt() == 4);
}

TEST_CASE("Array::array_reverse reverses array", "[stdlib][array]") {
    auto arr = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), Value(static_cast<int64_t>(3))});
    
    auto reversed = Array::array_reverse({arr});
    CHECK(Array::array_get({reversed, Value(static_cast<int64_t>(0))}).asInt() == 3);
    CHECK(Array::array_get({reversed, Value(static_cast<int64_t>(2))}).asInt() == 1);
}

TEST_CASE("Array::array_join converts to string", "[stdlib][array]") {
    auto arr = Array::array({Value("a"), Value("b"), Value("c")});

    CHECK(Array::array_join({arr, Value(",")}).asString() == "a,b,c");
    CHECK(Array::array_join({arr, Value("")}).asString() == "abc");
}

// ============================================================================
// Array bounds checking tests (memory safety)
// ============================================================================

TEST_CASE("Array bounds checking throws for negative index", "[stdlib][array][bounds]") {
    auto arr = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), Value(static_cast<int64_t>(3))});

    // Negative index that resolves to out of bounds
    // -4 with size 3 -> 3 + (-4) = -1 (invalid)
    CHECK_THROWS_AS(Array::array_get({arr, Value(static_cast<int64_t>(-4))}), IndexOutOfBoundsError);
}

TEST_CASE("Array bounds checking throws for index == length", "[stdlib][array][bounds]") {
    auto arr = Array::array({Value(static_cast<int64_t>(10)), Value(static_cast<int64_t>(20)), Value(static_cast<int64_t>(30))});

    // Index equal to length (3 for array of size 3)
    CHECK_THROWS_AS(Array::array_get({arr, Value(static_cast<int64_t>(3))}), IndexOutOfBoundsError);

    // Verify error message contains index and length info
    try {
        Array::array_get({arr, Value(static_cast<int64_t>(3))});
        FAIL("Expected IndexOutOfBoundsError");
    } catch (const IndexOutOfBoundsError& e) {
        CHECK(e.index() == 3);
        CHECK(e.size() == 3);
    }
}

TEST_CASE("Array bounds checking throws for index > length", "[stdlib][array][bounds]") {
    auto arr = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2))});

    // Index greater than length (5 for array of size 2)
    CHECK_THROWS_AS(Array::array_get({arr, Value(static_cast<int64_t>(5))}), IndexOutOfBoundsError);

    // Verify error message contains index and length info
    try {
        Array::array_get({arr, Value(static_cast<int64_t>(5))});
        FAIL("Expected IndexOutOfBoundsError");
    } catch (const IndexOutOfBoundsError& e) {
        CHECK(e.index() == 5);
        CHECK(e.size() == 2);
    }
}

TEST_CASE("Array bounds checking works for array_set", "[stdlib][array][bounds]") {
    auto arr = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), Value(static_cast<int64_t>(3))});

    // Negative index out of bounds
    CHECK_THROWS_AS(Array::array_set({arr, Value(static_cast<int64_t>(-10)), Value(static_cast<int64_t>(0))}), IndexOutOfBoundsError);

    // Index == length
    CHECK_THROWS_AS(Array::array_set({arr, Value(static_cast<int64_t>(3)), Value(static_cast<int64_t>(0))}), IndexOutOfBoundsError);

    // Index > length
    CHECK_THROWS_AS(Array::array_set({arr, Value(static_cast<int64_t>(100)), Value(static_cast<int64_t>(0))}), IndexOutOfBoundsError);
}

TEST_CASE("Array bounds checking works for array_remove", "[stdlib][array][bounds]") {
    auto arr = Array::array({Value(static_cast<int64_t>(1)), Value(static_cast<int64_t>(2)), Value(static_cast<int64_t>(3))});

    // Negative index out of bounds
    CHECK_THROWS_AS(Array::array_remove({arr, Value(static_cast<int64_t>(-5))}), IndexOutOfBoundsError);

    // Index == length
    CHECK_THROWS_AS(Array::array_remove({arr, Value(static_cast<int64_t>(3))}), IndexOutOfBoundsError);

    // Index > length
    CHECK_THROWS_AS(Array::array_remove({arr, Value(static_cast<int64_t>(10))}), IndexOutOfBoundsError);
}

TEST_CASE("Array bounds checking validates negative indices correctly", "[stdlib][array][bounds]") {
    auto arr = Array::array({Value(static_cast<int64_t>(10)), Value(static_cast<int64_t>(20)), Value(static_cast<int64_t>(30))});

    // Valid negative indices should work
    CHECK(Array::array_get({arr, Value(static_cast<int64_t>(-1))}).asInt() == 30);  // last
    CHECK(Array::array_get({arr, Value(static_cast<int64_t>(-2))}).asInt() == 20);  // second to last
    CHECK(Array::array_get({arr, Value(static_cast<int64_t>(-3))}).asInt() == 10);  // first

    // -4 is out of bounds for size 3
    CHECK_THROWS_AS(Array::array_get({arr, Value(static_cast<int64_t>(-4))}), IndexOutOfBoundsError);
}

// ============================================================================
// Channel function tests (concurrency primitives)
// ============================================================================

TEST_CASE("Channel::message wraps and unwraps values", "[stdlib][channel]") {
    auto msg = Channel::message({Value(static_cast<int64_t>(42))});
    CHECK(msg.isArray());
    
    auto unwrapped = Channel::unwrap({msg});
    CHECK(unwrapped.asInt() == 42);
}

TEST_CASE("Channel::atomic_inc and atomic_dec work correctly", "[stdlib][channel]") {
    CHECK(Channel::atomic_inc({Value(static_cast<int64_t>(5))}).asInt() == 6);
    CHECK(Channel::atomic_dec({Value(static_cast<int64_t>(5))}).asInt() == 4);
}

TEST_CASE("Channel::cas compares values correctly", "[stdlib][channel]") {
    // Equal values
    CHECK(Channel::cas({Value(static_cast<int64_t>(5)), Value(static_cast<int64_t>(5)), Value(static_cast<int64_t>(10))}).asBool() == true);
    
    // Unequal values
    CHECK(Channel::cas({Value(static_cast<int64_t>(5)), Value(static_cast<int64_t>(6)), Value(static_cast<int64_t>(10))}).asBool() == false);
    
    // Different types
    CHECK(Channel::cas({Value(static_cast<int64_t>(5)), Value("5"), Value(static_cast<int64_t>(10))}).asBool() == false);
}

// ============================================================================
// I/O function tests
// ============================================================================

#include "stdlib/IO.hpp"
#include <fstream>
#include <filesystem>

TEST_CASE("IO::write_file and IO::read_file work correctly", "[stdlib][io]") {
    std::string testPath = "/tmp/astra_io_test.txt";
    std::string content = "Hello, Astra!";
    
    // Write file
    auto writeResult = IO::write_file({Value(testPath), Value(content)});
    CHECK(writeResult.asBool() == true);
    
    // Read file back
    auto readResult = IO::read_file({Value(testPath)});
    CHECK(readResult.asString() == content);
    
    // Cleanup
    std::filesystem::remove(testPath);
}

TEST_CASE("IO::append_file appends content", "[stdlib][io]") {
    std::string testPath = "/tmp/astra_append_test.txt";
    
    // Write initial content
    IO::write_file({Value(testPath), Value("Line 1\n")});
    
    // Append
    IO::append_file({Value(testPath), Value("Line 2\n")});
    
    // Read back
    auto content = IO::read_file({Value(testPath)});
    CHECK(content.asString() == "Line 1\nLine 2\n");
    
    // Cleanup
    std::filesystem::remove(testPath);
}

TEST_CASE("IO::read_lines returns array of lines", "[stdlib][io]") {
    std::string testPath = "/tmp/astra_lines_test.txt";
    
    // Write lines
    IO::write_file({Value(testPath), Value("Line1\nLine2\nLine3")});
    
    // Read as lines
    auto result = IO::read_lines({Value(testPath)});
    CHECK(result.isArray());
    CHECK(result.asArray().size() == 3);
    CHECK(result.asArray()[0].asString() == "Line1");
    CHECK(result.asArray()[1].asString() == "Line2");
    CHECK(result.asArray()[2].asString() == "Line3");
    
    // Cleanup
    std::filesystem::remove(testPath);
}

TEST_CASE("IO::read_file returns empty string for non-existent file", "[stdlib][io]") {
    auto result = IO::read_file({Value("/tmp/non_existent_file_12345.txt")});
    CHECK(result.asString() == "");
}

// ============================================================================
// Filesystem function tests
// ============================================================================

#include "stdlib/FS.hpp"

TEST_CASE("FS::file_exists checks file existence", "[stdlib][fs]") {
    std::string testPath = "/tmp/astra_fs_test.txt";
    
    // File doesn't exist yet
    CHECK(FS::file_exists({Value(testPath)}).asBool() == false);
    
    // Create file
    std::ofstream(testPath) << "test";
    
    // Now it exists
    CHECK(FS::file_exists({Value(testPath)}).asBool() == true);
    
    // Cleanup
    std::filesystem::remove(testPath);
}

TEST_CASE("FS::is_file and FS::is_dir work correctly", "[stdlib][fs]") {
    std::string filePath = "/tmp/astra_isfile_test.txt";
    std::string dirPath = "/tmp/astra_isdir_test";
    
    // Create file
    std::ofstream(filePath) << "test";
    
    // Create directory
    std::filesystem::create_directory(dirPath);
    
    // Check types
    CHECK(FS::is_file({Value(filePath)}).asBool() == true);
    CHECK(FS::is_dir({Value(filePath)}).asBool() == false);
    CHECK(FS::is_file({Value(dirPath)}).asBool() == false);
    CHECK(FS::is_dir({Value(dirPath)}).asBool() == true);
    
    // Cleanup
    std::filesystem::remove(filePath);
    std::filesystem::remove(dirPath);
}

TEST_CASE("FS::file_size returns correct size", "[stdlib][fs]") {
    std::string testPath = "/tmp/astra_size_test.txt";
    
    // Write known content
    std::string content = "Hello!";
    std::ofstream(testPath) << content;
    
    // Check size
    auto size = FS::file_size({Value(testPath)});
    CHECK(size.asInt() == static_cast<int64_t>(content.size()));
    
    // Non-existent file returns -1
    CHECK(FS::file_size({Value("/tmp/nonexistent_12345.txt")}).asInt() == -1);
    
    // Cleanup
    std::filesystem::remove(testPath);
}

TEST_CASE("FS::create_dir and FS::delete_dir work correctly", "[stdlib][fs]") {
    std::string dirPath = "/tmp/astra_mkdir_test";
    
    // Create
    CHECK(FS::create_dir({Value(dirPath)}).asBool() == true);
    CHECK(FS::is_dir({Value(dirPath)}).asBool() == true);
    
    // Delete
    CHECK(FS::delete_dir({Value(dirPath)}).asBool() == true);
    CHECK(FS::file_exists({Value(dirPath)}).asBool() == false);
}

TEST_CASE("FS::list_dir returns directory contents", "[stdlib][fs]") {
    std::string dirPath = "/tmp/astra_listdir_test";
    std::filesystem::create_directory(dirPath);
    
    // Create some files
    std::ofstream(dirPath + "/file1.txt") << "1";
    std::ofstream(dirPath + "/file2.txt") << "2";
    
    // List directory
    auto result = FS::list_dir({Value(dirPath)});
    CHECK(result.isArray());
    CHECK(result.asArray().size() == 2);
    
    // Cleanup
    std::filesystem::remove_all(dirPath);
}

TEST_CASE("FS path manipulation functions work correctly", "[stdlib][fs]") {
    // get_filename
    CHECK(FS::get_filename({Value("/path/to/file.txt")}).asString() == "file.txt");
    
    // get_extension
    CHECK(FS::get_extension({Value("/path/to/file.txt")}).asString() == ".txt");
    
    // get_stem
    CHECK(FS::get_stem({Value("/path/to/file.txt")}).asString() == "file");
    
    // get_parent
    CHECK(FS::get_parent({Value("/path/to/file.txt")}).asString() == "/path/to");
    
    // join_path
    CHECK(FS::join_path({Value("/home"), Value("user"), Value("file.txt")}).asString() == "/home/user/file.txt");
}

TEST_CASE("FS::copy_file and FS::rename_path work correctly", "[stdlib][fs]") {
    std::string srcPath = "/tmp/astra_copy_src.txt";
    std::string dstPath = "/tmp/astra_copy_dst.txt";
    std::string renamePath = "/tmp/astra_renamed.txt";
    
    // Create source
    std::ofstream(srcPath) << "copy test";
    
    // Copy
    CHECK(FS::copy_file({Value(srcPath), Value(dstPath)}).asBool() == true);
    CHECK(FS::file_exists({Value(dstPath)}).asBool() == true);
    
    // Rename
    CHECK(FS::rename_path({Value(dstPath), Value(renamePath)}).asBool() == true);
    CHECK(FS::file_exists({Value(renamePath)}).asBool() == true);
    CHECK(FS::file_exists({Value(dstPath)}).asBool() == false);
    
    // Cleanup
    std::filesystem::remove(srcPath);
    std::filesystem::remove(renamePath);
}

// ============================================================================
// Map/Dictionary function tests
// ============================================================================

#include "stdlib/Map.hpp"

TEST_CASE("Map::map creates empty map", "[stdlib][map]") {
    auto result = Map::map({});
    CHECK(result.isMap());
    CHECK(Map::map_len({result}).asInt() == 0);
    CHECK(Map::map_empty({result}).asBool() == true);
}

TEST_CASE("Map::map_from creates map with key-value pairs", "[stdlib][map]") {
    auto result = Map::map_from({
        Value("name"), Value("Alice"),
        Value("age"), Value(static_cast<int64_t>(30)),
        Value("city"), Value("NYC")
    });
    
    CHECK(result.isMap());
    CHECK(Map::map_len({result}).asInt() == 3);
    CHECK(Map::map_get({result, Value("name")}).asString() == "Alice");
    CHECK(Map::map_get({result, Value("age")}).asInt() == 30);
    CHECK(Map::map_get({result, Value("city")}).asString() == "NYC");
}

TEST_CASE("Map::map_get throws KeyError for missing key", "[stdlib][map]") {
    auto m = Map::map({});
    CHECK_THROWS_AS(Map::map_get({m, Value("nonexistent")}), KeyError);
}

TEST_CASE("Map::map_get_or returns default for missing key", "[stdlib][map]") {
    auto m = Map::map_from({Value("key"), Value("value")});
    
    // Existing key returns value
    CHECK(Map::map_get_or({m, Value("key"), Value("default")}).asString() == "value");
    
    // Missing key returns default
    CHECK(Map::map_get_or({m, Value("missing"), Value("default")}).asString() == "default");
}

TEST_CASE("Map::map_set creates new map with updated value", "[stdlib][map]") {
    auto m = Map::map_from({Value("a"), Value(static_cast<int64_t>(1))});
    
    // Set new key
    auto m2 = Map::map_set({m, Value("b"), Value(static_cast<int64_t>(2))});
    CHECK(Map::map_len({m2}).asInt() == 2);
    CHECK(Map::map_get({m2, Value("b")}).asInt() == 2);
    
    // Original unchanged (immutable)
    CHECK(Map::map_len({m}).asInt() == 1);
    CHECK(Map::map_has({m, Value("b")}).asBool() == false);
    
    // Update existing key
    auto m3 = Map::map_set({m2, Value("a"), Value(static_cast<int64_t>(10))});
    CHECK(Map::map_get({m3, Value("a")}).asInt() == 10);
    CHECK(Map::map_get({m2, Value("a")}).asInt() == 1);  // Original unchanged
}

TEST_CASE("Map::map_has checks key existence", "[stdlib][map]") {
    auto m = Map::map_from({Value("exists"), Value("value")});
    
    CHECK(Map::map_has({m, Value("exists")}).asBool() == true);
    CHECK(Map::map_has({m, Value("missing")}).asBool() == false);
}

TEST_CASE("Map::map_keys returns all keys as array", "[stdlib][map]") {
    auto m = Map::map_from({
        Value("a"), Value(static_cast<int64_t>(1)),
        Value("b"), Value(static_cast<int64_t>(2))
    });
    
    auto keys = Map::map_keys({m});
    CHECK(keys.isArray());
    CHECK(keys.asArray().size() == 2);
}

TEST_CASE("Map::map_values returns all values as array", "[stdlib][map]") {
    auto m = Map::map_from({
        Value("a"), Value(static_cast<int64_t>(1)),
        Value("b"), Value(static_cast<int64_t>(2))
    });
    
    auto values = Map::map_values({m});
    CHECK(values.isArray());
    CHECK(values.asArray().size() == 2);
}

TEST_CASE("Map::map_entries returns key-value pairs", "[stdlib][map]") {
    auto m = Map::map_from({
        Value("x"), Value(static_cast<int64_t>(10))
    });
    
    auto entries = Map::map_entries({m});
    CHECK(entries.isArray());
    CHECK(entries.asArray().size() == 1);
    CHECK(entries.asArray()[0].isArray());
    CHECK(entries.asArray()[0].asArray().size() == 2);
}

TEST_CASE("Map::map_remove creates map without key", "[stdlib][map]") {
    auto m = Map::map_from({
        Value("a"), Value(static_cast<int64_t>(1)),
        Value("b"), Value(static_cast<int64_t>(2)),
        Value("c"), Value(static_cast<int64_t>(3))
    });
    
    auto m2 = Map::map_remove({m, Value("b")});
    CHECK(Map::map_len({m2}).asInt() == 2);
    CHECK(Map::map_has({m2, Value("b")}).asBool() == false);
    CHECK(Map::map_has({m2, Value("a")}).asBool() == true);
    CHECK(Map::map_has({m2, Value("c")}).asBool() == true);
    
    // Original unchanged
    CHECK(Map::map_len({m}).asInt() == 3);
}

TEST_CASE("Map::map_clear returns empty map", "[stdlib][map]") {
    auto m = Map::map_from({Value("key"), Value("value")});
    auto cleared = Map::map_clear({m});
    
    CHECK(Map::map_len({cleared}).asInt() == 0);
    CHECK(Map::map_empty({cleared}).asBool() == true);
}

TEST_CASE("Map::map_merge combines two maps", "[stdlib][map]") {
    auto m1 = Map::map_from({
        Value("a"), Value(static_cast<int64_t>(1)),
        Value("b"), Value(static_cast<int64_t>(2))
    });
    auto m2 = Map::map_from({
        Value("b"), Value(static_cast<int64_t>(20)),  // Override
        Value("c"), Value(static_cast<int64_t>(3))
    });
    
    auto merged = Map::map_merge({m1, m2});
    CHECK(Map::map_len({merged}).asInt() == 3);
    CHECK(Map::map_get({merged, Value("a")}).asInt() == 1);
    CHECK(Map::map_get({merged, Value("b")}).asInt() == 20);  // From m2
    CHECK(Map::map_get({merged, Value("c")}).asInt() == 3);
}
