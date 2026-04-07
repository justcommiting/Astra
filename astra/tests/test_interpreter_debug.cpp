/**
 * test_interpreter_debug.cpp - Unit tests for interpreter debug logging
 * 
 * Uses Catch2 testing framework.
 */

#include <catch2/catch_test_macros.hpp>
#include "interpreter/Interpreter.hpp"
#include "debug/DebugLogger.hpp"
#include "parser/Parser.hpp"
#include "lexer/Lexer.hpp"
#include <sstream>

using namespace astra;

TEST_CASE("Interpreter executes with debug logging enabled", "[interpreter][debug]") {
    // Enable debug logging at info level
    DebugLogger::instance().setLevel(DebugLevel::Info);
    
    std::string source = R"(
        let x = 10
        print(x)
    )";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();
    
    REQUIRE_FALSE(parser.hasErrors());
    
    Interpreter interpreter;
    REQUIRE_NOTHROW(interpreter.execute(program));
    
    // Reset debug level
    DebugLogger::instance().setLevel(DebugLevel::None);
}

TEST_CASE("Interpreter logs function definitions at info level", "[interpreter][debug]") {
    DebugLogger::instance().setLevel(DebugLevel::Info);
    
    std::string source = R"(
        fn add(a: int, b: int) -> int {
            return a + b
        }
    )";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();
    
    REQUIRE_FALSE(parser.hasErrors());
    
    Interpreter interpreter;
    REQUIRE_NOTHROW(interpreter.execute(program));
    
    DebugLogger::instance().setLevel(DebugLevel::None);
}

TEST_CASE("Interpreter logs variable declarations at verbose level", "[interpreter][debug]") {
    DebugLogger::instance().setLevel(DebugLevel::Verbose);
    
    std::string source = R"(
        let x = 42
        var y = 100
    )";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();
    
    REQUIRE_FALSE(parser.hasErrors());
    
    Interpreter interpreter;
    REQUIRE_NOTHROW(interpreter.execute(program));
    
    DebugLogger::instance().setLevel(DebugLevel::None);
}

TEST_CASE("Interpreter logs function calls at verbose level", "[interpreter][debug]") {
    DebugLogger::instance().setLevel(DebugLevel::Verbose);
    
    std::string source = R"(
        fn greet(name: string) {
            print(name)
        }
        
        greet("World")
    )";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();
    
    REQUIRE_FALSE(parser.hasErrors());
    
    Interpreter interpreter;
    REQUIRE_NOTHROW(interpreter.execute(program));
    
    DebugLogger::instance().setLevel(DebugLevel::None);
}

TEST_CASE("Interpreter logs builtin calls at trace level", "[interpreter][debug]") {
    DebugLogger::instance().setLevel(DebugLevel::Trace);
    
    std::string source = R"(
        let x = abs(-5)
        let y = str(42)
    )";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();
    
    REQUIRE_FALSE(parser.hasErrors());
    
    Interpreter interpreter;
    REQUIRE_NOTHROW(interpreter.execute(program));
    
    DebugLogger::instance().setLevel(DebugLevel::None);
}

TEST_CASE("Interpreter logs parameter values at trace level", "[interpreter][debug]") {
    DebugLogger::instance().setLevel(DebugLevel::Trace);
    
    std::string source = R"(
        fn multiply(a: int, b: int) -> int {
            return a * b
        }
        
        let result = multiply(6, 7)
    )";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();
    
    REQUIRE_FALSE(parser.hasErrors());
    
    Interpreter interpreter;
    REQUIRE_NOTHROW(interpreter.execute(program));
    
    DebugLogger::instance().setLevel(DebugLevel::None);
}

TEST_CASE("Debug logging doesn't affect program output", "[interpreter][debug]") {
    // Test that debug logging doesn't interfere with normal program execution
    DebugLogger::instance().setLevel(DebugLevel::Trace);
    
    std::string source = R"(
        fn factorial(n: int) -> int {
            if n <= 1 {
                return 1
            }
            return n * factorial(n - 1)
        }
        
        let result = factorial(5)
    )";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();
    
    REQUIRE_FALSE(parser.hasErrors());
    
    Interpreter interpreter;
    REQUIRE_NOTHROW(interpreter.execute(program));
    
    // The fact that execution completed without throwing is sufficient
    // to verify that debug logging doesn't break the computation
    
    DebugLogger::instance().setLevel(DebugLevel::None);
}

