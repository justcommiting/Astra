/**
 * test_lexer.cpp - Unit tests for the Astra lexer
 * 
 * Uses Catch2 testing framework.
 */

#include <catch2/catch_test_macros.hpp>
#include "lexer/Lexer.hpp"
#include "lexer/Token.hpp"

using namespace astra;

TEST_CASE("Lexer tokenizes identifiers", "[lexer]") {
    Lexer lexer("foo bar _test abc123");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 5);  // 4 identifiers + EOF
    CHECK(tokens[0].type == TokenType::Identifier);
    CHECK(tokens[0].lexeme == "foo");
    CHECK(tokens[1].type == TokenType::Identifier);
    CHECK(tokens[1].lexeme == "bar");
    CHECK(tokens[2].type == TokenType::Identifier);
    CHECK(tokens[2].lexeme == "_test");
    CHECK(tokens[3].type == TokenType::Identifier);
    CHECK(tokens[3].lexeme == "abc123");
    CHECK(tokens[4].type == TokenType::EndOfFile);
}

TEST_CASE("Lexer tokenizes keywords", "[lexer]") {
    Lexer lexer("let var fn return if else while");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 8);
    CHECK(tokens[0].type == TokenType::Let);
    CHECK(tokens[1].type == TokenType::Var);
    CHECK(tokens[2].type == TokenType::Fn);
    CHECK(tokens[3].type == TokenType::Return);
    CHECK(tokens[4].type == TokenType::If);
    CHECK(tokens[5].type == TokenType::Else);
    CHECK(tokens[6].type == TokenType::While);
    CHECK(tokens[7].type == TokenType::EndOfFile);
}

TEST_CASE("Lexer tokenizes integer literals", "[lexer]") {
    Lexer lexer("0 42 12345 999");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 5);
    CHECK(tokens[0].type == TokenType::IntLiteral);
    CHECK(tokens[0].getInt() == 0);
    CHECK(tokens[1].type == TokenType::IntLiteral);
    CHECK(tokens[1].getInt() == 42);
    CHECK(tokens[2].type == TokenType::IntLiteral);
    CHECK(tokens[2].getInt() == 12345);
    CHECK(tokens[3].type == TokenType::IntLiteral);
    CHECK(tokens[3].getInt() == 999);
}

TEST_CASE("Lexer tokenizes float literals", "[lexer]") {
    Lexer lexer("3.14 0.5 123.456");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 4);
    CHECK(tokens[0].type == TokenType::FloatLiteral);
    CHECK(tokens[0].getFloat() == 3.14);
    CHECK(tokens[1].type == TokenType::FloatLiteral);
    CHECK(tokens[1].getFloat() == 0.5);
    CHECK(tokens[2].type == TokenType::FloatLiteral);
    CHECK(tokens[2].getFloat() == 123.456);
}

TEST_CASE("Lexer tokenizes string literals", "[lexer]") {
    Lexer lexer("\"hello\" \"world\" \"with spaces\"");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 4);
    CHECK(tokens[0].type == TokenType::StringLiteral);
    CHECK(tokens[0].getString() == "hello");
    CHECK(tokens[1].type == TokenType::StringLiteral);
    CHECK(tokens[1].getString() == "world");
    CHECK(tokens[2].type == TokenType::StringLiteral);
    CHECK(tokens[2].getString() == "with spaces");
}

TEST_CASE("Lexer tokenizes string escape sequences", "[lexer]") {
    Lexer lexer(R"("hello\nworld" "tab\there" "quote\"test")");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 4);
    CHECK(tokens[0].getString() == "hello\nworld");
    CHECK(tokens[1].getString() == "tab\there");
    CHECK(tokens[2].getString() == "quote\"test");
}

TEST_CASE("Lexer tokenizes operators", "[lexer]") {
    Lexer lexer("+ - * / % = == != < <= > >=");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 13);
    CHECK(tokens[0].type == TokenType::Plus);
    CHECK(tokens[1].type == TokenType::Minus);
    CHECK(tokens[2].type == TokenType::Star);
    CHECK(tokens[3].type == TokenType::Slash);
    CHECK(tokens[4].type == TokenType::Percent);
    CHECK(tokens[5].type == TokenType::Equal);
    CHECK(tokens[6].type == TokenType::EqualEqual);
    CHECK(tokens[7].type == TokenType::NotEqual);
    CHECK(tokens[8].type == TokenType::Less);
    CHECK(tokens[9].type == TokenType::LessEqual);
    CHECK(tokens[10].type == TokenType::Greater);
    CHECK(tokens[11].type == TokenType::GreaterEqual);
}

