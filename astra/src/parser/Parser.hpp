/**
 * Parser.hpp - Parser header for the Astra language
 */

#ifndef ASTRA_PARSER_HPP
#define ASTRA_PARSER_HPP

#include "error/ErrorReporter.hpp"
#include "lexer/Token.hpp"
#include "parser/AST.hpp"
#include <vector>
#include <string>
#include <functional>
#include <unordered_map>

namespace astra {

/**
 * Parser for the Astra language using:
 * - Pratt parser for expressions (operator precedence)
 * - Recursive descent for statements and top-level constructs
 */
class Parser {
public:
    /**
     * Construct a parser for the given token stream.
     * @param tokens The tokens to parse
     */
    explicit Parser(std::vector<Token> tokens, const std::string& source = "");
    
    /**
     * Parse the entire program.
     * @return The parsed AST program
     */
    Program parse();
    
    /**
     * Check if there were any parse errors.
     */
    bool hasErrors() const { return !errors_.empty(); }
    
    /**
     * Get all parse errors.
     */
    const std::vector<AstraError>& getErrors() const { return errors_; }
    
private:
    // Operator precedence levels for Pratt parser
    enum class Precedence {
        None = 0,
        Assignment,     // =
        Or,             // or
        And,            // and
        Equality,       // == !=
        Comparison,     // < > <= >=
        Term,           // + -
        Addition,       // + -
        Factor,         // * / %
        Unary,          // - not
        Call,           // () .
        Primary
    };
    
    // Pratt parser function types
    using PrefixFn = std::function<Expr()>;
    using InfixFn = std::function<Expr(Expr)>;
    
    // Statement parsing
    Stmt parseStatement();
    Stmt parseDeclaration();
    Stmt parseLetStatement();
    Stmt parseVarStatement();
    Stmt parseFunctionDef();
    Stmt parseReturnStatement();
    Stmt parsePrintStatement();
    Stmt parseIfStatement();
    Stmt parseWhileStatement();
    Stmt parseForStatement();
    Stmt parseBreakStatement();
    Stmt parseContinueStatement();
    Stmt parseRegionStatement();
    Stmt parseExpressionStatement();
    AstPtr<BlockStmt> parseBlock();
    
    // Expression parsing (Pratt parser)
    Expr parseExpression(Precedence minPrecedence = Precedence::Assignment);
    Expr parsePrefixExpression();
    Expr parseInfixExpression(Expr left);
    
    // Primary expressions
    Expr parseNumber();
    Expr parseString();
    Expr parseBool();
    Expr parseNone();
    Expr parseIdentifier();
    Expr parseGrouping();
    Expr parseUnary();
    Expr parseArrayLiteral();
    Expr parseMapLiteral();
    Expr parseMatchExpression();
    Expr parseAwaitExpression();
    Expr parseSpawnExpression();
    Expr parseNewExpression();
    Expr parseSelfExpression();
    
    // Statement parsing additions
    Stmt parseImportStatement();
    Stmt parseAsyncFunctionDef();
    Stmt parseStructDef();
    Stmt parseClassDef();
    Stmt parseTraitDef();
    Stmt parseImplBlock();
    
    // Struct/class member parsing
    FieldDef parseFieldDef(Visibility defaultVis = Visibility::Public);
    MethodDef parseMethodDef(Visibility defaultVis = Visibility::Public);
    
    // Type annotations
    std::optional<TypeAnnotation> parseTypeAnnotation();
    TypeAnnotation parseType();
    
    // Utility methods
    Token advance();
    Token peek() const;
    Token previous() const;
    bool check(TokenType type) const;
    bool match(TokenType type);
    template<typename... Types>
    bool matchAny(Types... types);
    Token consume(TokenType type, const std::string& message);
    void synchronize();
    void error(const std::string& message);
    void errorAtCurrent(const std::string& message);
    void errorAtToken(const Token& token, const std::string& message);
    bool isAtEnd() const;

    // Precedence helpers
    Precedence getTokenPrecedence(TokenType type) const;
    BinaryOp tokenToBinaryOp(TokenType type) const;
    
    // Skip newlines and indentation
    void skipNewlines();
    
    // State
    std::vector<Token> tokens_;
    size_t current_;
    std::vector<AstraError> errors_;
    std::string source_;           // Source code for better error messages
    std::vector<size_t> lineStarts_; // Byte offset of each line
};

} // namespace astra

#endif // ASTRA_PARSER_HPP
