/**
 * test_parser.cpp - Unit tests for the Astra parser
 * 
 * Tests parsing of new language features:
 * - Pattern matching (match expressions)
 * - Generics (generic type parameters)
 * - Async/await (async functions, spawn)
 * - Modules (import statements)
 * - Map literals
 * - Array literals
 */

#include <catch2/catch_test_macros.hpp>
#include "lexer/Lexer.hpp"
#include "parser/Parser.hpp"
#include "parser/AST.hpp"

using namespace astra;

// Helper to parse a string and return the AST
static Program parseSource(const std::string& source) {
    Lexer lexer(source, "<test>");
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    return parser.parse();
}

// Helper to check if parsing succeeded
static bool parseSucceeds(const std::string& source) {
    Lexer lexer(source, "<test>");
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    parser.parse();
    return !parser.hasErrors();
}

static std::vector<AstraError> parseErrors(const std::string& source) {
    Lexer lexer(source, "<test>");
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens), source);
    parser.parse();
    return parser.getErrors();
}

// ============================================================================
// Pattern Matching Tests
// ============================================================================

TEST_CASE("Parser parses basic match expression", "[parser][match]") {
    std::string source = R"(
        let result = match x {
            0 => "zero",
            1 => "one",
            _ => "many"
        }
    )";
    
    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    REQUIRE(program.statements.size() == 1);
}

TEST_CASE("Parser parses match with guard conditions", "[parser][match]") {
    std::string source = R"(
        let result = match n {
            x if x > 0 => "positive",
            x if x < 0 => "negative",
            _ => "zero"
        }
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses match with string patterns", "[parser][match]") {
    std::string source = R"(
        fn greet(name: string) -> string {
            return match name {
                "Alice" => "Hello Admin",
                "Bob" => "Hello User",
                _ => "Hello Guest"
            }
        }
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses nested match expressions", "[parser][match]") {
    std::string source = R"(
        let result = match outer {
            1 => match inner {
                "a" => "1a",
                _ => "1x"
            },
            _ => "other"
        }
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser errors are structured diagnostics", "[parser][errors]") {
    std::string source = R"(
        fn broken(x: int) {
            let y = (1 + )
        }
    )";

    auto errors = parseErrors(source);
    REQUIRE_FALSE(errors.empty());

    const auto& err = errors.front();
    CHECK(err.severity == ErrorSeverity::Error);
    CHECK(err.category == ErrorCategory::Parser);
    CHECK_FALSE(err.message.empty());
}

TEST_CASE("Parser errors include line and column", "[parser][errors]") {
    std::string source = R"(
        let x = (1 + )
    )";

    auto errors = parseErrors(source);
    REQUIRE_FALSE(errors.empty());

    bool hasLocation = false;
    for (const auto& err : errors) {
        if (err.location.line > 0 && err.location.column > 0) {
            hasLocation = true;
            break;
        }
    }
    CHECK(hasLocation);
}

// ============================================================================
// Generics Tests
// ============================================================================

TEST_CASE("Parser parses generic function with single type parameter", "[parser][generics]") {
    std::string source = R"(
        fn identity<T>(x: T) -> T {
            return x
        }
    )";
    
    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    REQUIRE(program.statements.size() == 1);
    
    auto* fnStmt = std::get_if<AstPtr<FunctionDef>>(&program.statements[0]);
    REQUIRE(fnStmt != nullptr);
    CHECK((*fnStmt)->name == "identity");
    CHECK((*fnStmt)->genericParams.size() == 1);
    CHECK((*fnStmt)->genericParams[0].name == "T");
}

TEST_CASE("Parser parses generic function with multiple type parameters", "[parser][generics]") {
    std::string source = R"(
        fn pair<A, B>(first: A, second: B) -> array {
            return array(first, second)
        }
    )";
    
    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    REQUIRE(program.statements.size() == 1);
    
    auto* fnStmt = std::get_if<AstPtr<FunctionDef>>(&program.statements[0]);
    REQUIRE(fnStmt != nullptr);
    CHECK((*fnStmt)->genericParams.size() == 2);
    CHECK((*fnStmt)->genericParams[0].name == "A");
    CHECK((*fnStmt)->genericParams[1].name == "B");
}

