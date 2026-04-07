/**
 * Lexer.hpp - Lexical analyzer header for the Astra language
 */

#ifndef ASTRA_LEXER_HPP
#define ASTRA_LEXER_HPP

#include "lexer/Token.hpp"
#include <string>
#include <vector>

namespace astra {

/**
 * Lexer class for tokenizing Astra source code.
 *
 * The lexer handles:
 * - Identifiers and keywords
 * - Number literals (integer and floating-point)
 * - String literals with escape sequences
 * - Operators and punctuation
 * - Python-style indentation (INDENT/DEDENT tokens)
 * - Comments: // or # for single-line, and C-style block comments
 */
class Lexer {
public:
    /**
     * Construct a lexer for the given source code.
     * @param source The source code to tokenize
     * @param filename Optional filename for error reporting
     */
    explicit Lexer(const std::string& source, const std::string& filename = "<input>");
    
    /**
     * Tokenize the entire source and return all tokens.
     * @return Vector of tokens including EndOfFile token at the end
     */
    std::vector<Token> tokenize();
    
    /**
     * Get the next token from the source.
     * @return The next token
     */
    Token nextToken();
    
private:
    // Scanning methods
    Token handleIndentation();
    Token scanIdentifier();
    Token scanNumber();
    Token scanString();
    Token scanComment();
    Token scanBlockComment();
    Token scanOperator();
    
    // Helper methods
    void skipWhitespace();
    char peek() const;
    char peekNext() const;
    char advance();
    bool isAtEnd() const;
    SourceLocation currentLocation() const;
    Token errorToken(const std::string& message) const;
    
    // State
    std::string source_;
    std::string filename_;
    size_t position_;
    size_t line_;
    size_t column_;
    bool atLineStart_;
    std::vector<size_t> indentStack_;
};

} // namespace astra

#endif // ASTRA_LEXER_HPP