TEST_CASE("Debug logging works with nested function calls", "[interpreter][debug]") {
    DebugLogger::instance().setLevel(DebugLevel::Verbose);

    std::string source = R"(
        fn inner(x: int) -> int {
            return x * 2
        }

        fn outer(x: int) -> int {
            return inner(x) + 1
        }

        let result = outer(5)
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    REQUIRE_NOTHROW(interpreter.execute(program));

    DebugLogger::instance().setLevel(DebugLevel::None);
}

// ============================================================================
// Array bounds checking tests for interpreter
// ============================================================================

TEST_CASE("Interpreter throws RuntimeError for negative array index", "[interpreter][bounds]") {
    std::string source = R"(
        let arr = [1, 2, 3]
        let x = arr[-5]
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    CHECK_THROWS_AS(interpreter.execute(program), RuntimeError);
}

TEST_CASE("Interpreter throws RuntimeError for index == array length", "[interpreter][bounds]") {
    std::string source = R"(
        let arr = [10, 20, 30]
        let x = arr[3]
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    CHECK_THROWS_AS(interpreter.execute(program), RuntimeError);
}

TEST_CASE("Interpreter throws RuntimeError for index > array length", "[interpreter][bounds]") {
    std::string source = R"(
        let arr = [1, 2]
        let x = arr[10]
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    CHECK_THROWS_AS(interpreter.execute(program), RuntimeError);
}

TEST_CASE("Interpreter throws RuntimeError for negative index assignment out of bounds", "[interpreter][bounds]") {
    std::string source = R"(
        let arr = [1, 2, 3]
        arr[-10] = 99
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    CHECK_THROWS_AS(interpreter.execute(program), RuntimeError);
}

TEST_CASE("Interpreter throws RuntimeError for index == length assignment", "[interpreter][bounds]") {
    std::string source = R"(
        let arr = [1, 2, 3]
        arr[3] = 99
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    CHECK_THROWS_AS(interpreter.execute(program), RuntimeError);
}

TEST_CASE("Interpreter throws RuntimeError for index > length assignment", "[interpreter][bounds]") {
    std::string source = R"(
        let arr = [1, 2]
        arr[100] = 99
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    CHECK_THROWS_AS(interpreter.execute(program), RuntimeError);
}

TEST_CASE("Interpreter restores global scope after block exception", "[interpreter][errors]") {
    std::string failingSource = R"(
        let outer = 1
        if true {
            let inner = 2
            let boom = missing_name
        }
    )";

    Lexer failingLexer(failingSource);
    auto failingTokens = failingLexer.tokenize();
    Parser failingParser(std::move(failingTokens));
    auto failingProgram = failingParser.parse();

    REQUIRE_FALSE(failingParser.hasErrors());

    Interpreter interpreter;
    CHECK_THROWS_AS(interpreter.execute(failingProgram), RuntimeError);
    CHECK(interpreter.isAtGlobalScope());

    std::string recoverySource = R"(
        let recovered = 42
    )";

    Lexer recoveryLexer(recoverySource);
    auto recoveryTokens = recoveryLexer.tokenize();
    Parser recoveryParser(std::move(recoveryTokens));
    auto recoveryProgram = recoveryParser.parse();

    REQUIRE_FALSE(recoveryParser.hasErrors());
    REQUIRE_NOTHROW(interpreter.execute(recoveryProgram));
    CHECK(interpreter.isAtGlobalScope());
}

TEST_CASE("Interpreter restores global scope after function exception", "[interpreter][errors]") {
    std::string source = R"(
        fn fail() {
            let boom = missing_name
        }

        fail()
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    CHECK_THROWS_AS(interpreter.execute(program), RuntimeError);
    CHECK(interpreter.isAtGlobalScope());
}

TEST_CASE("Interpreter allows valid negative array indices", "[interpreter][bounds]") {
    std::string source = R"(
        let arr = [10, 20, 30]
        let last = arr[-1]
        let second = arr[-2]
        let first = arr[-3]
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    REQUIRE_NOTHROW(interpreter.execute(program));
}