TEST_CASE("Parser parses generic type annotations", "[parser][generics]") {
    std::string source = R"(
        fn process(items: array<int>) -> array<string> {
            return items
        }
    )";
    
    CHECK(parseSucceeds(source));
}

// ============================================================================
// Async/Await Tests
// ============================================================================

TEST_CASE("Parser parses async function declaration", "[parser][async]") {
    std::string source = R"(
        async fn fetch_data(url: string) -> string {
            return "data"
        }
    )";
    
    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    REQUIRE(program.statements.size() == 1);
    
    auto* fnStmt = std::get_if<AstPtr<FunctionDef>>(&program.statements[0]);
    REQUIRE(fnStmt != nullptr);
    CHECK((*fnStmt)->name == "fetch_data");
    CHECK((*fnStmt)->isAsync == true);
}

TEST_CASE("Parser parses await expression", "[parser][async]") {
    std::string source = R"(
        async fn main() {
            let result = await fetch_data("http://example.com")
        }
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses spawn expression", "[parser][async]") {
    std::string source = R"(
        fn main() {
            let task = spawn compute(42)
        }
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses spawn with multiple arguments", "[parser][async]") {
    std::string source = R"(
        fn main() {
            let task = spawn process_data(data, options, callback)
        }
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses async generic function", "[parser][async][generics]") {
    std::string source = R"(
        async fn fetch<T>(id: int) -> T {
            return none
        }
    )";
    
    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    
    auto* fnStmt = std::get_if<AstPtr<FunctionDef>>(&program.statements[0]);
    REQUIRE(fnStmt != nullptr);
    CHECK((*fnStmt)->isAsync == true);
    CHECK((*fnStmt)->genericParams.size() == 1);
}

// ============================================================================
// Class/Trait/Impl Tests
// ============================================================================

TEST_CASE("Parser parses class with implemented traits", "[parser][oop]") {
    std::string source = R"(
        class Dog : Animal impl Drawable, Speakable {
            fn speak(self) -> string {
                return "woof"
            }
        }
    )";

    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    REQUIRE(program.statements.size() == 1);

    auto* classStmt = std::get_if<AstPtr<ClassDef>>(&program.statements[0]);
    REQUIRE(classStmt != nullptr);
    REQUIRE((*classStmt)->baseClass.has_value());
    CHECK((*classStmt)->baseClass.value() == "Animal");
    REQUIRE((*classStmt)->implementedTraits.size() == 2);
    CHECK((*classStmt)->implementedTraits[0] == "Drawable");
    CHECK((*classStmt)->implementedTraits[1] == "Speakable");
}

TEST_CASE("Parser parses class with traits before base class", "[parser][oop]") {
    std::string source = R"(
        class Dog impl Drawable, Speakable : Animal {
            fn speak(self) -> string {
                return "woof"
            }
        }
    )";

    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    REQUIRE(program.statements.size() == 1);

    auto* classStmt = std::get_if<AstPtr<ClassDef>>(&program.statements[0]);
    REQUIRE(classStmt != nullptr);
    REQUIRE((*classStmt)->baseClass.has_value());
    CHECK((*classStmt)->baseClass.value() == "Animal");
    REQUIRE((*classStmt)->implementedTraits.size() == 2);
    CHECK((*classStmt)->implementedTraits[0] == "Drawable");
    CHECK((*classStmt)->implementedTraits[1] == "Speakable");
}

TEST_CASE("Parser rejects multiple base classes in class declaration", "[parser][oop]") {
    std::string source = R"(
        class Dog : Animal : Mammal {
        }
    )";

    CHECK_FALSE(parseSucceeds(source));
}

TEST_CASE("Parser parses trait implementation block", "[parser][oop]") {
    std::string source = R"(
        impl Drawable for Dog {
            fn draw(self) {
                print("draw")
            }
        }
    )";

    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    REQUIRE(program.statements.size() == 1);

    auto* implStmt = std::get_if<AstPtr<ImplBlock>>(&program.statements[0]);
    REQUIRE(implStmt != nullptr);
    REQUIRE((*implStmt)->traitName.has_value());
    CHECK((*implStmt)->traitName.value() == "Drawable");
    CHECK((*implStmt)->targetType == "Dog");
}

// ============================================================================
// Module/Import Tests
// ============================================================================

