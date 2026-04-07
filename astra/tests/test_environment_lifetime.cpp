/**
 * test_environment_lifetime.cpp - Regression tests for Environment parent lifetime.
 */

#include "interpreter/Interpreter.hpp"
#include "lexer/Lexer.hpp"
#include "parser/Parser.hpp"
#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>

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
#define ASSERT_EQ(a, b) do { if ((a) != (b)) throw std::runtime_error("Assertion failed: " #a " == " #b); } while(0)

static Program parseProgram(const std::string& source) {
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    Program program = parser.parse();
    if (parser.hasErrors()) {
        throw std::runtime_error("Parser failed while building regression program");
    }
    return program;
}

TEST(test_child_environment_keeps_parent_alive) {
    auto parent = std::make_shared<Environment>();
    parent->define("outer", Value(static_cast<int64_t>(42)), false);

    auto child = std::make_shared<Environment>(parent);
    parent.reset();

    ASSERT_TRUE(child->exists("outer"));
    ASSERT_EQ(child->get("outer").asInt(), 42);
}

TEST(test_grandchild_environment_keeps_full_chain_alive) {
    auto root = std::make_shared<Environment>();
    root->define("root", Value(static_cast<int64_t>(7)), false);

    auto parent = std::make_shared<Environment>(root);
    parent->define("mid", Value(static_cast<int64_t>(11)), false);

    auto child = std::make_shared<Environment>(parent);
    root.reset();
    parent.reset();

    ASSERT_TRUE(child->exists("root"));
    ASSERT_TRUE(child->exists("mid"));
    ASSERT_EQ(child->get("root").asInt(), 7);
    ASSERT_EQ(child->get("mid").asInt(), 11);
}

TEST(test_interpreter_recovers_after_nested_scope_exception) {
    Interpreter interpreter;

    Program failing = parseProgram(R"(
        let outer = 1
        if true {
            let inner = 2
            if true {
                let boom = missing_name
            }
        }
    )");

    bool threw = false;
    try {
        interpreter.execute(failing);
    } catch (const RuntimeError&) {
        threw = true;
    }

    ASSERT_TRUE(threw);
    ASSERT_TRUE(interpreter.isAtGlobalScope());

    Program recovery = parseProgram(R"(
        let recovered = 42
    )");

    interpreter.execute(recovery);
    ASSERT_TRUE(interpreter.isAtGlobalScope());
}

TEST(test_interpreter_recovers_after_exception_then_function_call) {
    Interpreter interpreter;

    Program failing = parseProgram(R"(
        fn fail() {
            let boom = missing_name
        }

        fail()
    )");

    bool threw = false;
    try {
        interpreter.execute(failing);
    } catch (const RuntimeError&) {
        threw = true;
    }

    ASSERT_TRUE(threw);
    ASSERT_TRUE(interpreter.isAtGlobalScope());

    Program recovery = parseProgram(R"(
        fn ok() {
            let value = 1
        }

        ok()
    )");

    interpreter.execute(recovery);
    ASSERT_TRUE(interpreter.isAtGlobalScope());
}

TEST(test_continue_skips_remaining_loop_body) {
    Interpreter interpreter;

    Program program = parseProgram(R"(
        var total = 0
        for i in 5 {
            if i == 2 {
                continue
            }

            if i == 2 {
                let unreachable = missing_name
            }

            total = total + 1
        }

        if total != 4 {
            let wrong_total = missing_name
        }
    )");

    interpreter.execute(program);
    ASSERT_TRUE(interpreter.isAtGlobalScope());
}

TEST(test_break_only_exits_nearest_loop) {
    Interpreter interpreter;

    Program program = parseProgram(R"(
        var hits = 0

        for outer in 3 {
            for inner in 5 {
                if inner == 1 {
                    break
                }

                hits = hits + 1
            }
        }

        if hits != 3 {
            let wrong_hits = missing_name
        }
    )");

    interpreter.execute(program);
    ASSERT_TRUE(interpreter.isAtGlobalScope());
}

int main() {
    std::cout << "=== Environment Lifetime Tests ===\n\n";

    RUN_TEST(test_child_environment_keeps_parent_alive);
    RUN_TEST(test_grandchild_environment_keeps_full_chain_alive);
    RUN_TEST(test_interpreter_recovers_after_nested_scope_exception);
    RUN_TEST(test_interpreter_recovers_after_exception_then_function_call);
    RUN_TEST(test_continue_skips_remaining_loop_body);
    RUN_TEST(test_break_only_exits_nearest_loop);

    std::cout << "\n=== Results ===\n";
    std::cout << "Passed: " << tests_passed << "/" << tests_run << "\n";

    return (tests_passed == tests_run) ? 0 : 1;
}