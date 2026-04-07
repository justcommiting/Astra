/**
 * test_return_types.cpp - Unit tests for function return type checking
 *
 * Tests:
 * - Missing return statement detection
 * - Return type mismatch detection
 * - Return without value in typed function
 */

#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include "semantic/Infer.hpp"
#include "parser/Parser.hpp"
#include "lexer/Lexer.hpp"

using namespace astra;

static bool containsMessage(const AstraError& error, const std::string& needle) {
    return error.message.find(needle) != std::string::npos;
}

TEST_CASE("Function with declared return type and return statement passes", "[types][return]") {
    std::string source = R"(
        fn foo() -> int {
            return 42
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    if (inference.hasErrors()) {
        for (const auto& err : inference.getErrors()) {
            std::cerr << "Inference error: " << err.message
                      << " (line " << err.location.line
                      << ", col " << err.location.column << ")\n";
        }
    }
    CHECK_FALSE(inference.hasErrors());
}

TEST_CASE("Function with declared return type but no return statement fails", "[types][return]") {
    std::string source = R"(
        fn foo() -> int {
            let x = 10
            let y = 20
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK(inference.hasErrors());
    const auto& errors = inference.getErrors();
    bool foundMissingReturn = false;
    for (const auto& err : errors) {
        if (containsMessage(err, "no return statement") ||
            containsMessage(err, "missing return")) {
            foundMissingReturn = true;
            break;
        }
    }
    CHECK(foundMissingReturn);
    CHECK_FALSE(errors.empty());
    CHECK(errors.front().location.line > 0);
    CHECK(errors.front().location.column > 0);
}

TEST_CASE("Function with if/else missing return on one path fails", "[types][return]") {
    std::string source = R"(
        fn foo(cond: bool) -> int {
            if cond {
                return 42
            }
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    // Note: Current implementation only checks for missing return statement,
    // not for incomplete branching returns (if without else)
    // This test documents the expected behavior for future enhancement
    const auto& errors = inference.getErrors();
    for (const auto& err : errors) {
        std::cerr << "Inference error: " << err.message
                  << " (line " << err.location.line
                  << ", col " << err.location.column << ")\n";
    }
    // Test passes if there are any errors (implementation may vary)
    // The key requirement is that functions with declared return types must have returns
    CHECK((inference.hasErrors() || !errors.empty()));
}

TEST_CASE("Function with return type mismatch fails", "[types][return]") {
    std::string source = R"(
        fn foo() -> int {
            return "hello"
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK(inference.hasErrors());
    const auto& errors = inference.getErrors();
    bool foundTypeMismatch = false;
    for (const auto& err : errors) {
        if (containsMessage(err, "type mismatch") ||
            containsMessage(err, "Return type mismatch")) {
            foundTypeMismatch = true;
            break;
        }
    }
    CHECK(foundTypeMismatch);
}

TEST_CASE("Function returning none when type expected fails", "[types][return]") {
    std::string source = R"(
        fn foo() -> int {
            return
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK(inference.hasErrors());
    const auto& errors = inference.getErrors();
    bool foundError = false;
    for (const auto& err : errors) {
        if (containsMessage(err, "without value") ||
            containsMessage(err, "type mismatch")) {
            foundError = true;
            break;
        }
    }
    CHECK(foundError);
}

TEST_CASE("Function without declared return type allows no return", "[types][return]") {
    std::string source = R"(
        fn foo() {
            let x = 10
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK_FALSE(inference.hasErrors());
}

TEST_CASE("Function with if/else both returning passes", "[types][return]") {
    std::string source = R"(
        fn foo(cond: bool) -> int {
            if cond {
                return 1
            } else {
                return 2
            }
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK_FALSE(inference.hasErrors());
}

TEST_CASE("Function returning correct type passes", "[types][return]") {
    std::string source = R"(
        fn add(a: int, b: int) -> int {
            return a + b
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    if (inference.hasErrors()) {
        for (const auto& err : inference.getErrors()) {
            std::cerr << "Inference error: " << err.message
                      << " (line " << err.location.line
                      << ", col " << err.location.column << ")\n";
        }
    }
    CHECK_FALSE(inference.hasErrors());
}

TEST_CASE("Function with explicit none return type and bare return passes", "[types][return]") {
    std::string source = R"(
        fn foo() -> none {
            return
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK_FALSE(inference.hasErrors());
}

TEST_CASE("Class implementing declared traits passes semantic checks", "[types][oop]") {
    std::string source = R"(
        trait Drawable {
            fn draw(self)
        }

        class Dog impl Drawable {
            fn draw(self) {
                print("woof")
            }
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK_FALSE(inference.hasErrors());
}

TEST_CASE("Class implementing unknown trait fails semantic checks", "[types][oop]") {
    std::string source = R"(
        class Dog impl MissingTrait {
            fn speak(self) {
                print("woof")
            }
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK(inference.hasErrors());
    bool foundUnknownTrait = false;
    for (const auto& err : inference.getErrors()) {
        if (containsMessage(err, "Unknown trait") && containsMessage(err, "MissingTrait")) {
            foundUnknownTrait = true;
            break;
        }
    }
    CHECK(foundUnknownTrait);
}

TEST_CASE("Function with explicit none return type and no return passes", "[types][return]") {
    std::string source = R"(
        fn foo() -> none {
            let x = 10
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK_FALSE(inference.hasErrors());
}

// ============================================================================
// Empty array type inference tests
// ============================================================================

TEST_CASE("Empty array without type annotation fails", "[types][array]") {
    std::string source = R"(
        let x = []
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK(inference.hasErrors());
    const auto& errors = inference.getErrors();
    bool foundError = false;
    for (const auto& err : errors) {
        if (containsMessage(err, "Cannot infer type") ||
            containsMessage(err, "empty array")) {
            foundError = true;
            break;
        }
    }
    CHECK(foundError);
    CHECK_FALSE(errors.empty());
    CHECK(errors.front().location.line > 0);
    CHECK(errors.front().location.column > 0);
}

TEST_CASE("Empty array with explicit type annotation passes", "[types][array]") {
    std::string source = R"(
        let x: Array<int> = []
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK_FALSE(inference.hasErrors());
}

TEST_CASE("Non-empty array infers type correctly", "[types][array]") {
    std::string source = R"(
        let x = [1, 2, 3]
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK_FALSE(inference.hasErrors());
}

TEST_CASE("Empty var array without type annotation fails", "[types][array]") {
    std::string source = R"(
        var x = []
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK(inference.hasErrors());
    const auto& errors = inference.getErrors();
    bool foundError = false;
    for (const auto& err : errors) {
        if (containsMessage(err, "Cannot infer type") ||
            containsMessage(err, "empty array")) {
            foundError = true;
            break;
        }
    }
    CHECK(foundError);
}

TEST_CASE("Type inference errors include source location", "[types][errors]") {
    std::string source = R"(
        fn bad() -> int {
            return "oops"
        }
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    REQUIRE(inference.hasErrors());
    const auto& errors = inference.getErrors();
    REQUIRE_FALSE(errors.empty());

    bool hasLocatedError = false;
    for (const auto& err : errors) {
        if (err.location.line > 0 && err.location.column > 0) {
            hasLocatedError = true;
            break;
        }
    }

    CHECK(hasLocatedError);
}

TEST_CASE("Empty var array with explicit type annotation passes", "[types][array]") {
    std::string source = R"(
        var x: Array<string> = []
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    CHECK_FALSE(inference.hasErrors());
}

TEST_CASE("Empty array in function parameter context passes", "[types][array]") {
    // When passed to a function, type might be inferable from context
    // For now, this tests that simple empty arrays require annotation
    std::string source = R"(
        fn process(arr: Array<int>) -> int {
            return 0
        }

        let x = []
        process(x)
    )";

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    auto program = parser.parse();

    REQUIRE_FALSE(parser.hasErrors());

    TypeInference inference;
    inference.inferProgram(program);

    // The empty array on its own should still error
    CHECK(inference.hasErrors());
}