TEST_CASE("Parser parses simple import statement", "[parser][modules]") {
    std::string source = R"(
        import math
    )";
    
    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    REQUIRE(program.statements.size() == 1);
    
    auto* importStmt = std::get_if<AstPtr<ImportStmt>>(&program.statements[0]);
    REQUIRE(importStmt != nullptr);
    CHECK((*importStmt)->modulePath == "math");
}

TEST_CASE("Parser parses dotted import path", "[parser][modules]") {
    std::string source = R"(
        import std.math
    )";
    
    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    
    auto* importStmt = std::get_if<AstPtr<ImportStmt>>(&program.statements[0]);
    REQUIRE(importStmt != nullptr);
    CHECK((*importStmt)->modulePath == "std.math");
}

TEST_CASE("Parser parses import with alias", "[parser][modules]") {
    std::string source = R"(
        import long_module_name as short
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses from...import statement", "[parser][modules]") {
    std::string source = R"(
        from math import sin, cos, tan
    )";
    
    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    
    auto* importStmt = std::get_if<AstPtr<ImportStmt>>(&program.statements[0]);
    REQUIRE(importStmt != nullptr);
    CHECK((*importStmt)->modulePath == "math");
    CHECK((*importStmt)->imports.size() == 3);
}

TEST_CASE("Parser parses from...import with alias", "[parser][modules]") {
    std::string source = R"(
        from utils import helper as h, processor as p
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses wildcard import", "[parser][modules]") {
    std::string source = R"(
        from math import *
    )";
    
    CHECK(parseSucceeds(source));
    auto program = parseSource(source);
    
    auto* importStmt = std::get_if<AstPtr<ImportStmt>>(&program.statements[0]);
    REQUIRE(importStmt != nullptr);
    CHECK((*importStmt)->importAll == true);
}

// ============================================================================
// Map Literal Tests
// ============================================================================

TEST_CASE("Parser parses empty map literal", "[parser][map]") {
    std::string source = R"(
        let m = {}
    )";
    
    // Note: Empty braces might be ambiguous with blocks
    // This tests the map literal parsing
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses map literal with string keys", "[parser][map]") {
    std::string source = R"(
        let person = {"name": "Alice", "age": 30}
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses nested map literal", "[parser][map]") {
    std::string source = R"(
        let config = {
            "database": {
                "host": "localhost",
                "port": 5432
            },
            "debug": true
        }
    )";
    
    CHECK(parseSucceeds(source));
}

// ============================================================================
// Array Literal Tests
// ============================================================================

TEST_CASE("Parser parses empty array literal", "[parser][array]") {
    std::string source = R"(
        let arr = []
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses array literal with elements", "[parser][array]") {
    std::string source = R"(
        let numbers = [1, 2, 3, 4, 5]
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses nested array literal", "[parser][array]") {
    std::string source = R"(
        let matrix = [[1, 2], [3, 4], [5, 6]]
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser parses array index access", "[parser][array]") {
    std::string source = R"(
        let x = arr[0]
        let y = arr[-1]
        let z = matrix[0][1]
    )";
    
    CHECK(parseSucceeds(source));
}

// ============================================================================
// Combined Feature Tests
// ============================================================================

TEST_CASE("Parser parses complex program with multiple features", "[parser][integration]") {
    std::string source = R"(
        import std.io
        from math import sqrt, pow
        
        async fn process_data<T>(items: array<T>) -> map {
            let results = {}
            
            for item in items {
                let value = match item {
                    0 => "zero",
                    _ => "other"
                }
                let task = spawn compute(item)
            }
            
            return results
        }
        
        fn main() {
            let data = [1, 2, 3, 4, 5]
            let result = process_data(data)
            print(result)
        }
    )";
    
    CHECK(parseSucceeds(source));
}

TEST_CASE("Parser handles function with all features", "[parser][integration]") {
    std::string source = R"(
        async fn complex_function<A, B, C>(arg1: A, arg2: B, arg3: C) -> map {
            let config = {
                "enabled": true,
                "values": [1, 2, 3]
            }
            
            let result = match arg1 {
                "test" if arg2 => config,
                _ => none
            }
            
            return result
        }
    )";
    
    CHECK(parseSucceeds(source));
}
