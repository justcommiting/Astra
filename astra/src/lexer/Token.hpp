/**
 * Token.hpp - Token definitions for the Astra lexer
 * 
 * Defines all token types used by the Astra programming language including:
 * - Identifiers, numbers, strings
 * - Keywords (let, var, fn, return, if, else, while, etc.)
 * - Operators and punctuation
 * - Indentation markers for Python-like syntax
 */

#ifndef ASTRA_TOKEN_HPP
#define ASTRA_TOKEN_HPP

#include <string>
#include <variant>
#include <cstdint>

namespace astra {

/**
 * Enumeration of all token types in the Astra language.
 */
enum class TokenType {
    // Literals
    Identifier,      // Variable and function names
    IntLiteral,      // Integer literals like 42
    FloatLiteral,    // Floating-point literals like 3.14
    StringLiteral,   // String literals like "hello"
    BoolLiteral,     // true or false
    
    // Keywords
    Let,             // let - immutable binding
    Var,             // var - mutable binding
    Fn,              // fn - function definition
    Return,          // return statement
    If,              // if conditional
    Else,            // else branch
    Elif,            // elif branch
    While,           // while loop
    For,             // for loop
    In,              // in keyword (for loops)
    Break,           // break statement
    Continue,        // continue statement
    True,            // boolean true
    False,           // boolean false
    None,            // none/null value
    And,             // logical and
    Or,              // logical or
    Not,             // logical not
    Print,           // print statement
    Region,          // region block for stack allocation
    Import,          // import statement
    From,            // from keyword (for imports)
    As,              // as keyword (for aliases)
    Export,          // export keyword
    Match,           // match expression
    Case,            // case in match
    Async,           // async function modifier
    Await,           // await expression
    Spawn,           // spawn concurrent task
    Struct,          // struct definition
    Class,           // class definition
    Trait,           // trait definition
    Impl,            // trait implementation
    Self,            // self reference in methods
    New,             // new keyword for instantiation
    Pub,             // public visibility modifier
    Priv,            // private visibility modifier
    
    // Type keywords
    Int,             // int type
    Float,           // float type
    Bool,            // bool type
    String,          // string type
    Map,             // map type
    Array,           // array type
    
    // Operators
    Plus,            // +
    Minus,           // -
    Star,            // *
    Slash,           // /
    Percent,         // %
    Equal,           // =
    EqualEqual,      // ==
    NotEqual,        // !=
    Less,            // <
    LessEqual,       // <=
    Greater,         // >
    GreaterEqual,    // >=
    Arrow,           // ->
    FatArrow,        // =>
    Pipe,            // |
    
    // Punctuation
    LeftParen,       // (
    RightParen,      // )
    LeftBracket,     // [
    RightBracket,    // ]
    LeftBrace,       // {
    RightBrace,      // }
    Comma,           // ,
    Colon,           // :
    Semicolon,       // ;
    Dot,             // .
    DotDot,          // .. (range literal)
    Underscore,      // _ (wildcard pattern)
    
    // Indentation markers (for Python-like syntax)
    Indent,          // Increase in indentation level
    Dedent,          // Decrease in indentation level
    Newline,         // End of line
    
    // Special
    Comment,         // // or /* */ comment
    EndOfFile,       // End of input
    Error            // Lexer error token
};

/**
 * Represents a literal value that can be held by a token.
 */
using TokenValue = std::variant<
    std::monostate,   // No value (for keywords, operators, etc.)
    int64_t,          // Integer literals
    double,           // Float literals
    std::string,      // String literals and identifiers
    bool              // Boolean literals
>;

/**
 * Source location information for error reporting.
 */
struct SourceLocation {
    std::string filename;
    size_t line;
    size_t column;
    
    SourceLocation() : filename(""), line(1), column(1) {}
    SourceLocation(const std::string& file, size_t l, size_t c)
        : filename(file), line(l), column(c) {}
};

/**
 * Represents a single token produced by the lexer.
 */
struct Token {
    TokenType type;
    TokenValue value;
    SourceLocation location;
    std::string lexeme;  // Original text that formed the token
    
    Token() : type(TokenType::Error), value(std::monostate{}), location(), lexeme() {}
    
    Token(TokenType t, const std::string& lex, SourceLocation loc)
        : type(t), value(std::monostate{}), location(loc), lexeme(lex) {}
    
    Token(TokenType t, TokenValue val, const std::string& lex, SourceLocation loc)
        : type(t), value(val), location(loc), lexeme(lex) {}
    
    /**
     * Check if this token is of a specific type.
     */
    bool is(TokenType t) const { return type == t; }
    
    /**
     * Check if this token is one of several types.
     */
    template<typename... Types>
    bool isOneOf(Types... types) const {
        return (... || is(types));
    }
    
