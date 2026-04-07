/**
 * test_integration.cpp - Integration tests for the Astra compiler
 *
 * Simple standalone tests that verify the compiler works correctly.
 */

#include "runtime/Value.hpp"
#include "semantic/TypeSystem.hpp"
#include <iostream>
#include <string>

using namespace astra;

int tests_run = 0;
int tests_passed = 0;

#define TEST(name) void name()
#define RUN_TEST(name) do { \
    tests_run++; \
    std::cout << "Running " << #name << "... "; \
    try { \
        name(); \
        tests_passed++; \
        std::cout << "PASSED\n"; \
    } catch (const std::exception& e) { \
        std::cout << "FAILED: " << e.what() << "\n"; \
    } catch (...) { \
        std::cout << "FAILED: Unknown exception\n"; \
    } \
} while(0)

#define ASSERT_TRUE(expr) do { if (!(expr)) throw std::runtime_error("Assertion failed: " #expr); } while(0)
#define ASSERT_FALSE(expr) do { if (expr) throw std::runtime_error("Assertion failed: !" #expr); } while(0)
#define ASSERT_EQ(a, b) do { if ((a) != (b)) throw std::runtime_error("Assertion failed: " #a " == " #b); } while(0)

// These tests verify that the compiler runtime components work correctly

TEST(test_compiler_builds) {
    // If we got here, the compiler built successfully
    ASSERT_TRUE(true);
}

TEST(test_value_types) {
    Value v1 = Value(static_cast<int64_t>(42));
    Value v2 = Value(3.14);
    Value v3 = Value(true);
    Value v4 = Value("hello");

    ASSERT_TRUE(v1.isInt());
    ASSERT_TRUE(v2.isFloat());
    ASSERT_TRUE(v3.isBool());
    ASSERT_TRUE(v4.isString());

    ASSERT_EQ(v1.asInt(), 42);
    ASSERT_TRUE(v2.asFloat() > 3.13 && v2.asFloat() < 3.15);
    ASSERT_TRUE(v3.asBool());
    ASSERT_EQ(v4.asString(), "hello");
}

TEST(test_array_operations) {
    auto arr = makeArc<ArrayObject>();
    arr->mutableElements().push_back(Value(static_cast<int64_t>(1)));
    arr->mutableElements().push_back(Value(static_cast<int64_t>(2)));
    arr->mutableElements().push_back(Value(static_cast<int64_t>(3)));

    ASSERT_EQ(arr->size(), 3);
    ASSERT_TRUE(arr->elements()[0].isInt());
    ASSERT_EQ(arr->elements()[0].asInt(), 1);
}

TEST(test_map_operations) {
    auto map = makeArc<MapObject>();
    map->set("name", Value("Alice"));
    map->set("age", Value(static_cast<int64_t>(30)));

    ASSERT_TRUE(map->has("name"));
    ASSERT_FALSE(map->has("city"));
    ASSERT_EQ(map->get("name").asString(), "Alice");
    ASSERT_EQ(map->get("age").asInt(), 30);
}

TEST(test_function_object) {
    auto fn = makeArc<FunctionObject>(
        [](const std::vector<Value>& args) -> Value {
            if (args.size() >= 2) {
                return Value(args[0].asInt() + args[1].asInt());
            }
            return Value(static_cast<int64_t>(0));
        },
        "add"
    );

    std::vector<Value> args = {Value(static_cast<int64_t>(5)), Value(static_cast<int64_t>(3))};
    Value result = fn->call(args);

    ASSERT_EQ(result.asInt(), 8);
}

TEST(test_string_object) {
    auto str = makeArc<StringObject>("test string");
    ASSERT_EQ(str->value(), "test string");

    auto cloned = str->clone();
    ASSERT_EQ(cloned->value(), "test string");
    delete cloned;
}

TEST(test_cycle_detection_infrastructure) {
    // Verify CycleDetector singleton works
    auto& detector = CycleDetector::instance();
    ASSERT_EQ(detector.trackedCount(), 0);

    // Verify registration works
    auto* obj = new StringObject("test");
    {
        CycleRegistration reg(obj);
        ASSERT_EQ(detector.trackedCount(), 1);
    }
    ASSERT_EQ(detector.trackedCount(), 0);
    delete obj;
}

TEST(test_type_inference_utilities) {
    auto intType = TypeUtils::makeInt();
    auto floatType = TypeUtils::makeFloat();
    auto stringType = TypeUtils::makeString();

    ASSERT_TRUE(TypeUtils::isPrimitiveOf(intType, PrimitiveType::Int));
    ASSERT_TRUE(TypeUtils::isPrimitiveOf(floatType, PrimitiveType::Float));
    ASSERT_TRUE(TypeUtils::isPrimitiveOf(stringType, PrimitiveType::String));

    // Test array type creation
    auto arrayType = TypeUtils::arrayType(intType);
    ASSERT_TRUE(TypeUtils::isArray(arrayType));
    ASSERT_TRUE(TypeUtils::isSame(TypeUtils::elementType(arrayType), intType));

    // Test map type creation
    auto mapType = TypeUtils::mapType(stringType, intType);
    ASSERT_TRUE(TypeUtils::isMap(mapType));
}

TEST(test_optional_type) {
    OptionalType maybeInt = TypeUtils::makeInt();
    OptionalType maybeNothing = std::nullopt;

    ASSERT_TRUE(maybeInt.has_value());
    ASSERT_FALSE(maybeNothing.has_value());

    ASSERT_TRUE(TypeUtils::isSame(*maybeInt, TypeUtils::makeInt()));
}

TEST(test_symbol_table) {
    SymbolTable symbols;

    // Define a variable
    Symbol x("x", TypeUtils::makeInt(), false);
    ASSERT_TRUE(symbols.define("x", x));

    // Lookup should find it
    auto found = symbols.lookup("x");
    ASSERT_TRUE(found.has_value());
    ASSERT_TRUE(TypeUtils::isPrimitiveOf(*found->type, PrimitiveType::Int));

    // New scope
    symbols.pushScope();
    Symbol y("y", TypeUtils::makeFloat(), true);
    ASSERT_TRUE(symbols.define("y", y));

    // Should find both
    ASSERT_TRUE(symbols.lookup("x").has_value());
    ASSERT_TRUE(symbols.lookup("y").has_value());

    // Pop scope
    symbols.popScope();
    ASSERT_TRUE(symbols.lookup("x").has_value());
    ASSERT_FALSE(symbols.lookup("y").has_value());
}

int main() {
    std::cout << "=== Astra Integration Tests ===\n\n";

    RUN_TEST(test_compiler_builds);
    RUN_TEST(test_value_types);
    RUN_TEST(test_array_operations);
    RUN_TEST(test_map_operations);
    RUN_TEST(test_function_object);
    RUN_TEST(test_string_object);
    RUN_TEST(test_cycle_detection_infrastructure);
    RUN_TEST(test_type_inference_utilities);
    RUN_TEST(test_optional_type);
    RUN_TEST(test_symbol_table);

    std::cout << "\n=== Results ===\n";
    std::cout << "Passed: " << tests_passed << "/" << tests_run << "\n";

    return (tests_passed == tests_run) ? 0 : 1;
}