TEST_CASE("Lexer tokenizes arrow operator", "[lexer]") {
    Lexer lexer("fn add(a: int, b: int) -> int");
    auto tokens = lexer.tokenize();
    
    bool foundArrow = false;
    for (const auto& token : tokens) {
        if (token.type == TokenType::Arrow) {
            foundArrow = true;
            break;
        }
    }
    CHECK(foundArrow);
}

TEST_CASE("Lexer tokenizes punctuation", "[lexer]") {
    Lexer lexer("( ) [ ] { } , : ; .");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 11);
    CHECK(tokens[0].type == TokenType::LeftParen);
    CHECK(tokens[1].type == TokenType::RightParen);
    CHECK(tokens[2].type == TokenType::LeftBracket);
    CHECK(tokens[3].type == TokenType::RightBracket);
    CHECK(tokens[4].type == TokenType::LeftBrace);
    CHECK(tokens[5].type == TokenType::RightBrace);
    CHECK(tokens[6].type == TokenType::Comma);
    CHECK(tokens[7].type == TokenType::Colon);
    CHECK(tokens[8].type == TokenType::Semicolon);
    CHECK(tokens[9].type == TokenType::Dot);
}

TEST_CASE("Lexer handles // comments", "[lexer]") {
    Lexer lexer("let x = 10 // this is a comment\nlet y = 20");
    auto tokens = lexer.tokenize();

    // Comments should be excluded from token stream
    bool hasComment = false;
    for (const auto& token : tokens) {
        if (token.type == TokenType::Comment) {
            hasComment = true;
        }
    }
    CHECK_FALSE(hasComment);
    
    // Should still have the declarations
    CHECK(tokens[0].type == TokenType::Let);
    CHECK(tokens[1].type == TokenType::Identifier);
    CHECK(tokens[1].lexeme == "x");
}

TEST_CASE("Lexer reports full // comment token via nextToken", "[lexer]") {
    Lexer lexer("// first line comment\nlet y = 20");

    Token comment = lexer.nextToken();
    REQUIRE(comment.type == TokenType::Comment);
    CHECK(comment.lexeme == "// first line comment");
    CHECK(comment.location.line == 1);
    CHECK(comment.location.column == 1);

    Token newline = lexer.nextToken();
    REQUIRE(newline.type == TokenType::Newline);

    Token next = lexer.nextToken();
    REQUIRE(next.type == TokenType::Let);
    CHECK(next.location.line == 2);
}

TEST_CASE("Lexer handles # comments", "[lexer]") {
    Lexer lexer("let x = 10 # this is a comment\nlet y = 20");
    auto tokens = lexer.tokenize();

    // Comments should be excluded from token stream and tokenization should terminate.
    REQUIRE_FALSE(tokens.empty());
    CHECK(tokens.back().type == TokenType::EndOfFile);

    bool hasComment = false;
    for (const auto& token : tokens) {
        if (token.type == TokenType::Comment) {
            hasComment = true;
        }
    }
    CHECK_FALSE(hasComment);

    CHECK(tokens[0].type == TokenType::Let);
    CHECK(tokens[1].type == TokenType::Identifier);
    CHECK(tokens[1].lexeme == "x");
}

TEST_CASE("Lexer tokenizes boolean literals", "[lexer]") {
    Lexer lexer("true false");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 3);
    CHECK(tokens[0].type == TokenType::BoolLiteral);
    CHECK(tokens[0].getBool() == true);
    CHECK(tokens[1].type == TokenType::BoolLiteral);
    CHECK(tokens[1].getBool() == false);
}

TEST_CASE("Lexer tokenizes logical operators", "[lexer]") {
    Lexer lexer("and or not");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 4);
    CHECK(tokens[0].type == TokenType::And);
    CHECK(tokens[1].type == TokenType::Or);
    CHECK(tokens[2].type == TokenType::Not);
}

TEST_CASE("Lexer handles curly brace blocks", "[lexer]") {
    std::string source = 
        "fn test() {\n"
        "    let x = 10\n"
        "    return x\n"
        "}\n";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    
    bool hasLeftBrace = false;
    bool hasRightBrace = false;
    
    for (const auto& token : tokens) {
        if (token.type == TokenType::LeftBrace) hasLeftBrace = true;
        if (token.type == TokenType::RightBrace) hasRightBrace = true;
    }
    
    CHECK(hasLeftBrace);
    CHECK(hasRightBrace);
}