    /**
     * Get the string value of the token (for identifiers and string literals).
     */
    std::string getString() const {
        if (auto* str = std::get_if<std::string>(&value)) {
            return *str;
        }
        return lexeme;
    }
    
    /**
     * Get the integer value of the token.
     */
    int64_t getInt() const {
        if (auto* val = std::get_if<int64_t>(&value)) {
            return *val;
        }
        return 0;
    }
    
    /**
     * Get the float value of the token.
     */
    double getFloat() const {
        if (auto* val = std::get_if<double>(&value)) {
            return *val;
        }
        return 0.0;
    }
    
    /**
     * Get the boolean value of the token.
     */
    bool getBool() const {
        if (auto* val = std::get_if<bool>(&value)) {
            return *val;
        }
        return false;
    }
};

/**
 * Convert a TokenType to its string representation for debugging.
 */
inline std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::Identifier: return "Identifier";
        case TokenType::IntLiteral: return "IntLiteral";
        case TokenType::FloatLiteral: return "FloatLiteral";
        case TokenType::StringLiteral: return "StringLiteral";
        case TokenType::BoolLiteral: return "BoolLiteral";
        case TokenType::Let: return "Let";
        case TokenType::Var: return "Var";
        case TokenType::Fn: return "Fn";
        case TokenType::Return: return "Return";
        case TokenType::If: return "If";
        case TokenType::Else: return "Else";
        case TokenType::Elif: return "Elif";
        case TokenType::While: return "While";
        case TokenType::For: return "For";
        case TokenType::In: return "In";
        case TokenType::Break: return "Break";
        case TokenType::Continue: return "Continue";
        case TokenType::True: return "True";
        case TokenType::False: return "False";
        case TokenType::None: return "None";
        case TokenType::And: return "And";
        case TokenType::Or: return "Or";
        case TokenType::Not: return "Not";
        case TokenType::Print: return "Print";
        case TokenType::Region: return "Region";
        case TokenType::Import: return "Import";
        case TokenType::From: return "From";
        case TokenType::As: return "As";
        case TokenType::Export: return "Export";
        case TokenType::Match: return "Match";
        case TokenType::Case: return "Case";
        case TokenType::Async: return "Async";
        case TokenType::Await: return "Await";
        case TokenType::Spawn: return "Spawn";
        case TokenType::Struct: return "Struct";
        case TokenType::Class: return "Class";
        case TokenType::Trait: return "Trait";
        case TokenType::Impl: return "Impl";
        case TokenType::Self: return "Self";
        case TokenType::New: return "New";
        case TokenType::Pub: return "Pub";
        case TokenType::Priv: return "Priv";
        case TokenType::Int: return "Int";
        case TokenType::Float: return "Float";
        case TokenType::Bool: return "Bool";
        case TokenType::String: return "String";
        case TokenType::Map: return "Map";
        case TokenType::Array: return "Array";
        case TokenType::Plus: return "Plus";
        case TokenType::Minus: return "Minus";
        case TokenType::Star: return "Star";
        case TokenType::Slash: return "Slash";
        case TokenType::Percent: return "Percent";
        case TokenType::Equal: return "Equal";
        case TokenType::EqualEqual: return "EqualEqual";
        case TokenType::NotEqual: return "NotEqual";
        case TokenType::Less: return "Less";
        case TokenType::LessEqual: return "LessEqual";
        case TokenType::Greater: return "Greater";
        case TokenType::GreaterEqual: return "GreaterEqual";
        case TokenType::Arrow: return "Arrow";
        case TokenType::FatArrow: return "FatArrow";
        case TokenType::Pipe: return "Pipe";
        case TokenType::LeftParen: return "LeftParen";
        case TokenType::RightParen: return "RightParen";
        case TokenType::LeftBracket: return "LeftBracket";
        case TokenType::RightBracket: return "RightBracket";
        case TokenType::LeftBrace: return "LeftBrace";
        case TokenType::RightBrace: return "RightBrace";
        case TokenType::Comma: return "Comma";
        case TokenType::Colon: return "Colon";
        case TokenType::Semicolon: return "Semicolon";
        case TokenType::Dot: return "Dot";
        case TokenType::DotDot: return "DotDot";
        case TokenType::Underscore: return "Underscore";
        case TokenType::Indent: return "Indent";
        case TokenType::Dedent: return "Dedent";
        case TokenType::Newline: return "Newline";
        case TokenType::Comment: return "Comment";
        case TokenType::EndOfFile: return "EndOfFile";
        case TokenType::Error: return "Error";
    }
    return "Unknown";
}

} // namespace astra

#endif // ASTRA_TOKEN_HPP
