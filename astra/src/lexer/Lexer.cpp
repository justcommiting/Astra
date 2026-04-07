/**
 * Lexer.cpp - Lexical analyzer for the Astra language
 *
 * Converts source code into a stream of tokens. Handles:
 * - Identifiers and keywords
 * - Number literals (integer and floating-point)
 * - String literals
 * - Operators and punctuation
 * - Python-style indentation tracking
 * - Comments: // or # for single-line, and C-style block comments
 */

#include "lexer/Lexer.hpp"
#include <cctype>
#include <stdexcept>
#include <unordered_map>
#include <iostream>

namespace astra {

// Keyword lookup table
static const std::unordered_map<std::string, TokenType> keywords = {
    {"let", TokenType::Let},
    {"var", TokenType::Var},
    {"fn", TokenType::Fn},
    {"return", TokenType::Return},
    {"if", TokenType::If},
    {"else", TokenType::Else},
    {"elif", TokenType::Elif},
    {"while", TokenType::While},
    {"for", TokenType::For},
    {"in", TokenType::In},
    {"break", TokenType::Break},
    {"continue", TokenType::Continue},
    {"true", TokenType::True},
    {"false", TokenType::False},
    {"none", TokenType::None},
    {"and", TokenType::And},
    {"or", TokenType::Or},
    {"not", TokenType::Not},
    {"print", TokenType::Print},
    {"region", TokenType::Region},
    {"import", TokenType::Import},
    {"from", TokenType::From},
    {"as", TokenType::As},
    {"export", TokenType::Export},
    {"match", TokenType::Match},
    {"case", TokenType::Case},
    {"async", TokenType::Async},
    {"await", TokenType::Await},
    {"spawn", TokenType::Spawn},
    {"struct", TokenType::Struct},
    {"class", TokenType::Class},
    {"trait", TokenType::Trait},
    {"impl", TokenType::Impl},
    {"self", TokenType::Self},
    {"new", TokenType::New},
    {"pub", TokenType::Pub},
    {"priv", TokenType::Priv},
    {"int", TokenType::Int},
    {"float", TokenType::Float},
    {"bool", TokenType::Bool},
    {"string", TokenType::String},
    {"map", TokenType::Map},
    {"array", TokenType::Array},
};

Lexer::Lexer(const std::string& source, const std::string& filename)
    : source_(source)
    , filename_(filename)
    , position_(0)
    , line_(1)
    , column_(1)
    , atLineStart_(true)
{
    // Start with base indentation level of 0
    indentStack_.push_back(0);
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (true) {
        Token token;
        try {
            token = nextToken();
        } catch (const std::out_of_range& e) {
            std::cerr << "[Lexer] std::out_of_range at line " << line_ << ", col " << column_ << ": " << e.what() << std::endl;
            throw;
        }

        // Skip comments in the token stream
        if (token.type != TokenType::Comment) {
            tokens.push_back(token);
        }

        if (token.type == TokenType::EndOfFile) {
            break;
        }
    }

    // No longer need to add DEDENT tokens - using curly brace syntax

    return tokens;
}

Token Lexer::nextToken() {
    // Skip whitespace at start of line without generating indent tokens
    // (curly brace syntax doesn't need INDENT/DEDENT)
    if (atLineStart_) {
        atLineStart_ = false;
        skipWhitespace();  // Just skip whitespace, don't generate INDENT/DEDENT
    }
    
    skipWhitespace();
    
    if (isAtEnd()) {
        return Token(TokenType::EndOfFile, "", currentLocation());
    }
    
    char c = peek();
    
    // Handle newlines
    if (c == '\n') {
        advance();
        atLineStart_ = true;
        return Token(TokenType::Newline, "\\n", currentLocation());
    }
    
    // Handle comments: //, #, and /* */ styles
    if (c == '/' && !isAtEnd() && peekNext() == '/') {
        return scanComment();
    }
    if (c == '/' && !isAtEnd() && peekNext() == '*') {
        advance();  // consume '/'
        return scanBlockComment();  // Handle /* */ style comments
    }

    // Hash comments are supported for compatibility with existing examples.
    if (c == '#') {
        return scanComment();
    }

    // Handle string literals
    if (c == '"' || c == '\'') {
        return scanString();
    }
    
    // Handle numbers
    if (std::isdigit(c)) {
        return scanNumber();
    }
    
    // Handle identifiers and keywords
    if (std::isalpha(c) || c == '_') {
        return scanIdentifier();
    }
    
    // Handle operators and punctuation
    return scanOperator();
}

Token Lexer::handleIndentation() {
    // Count spaces at start of line
    size_t indent = 0;
    size_t startCol = column_;
    
    while (!isAtEnd() && (peek() == ' ' || peek() == '\t')) {
        if (peek() == '\t') {
            indent += 4;  // Treat tab as 4 spaces
        } else {
            indent++;
        }
        advance();
    }
    
    // Skip blank lines and comment-only lines
    if (isAtEnd() ||
        peek() == '\n' ||
        peek() == '#' ||
        (peek() == '/' && (peekNext() == '/' || peekNext() == '*'))) {
        return Token(TokenType::Error, "", currentLocation());  // No indent change
    }
    
    size_t currentIndent = indentStack_.back();
    
    if (indent > currentIndent) {
        // Increased indentation
        indentStack_.push_back(indent);
        return Token(TokenType::Indent, std::string(indent - currentIndent, ' '), 
                    SourceLocation(filename_, line_, startCol));
    } else if (indent < currentIndent) {
        // Decreased indentation - may need multiple DEDENTs
        while (!indentStack_.empty() && indentStack_.back() > indent) {
            indentStack_.pop_back();
        }
        
        if (indentStack_.empty() || indentStack_.back() != indent) {
            return errorToken("Inconsistent indentation");
        }
        
        return Token(TokenType::Dedent, "", 
                    SourceLocation(filename_, line_, startCol));
    }
    
    // Same indentation level
    return Token(TokenType::Error, "", currentLocation());  // No indent change
}

Token Lexer::scanIdentifier() {
    SourceLocation loc = currentLocation();
    size_t start = position_;
    
    while (!isAtEnd() && (std::isalnum(peek()) || peek() == '_')) {
        advance();
    }
    
    std::string lexeme = source_.substr(start, position_ - start);
    
    // Check if it's a keyword
    auto it = keywords.find(lexeme);
    if (it != keywords.end()) {
        // Handle boolean literals specially
        if (it->second == TokenType::True) {
            return Token(TokenType::BoolLiteral, true, lexeme, loc);
        } else if (it->second == TokenType::False) {
            return Token(TokenType::BoolLiteral, false, lexeme, loc);
        }
        return Token(it->second, lexeme, loc);
    }
    
    return Token(TokenType::Identifier, lexeme, lexeme, loc);
}

Token Lexer::scanNumber() {
    SourceLocation loc = currentLocation();
    size_t start = position_;
    bool isFloat = false;
    
    // Scan integer part
    while (!isAtEnd() && std::isdigit(peek())) {
        advance();
    }
    
    // Check for decimal point
    if (!isAtEnd() && peek() == '.' && position_ + 1 < source_.size() && 
        std::isdigit(source_[position_ + 1])) {
        isFloat = true;
        advance();  // consume '.'
        
        // Scan fractional part
        while (!isAtEnd() && std::isdigit(peek())) {
            advance();
        }
    }
    
    // Check for exponent
    if (!isAtEnd() && (peek() == 'e' || peek() == 'E')) {
        isFloat = true;
        advance();
        
        if (!isAtEnd() && (peek() == '+' || peek() == '-')) {
            advance();
        }
        
        if (isAtEnd() || !std::isdigit(peek())) {
            return errorToken("Invalid number literal: expected digit after exponent");
        }
        
        while (!isAtEnd() && std::isdigit(peek())) {
            advance();
        }
    }
    
    std::string lexeme = source_.substr(start, position_ - start);
    
    if (isFloat) {
        double value = std::stod(lexeme);
        return Token(TokenType::FloatLiteral, value, lexeme, loc);
    } else {
        int64_t value = std::stoll(lexeme);
        return Token(TokenType::IntLiteral, value, lexeme, loc);
    }
}

Token Lexer::scanString() {
    SourceLocation loc = currentLocation();
    char quote = advance();  // consume opening quote
    size_t start = position_;
    std::string value;

    while (!isAtEnd() && peek() != quote) {
        if (peek() == '\n') {
            return errorToken("Unterminated string literal");
        }

        if (peek() == '\\') {
            advance();  // consume backslash
            if (isAtEnd()) {
                return errorToken("Unterminated string literal");
            }

            char escaped = advance();
            switch (escaped) {
                case 'n': value += '\n'; break;
                case 't': value += '\t'; break;
                case 'r': value += '\r'; break;
                case '\\': value += '\\'; break;
                case '"': value += '"'; break;
                case '\'': value += '\''; break;
                default:
                    return errorToken("Invalid escape sequence");
            }
        } else {
            value += advance();
        }
    }

    if (isAtEnd()) {
        return errorToken("Unterminated string literal");
    }

    advance();  // consume closing quote

    // Safely compute substring - avoid underflow if start is 0
    size_t lexemeStart = (start > 0) ? start - 1 : 0;
    size_t lexemeLen = position_ >= lexemeStart ? position_ - lexemeStart : 0;
    std::string lexeme = source_.substr(lexemeStart, lexemeLen);
    return Token(TokenType::StringLiteral, value, lexeme, loc);
}

Token Lexer::scanComment() {
    SourceLocation loc = currentLocation();
    size_t start = position_;

    // Consume comment marker at current position.
    if (peek() == '#') {
        advance();
    } else if (peek() == '/' && peekNext() == '/') {
        advance();
        advance();
    } else {
        return errorToken("Expected comment start");
    }

    // Read until end of line
    while (!isAtEnd() && peek() != '\n') {
        advance();
    }

    // Safely compute substring length
    size_t lexemeLen = position_ >= start ? position_ - start : 0;
    std::string lexeme = source_.substr(start, lexemeLen);
    return Token(TokenType::Comment, lexeme, loc);
}

Token Lexer::scanBlockComment() {
    SourceLocation loc = currentLocation();
    // Skip /* */ style comments entirely - rewritten v3

    // We're at '*' after the '/', consume it
    advance();

    // Scan until we find */
    while (!isAtEnd()) {
        // Check for */ using peek and peekNext
        char c = peek();

        // Handle newlines for proper line tracking
        if (c == '\n') {
            atLineStart_ = true;
        }

        // Check if current char is * and next is /
        if (c == '*' && position_ + 1 < source_.size() && source_[position_ + 1] == '/') {
            advance();  // consume '*'
            advance();  // consume '/'
            break;  // exit loop, comment fully consumed
        }

        advance();  // move to next character
    }

    // Return next token (skip the comment entirely)
    return nextToken();
}

Token Lexer::scanOperator() {
    SourceLocation loc = currentLocation();
    char c = advance();
    
    switch (c) {
        case '+': return Token(TokenType::Plus, "+", loc);
        case '-':
            if (!isAtEnd() && peek() == '>') {
                advance();
                return Token(TokenType::Arrow, "->", loc);
            }
            return Token(TokenType::Minus, "-", loc);
        case '*': return Token(TokenType::Star, "*", loc);
        case '/': return Token(TokenType::Slash, "/", loc);
        case '%': return Token(TokenType::Percent, "%", loc);
        case '=':
            if (!isAtEnd() && peek() == '=') {
                advance();
                return Token(TokenType::EqualEqual, "==", loc);
            }
            if (!isAtEnd() && peek() == '>') {
                advance();
                return Token(TokenType::FatArrow, "=>", loc);
            }
            return Token(TokenType::Equal, "=", loc);
        case '!':
            if (!isAtEnd() && peek() == '=') {
                advance();
                return Token(TokenType::NotEqual, "!=", loc);
            }
            return errorToken("Unexpected character '!'");
        case '&':
            if (!isAtEnd() && peek() == '&') {
                advance();
                return Token(TokenType::And, "&&", loc);
            }
            return errorToken("Unexpected character '&'");
        case '|':
            if (!isAtEnd() && peek() == '|') {
                advance();
                return Token(TokenType::Or, "||", loc);
            }
            return Token(TokenType::Pipe, "|", loc);
        case '<':
            if (!isAtEnd() && peek() == '=') {
                advance();
                return Token(TokenType::LessEqual, "<=", loc);
            }
            return Token(TokenType::Less, "<", loc);
        case '>':
            if (!isAtEnd() && peek() == '=') {
                advance();
                return Token(TokenType::GreaterEqual, ">=", loc);
            }
            return Token(TokenType::Greater, ">", loc);
        case '(': return Token(TokenType::LeftParen, "(", loc);
        case ')': return Token(TokenType::RightParen, ")", loc);
        case '[': return Token(TokenType::LeftBracket, "[", loc);
        case ']': return Token(TokenType::RightBracket, "]", loc);
        case '{': return Token(TokenType::LeftBrace, "{", loc);
        case '}': return Token(TokenType::RightBrace, "}", loc);
        case ',': return Token(TokenType::Comma, ",", loc);
        case ':': return Token(TokenType::Colon, ":", loc);
        case ';': return Token(TokenType::Semicolon, ";", loc);
        case '.':
            // Check for range operator ..
            if (peek() == '.') {
                advance();  // consume second '.'
                return Token(TokenType::DotDot, "..", loc);
            }
            return Token(TokenType::Dot, ".", loc);
        default:
            return errorToken(std::string("Unexpected character '") + c + "'");
    }
}

void Lexer::skipWhitespace() {
    while (!isAtEnd()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r') {
            advance();
        } else {
            break;
        }
    }
}

char Lexer::peek() const {
    if (isAtEnd()) return '\0';
    return source_[position_];
}

char Lexer::peekNext() const {
    if (position_ + 1 >= source_.size()) return '\0';
    return source_[position_ + 1];
}

char Lexer::advance() {
    char c = source_[position_++];
    if (c == '\n') {
        line_++;
        column_ = 1;
    } else {
        column_++;
    }
    return c;
}

bool Lexer::isAtEnd() const {
    return position_ >= source_.size();
}

SourceLocation Lexer::currentLocation() const {
    return SourceLocation(filename_, line_, column_);
}

Token Lexer::errorToken(const std::string& message) const {
    return Token(TokenType::Error, message, currentLocation());
}

} // namespace astra