TEST_CASE("Lexer tracks line numbers", "[lexer]") {
    std::string source = "let x = 1\nlet y = 2\nlet z = 3";
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    
    // Find tokens on each line
    int line1Count = 0, line2Count = 0, line3Count = 0;
    for (const auto& token : tokens) {
        if (token.type == TokenType::EndOfFile) continue;
        if (token.type == TokenType::Newline) continue;
        if (token.location.line == 1) line1Count++;
        if (token.location.line == 2) line2Count++;
        if (token.location.line == 3) line3Count++;
    }
    
    CHECK(line1Count >= 3);  // let, x, =, 1
    CHECK(line2Count >= 3);
    CHECK(line3Count >= 3);
}

TEST_CASE("Lexer tokenizes complete function", "[lexer]") {
    std::string source = 
        "fn add(a: int, b: int) -> int {\n"
        "    return a + b\n"
        "}\n";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    
    // Check key tokens are present
    bool hasFn = false, hasArrow = false, hasColon = false, hasReturn = false;
    bool hasLeftBrace = false, hasRightBrace = false;
    
    for (const auto& token : tokens) {
        if (token.type == TokenType::Fn) hasFn = true;
        if (token.type == TokenType::Arrow) hasArrow = true;
        if (token.type == TokenType::Colon) hasColon = true;
        if (token.type == TokenType::Return) hasReturn = true;
        if (token.type == TokenType::LeftBrace) hasLeftBrace = true;
        if (token.type == TokenType::RightBrace) hasRightBrace = true;
    }
    
    CHECK(hasFn);
    CHECK(hasArrow);
    CHECK(hasColon);
    CHECK(hasReturn);
    CHECK(hasLeftBrace);
    CHECK(hasRightBrace);
}

TEST_CASE("Lexer handles print statement", "[lexer]") {
    Lexer lexer("print(42)");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() >= 4);
    CHECK(tokens[0].type == TokenType::Print);
    CHECK(tokens[1].type == TokenType::LeftParen);
    CHECK(tokens[2].type == TokenType::IntLiteral);
    CHECK(tokens[3].type == TokenType::RightParen);
}

TEST_CASE("Lexer handles empty input", "[lexer]") {
    Lexer lexer("");
    auto tokens = lexer.tokenize();
    
    REQUIRE(tokens.size() == 1);
    CHECK(tokens[0].type == TokenType::EndOfFile);
}

TEST_CASE("Lexer handles whitespace-only input", "[lexer]") {
    Lexer lexer("   \t   \n   ");
    auto tokens = lexer.tokenize();
    
    // Should only have newline and EOF
    bool onlyWhitespace = true;
    for (const auto& token : tokens) {
        if (token.type != TokenType::Newline && 
            token.type != TokenType::EndOfFile &&
            token.type != TokenType::Indent &&
            token.type != TokenType::Dedent) {
            onlyWhitespace = false;
        }
    }
    CHECK(onlyWhitespace);
}

TEST_CASE("tokenTypeToString returns correct strings", "[lexer]") {
    CHECK(tokenTypeToString(TokenType::Identifier) == "Identifier");
    CHECK(tokenTypeToString(TokenType::IntLiteral) == "IntLiteral");
    CHECK(tokenTypeToString(TokenType::Let) == "Let");
    CHECK(tokenTypeToString(TokenType::Fn) == "Fn");
    CHECK(tokenTypeToString(TokenType::Plus) == "Plus");
    CHECK(tokenTypeToString(TokenType::EndOfFile) == "EndOfFile");
    CHECK(tokenTypeToString(TokenType::Region) == "Region");
}

TEST_CASE("Lexer tokenizes region keyword", "[lexer]") {
    std::string source = "region { let x = 10 }";
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    
    bool hasRegion = false;
    bool hasLeftBrace = false;
    bool hasRightBrace = false;
    
    for (const auto& token : tokens) {
        if (token.type == TokenType::Region) hasRegion = true;
        if (token.type == TokenType::LeftBrace) hasLeftBrace = true;
        if (token.type == TokenType::RightBrace) hasRightBrace = true;
    }
    
    CHECK(hasRegion);
    CHECK(hasLeftBrace);
    CHECK(hasRightBrace);
}