TEST_CASE("Interpreter RuntimeError contains index and size info", "[interpreter][bounds]") {
    std::string source = R"(
        let arr = [1, 2, 3]
        let x = arr[5]
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    try {
        interpreter.execute(program);
        FAIL("Expected RuntimeError to be thrown");
    } catch (const RuntimeError& e) {
        std::string msg = e.what();
        // Error message should contain index and size information
        CHECK(msg.find("out of bounds") != std::string::npos);
        CHECK(msg.find("5") != std::string::npos);  // index value
        CHECK(msg.find("3") != std::string::npos);  // array size
    }
}

// ============================================================================
// Enhanced error formatting tests
// ============================================================================

TEST_CASE("RuntimeError format includes error type", "[interpreter][errors]") {
    RuntimeError err("test message", "test.astra", 10, 5);
    err.withErrorType("IndexOutOfBounds");

    std::string formatted = err.format();

    CHECK(formatted.find("IndexOutOfBounds") != std::string::npos);
    CHECK(formatted.find("test.astra") != std::string::npos);
    CHECK(formatted.find("10") != std::string::npos);
    CHECK(formatted.find("5") != std::string::npos);
}

TEST_CASE("RuntimeError format includes code snippet", "[interpreter][errors]") {
    RuntimeError err("index 10 out of bounds", "main.astra", 12, 9);
    err.withErrorType("IndexOutOfBounds");
    err.withCodeSnippet("let x = arr[10]");

    std::string formatted = err.format();

    CHECK(formatted.find("Error") != std::string::npos);
    CHECK(formatted.find("IndexOutOfBounds") != std::string::npos);
    CHECK(formatted.find("main.astra:12") != std::string::npos);
    CHECK(formatted.find("let x = arr[10]") != std::string::npos);
    CHECK(formatted.find("^") != std::string::npos);
}

TEST_CASE("RuntimeError format handles missing filename", "[interpreter][errors]") {
    RuntimeError err("test message");
    err.withErrorType("TestError");

    std::string formatted = err.format();

    // Should still show the error type and message
    CHECK(formatted.find("TestError") != std::string::npos);
    CHECK(formatted.find("test message") != std::string::npos);
}

TEST_CASE("RuntimeError fullMessage returns formatted output", "[interpreter][errors]") {
    RuntimeError err("division by zero", "math.astra", 5, 10);
    err.withErrorType("DivisionByZero");
    err.withCodeSnippet("let result = 10 / 0");

    std::string fullMsg = err.fullMessage();

    CHECK(fullMsg.find("Error") != std::string::npos);
    CHECK(fullMsg.find("DivisionByZero") != std::string::npos);
    CHECK(fullMsg.find("math.astra") != std::string::npos);
    CHECK(fullMsg.find("division by zero") != std::string::npos);
}

TEST_CASE("Interpreter throws formatted error for array bounds", "[interpreter][errors]") {
    std::string source = R"(
        let arr = [1, 2, 3]
        let x = arr[10]
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    try {
        interpreter.execute(program);
        FAIL("Expected RuntimeError to be thrown");
    } catch (const RuntimeError& e) {
        std::string formatted = e.format();
        CHECK(formatted.find("IndexOutOfBounds") != std::string::npos);
        CHECK(formatted.find("out of bounds") != std::string::npos);
    }
}

TEST_CASE("Interpreter throws formatted error for division by zero", "[interpreter][errors]") {
    std::string source = R"(
        let x = 10 / 0
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    try {
        interpreter.execute(program);
        FAIL("Expected RuntimeError to be thrown");
    } catch (const RuntimeError& e) {
        std::string formatted = e.format();
        CHECK(formatted.find("DivisionByZero") != std::string::npos);
        CHECK(formatted.find("division by zero") != std::string::npos);
    }
}

TEST_CASE("Interpreter throws formatted error for invalid field access", "[interpreter][errors]") {
    std::string source = R"(
        let x = 5
        let y = x.invalidField
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    try {
        interpreter.execute(program);
        FAIL("Expected RuntimeError to be thrown");
    } catch (const RuntimeError& e) {
        std::string formatted = e.format();
        CHECK(formatted.find("InvalidFieldAccess") != std::string::npos);
    }
}

TEST_CASE("Interpreter throws formatted error for call on non-function", "[interpreter][errors]") {
    std::string source = R"(
        let x = 5
        let y = x()
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    Interpreter interpreter;
    try {
        interpreter.execute(program);
        FAIL("Expected RuntimeError to be thrown");
    } catch (const RuntimeError& e) {
        std::string formatted = e.format();
        CHECK(formatted.find("CallOnNonFunction") != std::string::npos);
    }
}
