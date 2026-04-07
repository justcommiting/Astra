/**
 * Parser.cpp - Parser implementation for Astra
 *
 * Uses Pratt parsing for expressions (operator precedence) and
 * recursive descent for statements and declarations.
 */

#include "parser/Parser.hpp"
#include "debug/DebugLogger.hpp"
#include <stdexcept>

namespace astra {

Parser::Parser(std::vector<Token> tokens, const std::string& source)
    : tokens_(std::move(tokens))
    , current_(0)
    , source_(source)
{
    // Build line start indices for error reporting
    if (!source_.empty()) {
        lineStarts_.push_back(0);
        for (size_t i = 0; i < source_.size(); i++) {
            if (source_[i] == '\n') {
                lineStarts_.push_back(i + 1);
            }
        }
    }
}

Program Parser::parse() {
    std::vector<Stmt> statements;

    skipNewlines();

    DEBUG_LOG(DebugLevel::Info, DebugCategory::Parser, "Starting parse with " << tokens_.size() << " tokens");

    while (!isAtEnd()) {
        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "Top-level parse: token="
                  << tokenTypeToString(peek().type) << " at line " << peek().location.line);
        try {
            statements.push_back(parseDeclaration());
        } catch (const std::runtime_error& e) {
            errorAtCurrent(e.what());
            synchronize();
        }
        skipNewlines();
    }

    DEBUG_LOG(DebugLevel::Info, DebugCategory::Parser, "Parse complete with " << statements.size() << " statements");

    return Program(std::move(statements));
}

// ============================================================================
// Statement Parsing
// ============================================================================

Stmt Parser::parseDeclaration() {
    skipNewlines();
    
    if (match(TokenType::Let)) {
        return parseLetStatement();
    }
    if (match(TokenType::Var)) {
        return parseVarStatement();
    }
    if (match(TokenType::Async)) {
        return parseAsyncFunctionDef();
    }
    if (match(TokenType::Fn)) {
        return parseFunctionDef();
    }
    if (match(TokenType::Import)) {
        return parseImportStatement();
    }
    if (check(TokenType::From)) {
        // Handle 'from module import name' syntax
        // Don't consume the token - parseImportStatement will handle it
        return parseImportStatement();
    }
    if (match(TokenType::Struct)) {
        return parseStructDef();
    }
    if (match(TokenType::Class)) {
        return parseClassDef();
    }
    if (match(TokenType::Trait)) {
        return parseTraitDef();
    }
    if (match(TokenType::Impl)) {
        return parseImplBlock();
    }
    
    return parseStatement();
}

Stmt Parser::parseStatement() {
    skipNewlines();
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "parseStatement: current token="
              << tokenTypeToString(peek().type) << " at line " << peek().location.line);

    if (match(TokenType::Return)) {
        return parseReturnStatement();
    }
    if (match(TokenType::Print)) {
        return parsePrintStatement();
    }
    if (match(TokenType::If)) {
        return parseIfStatement();
    }
    if (match(TokenType::While)) {
        return parseWhileStatement();
    }
    if (match(TokenType::For)) {
        return parseForStatement();
    }
    if (match(TokenType::Break)) {
        return parseBreakStatement();
    }
    if (match(TokenType::Continue)) {
        return parseContinueStatement();
    }
    if (match(TokenType::Region)) {
        return parseRegionStatement();
    }

    // Check for assignment statement (identifier followed by '=' or '[...]=' for index assignment)
    if (check(TokenType::Identifier)) {
        // Look ahead to see if this is an assignment
        size_t savedPos = current_;
        Token name = advance();

        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "  checking assignment: identifier='"
                  << name.getString() << "', next token=" << tokenTypeToString(peek().type));

        // Check for index assignment: name[expr] = value
        if (match(TokenType::LeftBracket)) {
            Expr index = parseExpression();
            consume(TokenType::RightBracket, "Expected ']' after index expression");
            if (match(TokenType::Equal)) {
                SourceLocation loc = name.location;
                Expr value = parseExpression();
                matchAny(TokenType::Newline, TokenType::Semicolon);
                // Create identifier expression for the array
                Expr arrayExpr = makeExpr<IdentifierExpr>(name.getString(), name.location);
                return makeStmt<IndexAssignStmt>(std::move(arrayExpr), std::move(index), std::move(value), loc);
            }
            // Not an index assignment, restore position
            current_ = savedPos;
        }
        // Check for simple assignment: name = value
        else if (match(TokenType::Equal)) {
            SourceLocation loc = name.location;
            Expr value = parseExpression();
            matchAny(TokenType::Newline, TokenType::Semicolon);
            return makeStmt<AssignStmt>(name.getString(), std::move(value), loc);
        }
        // Not an assignment, restore position and fall through to expression statement
        current_ = savedPos;
    }

    return parseExpressionStatement();
}

Stmt Parser::parseLetStatement() {
    SourceLocation loc = previous().location;
    
    Token name = consume(TokenType::Identifier, "Expected variable name after 'let'");
    
    std::optional<TypeAnnotation> type;
    if (match(TokenType::Colon)) {
        type = parseType();
    }
    
    consume(TokenType::Equal, "Expected '=' after variable name");
    Expr initializer = parseExpression();
    
    // Optional newline or semicolon
    matchAny(TokenType::Newline, TokenType::Semicolon);
    
    return makeStmt<LetStmt>(name.getString(), type, std::move(initializer), loc);
}

Stmt Parser::parseVarStatement() {
    SourceLocation loc = previous().location;
    
    Token name = consume(TokenType::Identifier, "Expected variable name after 'var'");
    
    std::optional<TypeAnnotation> type;
    if (match(TokenType::Colon)) {
        type = parseType();
    }
    
    consume(TokenType::Equal, "Expected '=' after variable name");
    Expr initializer = parseExpression();
    
    matchAny(TokenType::Newline, TokenType::Semicolon);
    
    return makeStmt<VarStmt>(name.getString(), type, std::move(initializer), loc);
}

Stmt Parser::parseFunctionDef() {
    SourceLocation loc = previous().location;
    
    Token name = consume(TokenType::Identifier, "Expected function name after 'fn'");
    
    // Parse generic type parameters if present: fn name<T, U>(...)
    std::vector<TypeAnnotation> genericParams;
    if (match(TokenType::Less)) {
        do {
            Token typeParam = consume(TokenType::Identifier, "Expected type parameter");
            genericParams.push_back(TypeAnnotation(typeParam.getString()));
        } while (match(TokenType::Comma));
        consume(TokenType::Greater, "Expected '>' after type parameters");
    }
    
    consume(TokenType::LeftParen, "Expected '(' after function name");
    
    std::vector<Parameter> params;
    if (!check(TokenType::RightParen)) {
        do {
            Token paramName = consume(TokenType::Identifier, "Expected parameter name");
            consume(TokenType::Colon, "Expected ':' after parameter name");
            TypeAnnotation paramType = parseType();
            params.emplace_back(paramName.getString(), paramType, paramName.location);
        } while (match(TokenType::Comma));
    }
    
    consume(TokenType::RightParen, "Expected ')' after parameters");
    
    std::optional<TypeAnnotation> returnType;
    if (match(TokenType::Arrow)) {
        returnType = parseType();
    }
    
    // Accept either ':' (for backwards compat) or directly '{' for curly brace syntax
    match(TokenType::Colon);  // Optional colon
    
    AstPtr<BlockStmt> body = parseBlock();
    
    return makeStmt<FunctionDef>(name.getString(), std::move(params), returnType, 
                                  std::move(body), loc, false, std::move(genericParams));
}

Stmt Parser::parseReturnStatement() {
    SourceLocation loc = previous().location;
    
    std::optional<Expr> value;
    if (!check(TokenType::Newline) && !check(TokenType::Semicolon) && !isAtEnd()) {
        value = parseExpression();
    }
    
    matchAny(TokenType::Newline, TokenType::Semicolon);
    
    return makeStmt<ReturnStmt>(std::move(value), loc);
}

Stmt Parser::parsePrintStatement() {
    SourceLocation loc = previous().location;
    
    consume(TokenType::LeftParen, "Expected '(' after 'print'");
    Expr value = parseExpression();
    consume(TokenType::RightParen, "Expected ')' after print argument");
    
    matchAny(TokenType::Newline, TokenType::Semicolon);
    
    return makeStmt<PrintStmt>(std::move(value), loc);
}

Stmt Parser::parseIfStatement() {
    SourceLocation loc = previous().location;
    
    Expr condition = parseExpression();
    
    // Accept either ':' (for backwards compat) or directly '{' for curly brace syntax  
    match(TokenType::Colon);  // Optional colon
    
    AstPtr<BlockStmt> thenBranch = parseBlock();
    
    std::optional<std::variant<AstPtr<IfStmt>, AstPtr<BlockStmt>>> elseBranch;
    
    skipNewlines();
    
    if (match(TokenType::Elif)) {
        // Parse elif as nested if
        auto elifStmt = parseIfStatement();
        auto& ifStmt = std::get<AstPtr<IfStmt>>(elifStmt);
        elseBranch = std::move(ifStmt);
    } else if (match(TokenType::Else)) {
        match(TokenType::Colon);  // Optional colon
        elseBranch = parseBlock();
    }
    
    return makeStmt<IfStmt>(std::move(condition), std::move(thenBranch), 
                            std::move(elseBranch), loc);
}

Stmt Parser::parseWhileStatement() {
    SourceLocation loc = previous().location;
    
    Expr condition = parseExpression();
    
    // Accept either ':' (for backwards compat) or directly '{' for curly brace syntax
    match(TokenType::Colon);  // Optional colon
    
    AstPtr<BlockStmt> body = parseBlock();
    
    return makeStmt<WhileStmt>(std::move(condition), std::move(body), loc);
}

Stmt Parser::parseForStatement() {
    SourceLocation loc = previous().location;
    
    // Parse: for <variable> in <iterable> { body }
    Token varName = consume(TokenType::Identifier, "Expected loop variable name after 'for'");
    consume(TokenType::In, "Expected 'in' after loop variable");
    
    Expr iterable = parseExpression();
    
    // Accept either ':' (for backwards compat) or directly '{' for curly brace syntax
    match(TokenType::Colon);  // Optional colon
    
    AstPtr<BlockStmt> body = parseBlock();
    
    return makeStmt<ForStmt>(varName.getString(), std::move(iterable), std::move(body), loc);
}

Stmt Parser::parseBreakStatement() {
    SourceLocation loc = previous().location;
    matchAny(TokenType::Newline, TokenType::Semicolon);
    return makeStmt<BreakStmt>(loc);
}

Stmt Parser::parseContinueStatement() {
    SourceLocation loc = previous().location;
    matchAny(TokenType::Newline, TokenType::Semicolon);
    return makeStmt<ContinueStmt>(loc);
}

Stmt Parser::parseRegionStatement() {
    SourceLocation loc = previous().location;
    
    AstPtr<BlockStmt> body = parseBlock();
    
    return makeStmt<RegionStmt>(std::move(body), loc);
}

Stmt Parser::parseExpressionStatement() {
    SourceLocation loc = peek().location;
    Expr expr = parseExpression();
    
    matchAny(TokenType::Newline, TokenType::Semicolon);
    
    return makeStmt<ExprStmt>(std::move(expr), loc);
}

AstPtr<BlockStmt> Parser::parseBlock() {
    SourceLocation loc = peek().location;
    std::vector<Stmt> statements;

    skipNewlines();

    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "parseBlock: current token="
              << tokenTypeToString(peek().type) << " at line " << peek().location.line);

    // Use curly braces for block syntax
    if (match(TokenType::LeftBrace)) {
        skipNewlines();

        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "  parsing brace-delimited block");

        // Parse statements until right brace
        while (!check(TokenType::RightBrace) && !isAtEnd()) {
            skipNewlines();
            DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "  loop check: token="
                      << tokenTypeToString(peek().type) << " at line " << peek().location.line);
            if (check(TokenType::RightBrace)) break;
            DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "  block statement: token="
                      << tokenTypeToString(peek().type) << " at line " << peek().location.line);
            statements.push_back(parseDeclaration());
            skipNewlines();
        }

        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "  consuming RightBrace, current token="
                  << tokenTypeToString(peek().type) << " at line " << peek().location.line);
        consume(TokenType::RightBrace, "Expected '}' after block");
        skipNewlines();

        return std::make_unique<BlockStmt>(std::move(statements), loc);
    }

    // Fallback: support Python-style indentation for backwards compatibility
    if (match(TokenType::Indent)) {
        // Parse statements until dedent
        while (!check(TokenType::Dedent) && !isAtEnd()) {
            skipNewlines();
            if (check(TokenType::Dedent)) break;
            statements.push_back(parseDeclaration());
            skipNewlines();
        }

        match(TokenType::Dedent);

        return std::make_unique<BlockStmt>(std::move(statements), loc);
    }

    // Empty block or single-line body (for simple cases)
    if (!check(TokenType::Newline) && !check(TokenType::Dedent) &&
        !check(TokenType::RightBrace) && !isAtEnd()) {
        statements.push_back(parseStatement());
    }

    return std::make_unique<BlockStmt>(std::move(statements), loc);
}

// ============================================================================
// Expression Parsing (Pratt Parser)
// ============================================================================

Expr Parser::parseExpression(Precedence minPrecedence) {
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "parseExpression called with minPrecedence="
              << static_cast<int>(minPrecedence)
              << ", current token: " << tokenTypeToString(peek().type)
              << " at line " << peek().location.line);

    Expr left = parsePrefixExpression();

    while (!isAtEnd()) {
        Precedence prec = getTokenPrecedence(peek().type);
        if (prec <= minPrecedence) {
            break;
        }

        left = parseInfixExpression(std::move(left));
    }

    return left;
}

Expr Parser::parsePrefixExpression() {
    Token token = peek();
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Parser, "parsePrefixExpression: token=" << tokenTypeToString(token.type)
              << " at line " << token.location.line << ", col " << token.location.column);

    switch (token.type) {
        case TokenType::IntLiteral:
            return parseNumber();
        case TokenType::FloatLiteral:
            return parseNumber();
        case TokenType::StringLiteral:
            return parseString();
        case TokenType::BoolLiteral:
            return parseBool();
        case TokenType::None:
            return parseNone();
        case TokenType::Identifier:
            return parseIdentifier();
        case TokenType::Underscore: {
            Token underscoreTok = advance();
            return makeExpr<IdentifierExpr>("_", underscoreTok.location);
        }
        case TokenType::LeftParen:
            return parseGrouping();
        case TokenType::LeftBracket:
            return parseArrayLiteral();
        case TokenType::LeftBrace:
            return parseMapLiteral();
        case TokenType::Match:
            return parseMatchExpression();
        case TokenType::Await:
            return parseAwaitExpression();
        case TokenType::Spawn:
            return parseSpawnExpression();
        case TokenType::New:
            return parseNewExpression();
        case TokenType::Self:
            return parseSelfExpression();
        case TokenType::Minus:
        case TokenType::Not:
            return parseUnary();
        // Allow type keywords to be used as function names (for built-in functions)
        case TokenType::Map:
        case TokenType::Array:
        case TokenType::Int:
        case TokenType::Float:
        case TokenType::Bool:
        case TokenType::String: {
            // Treat type keywords as identifiers when used as function calls
            Token typeTok = advance();
            return makeExpr<IdentifierExpr>(typeTok.lexeme, typeTok.location);
        }
        default:
            DEBUG_LOG(DebugLevel::Error, DebugCategory::Parser, "FATAL: Cannot parse expression from token="
                      << tokenTypeToString(token.type) << " at line " << token.location.line);
            throw std::runtime_error("Expected expression");
    }
}

Expr Parser::parseInfixExpression(Expr left) {
    Token op = advance();
    SourceLocation loc = op.location;
    
    // Handle function calls
    if (op.type == TokenType::LeftParen) {
        std::vector<Expr> args;
        if (!check(TokenType::RightParen)) {
            do {
                args.push_back(parseExpression());
            } while (match(TokenType::Comma));
        }
        consume(TokenType::RightParen, "Expected ')' after function arguments");
        return makeExpr<CallExpr>(std::move(left), std::move(args), loc);
    }
    
    // Handle index access: arr[index] or map[key]
    if (op.type == TokenType::LeftBracket) {
        Expr index = parseExpression();
        consume(TokenType::RightBracket, "Expected ']' after index");
        return makeExpr<IndexExpr>(std::move(left), std::move(index), loc);
    }
    
    // Handle field/method access: obj.field or obj.method()
    if (op.type == TokenType::Dot) {
        Token fieldName = consume(TokenType::Identifier, "Expected field name after '.'");
        return makeExpr<FieldAccessExpr>(std::move(left), fieldName.getString(), loc);
    }

    // Handle range literal: left..right (e.g., 0..10)
    // Creates an array [left, right] which for-loops understand as a range
    if (op.type == TokenType::DotDot) {
        Expr right = parseExpression(Precedence::Addition);
        // Create array literal [left, right]
        std::vector<Expr> elems;
        elems.push_back(std::move(left));
        elems.push_back(std::move(right));
        return makeExpr<ArrayLiteralExpr>(std::move(elems), loc);
    }

    // Binary operators
    BinaryOp binOp = tokenToBinaryOp(op.type);
    Precedence prec = getTokenPrecedence(op.type);

    Expr right = parseExpression(prec);

    return makeExpr<BinaryExpr>(std::move(left), binOp, std::move(right), loc);
}

Expr Parser::parseNumber() {
    Token token = advance();
    if (token.type == TokenType::IntLiteral) {
        return makeExpr<IntLiteralExpr>(token.getInt(), token.location);
    } else {
        return makeExpr<FloatLiteralExpr>(token.getFloat(), token.location);
    }
}

Expr Parser::parseString() {
    Token token = advance();
    return makeExpr<StringLiteralExpr>(token.getString(), token.location);
}

Expr Parser::parseBool() {
    Token token = advance();
    return makeExpr<BoolLiteralExpr>(token.getBool(), token.location);
}

Expr Parser::parseNone() {
    Token token = advance();
    return makeExpr<NoneLiteralExpr>(token.location);
}

Expr Parser::parseIdentifier() {
    Token token = advance();
    return makeExpr<IdentifierExpr>(token.getString(), token.location);
}

Expr Parser::parseGrouping() {
    Token lparen = advance();  // consume '('
    SourceLocation loc = lparen.location;
    
    Expr inner = parseExpression();
    consume(TokenType::RightParen, "Expected ')' after expression");
    
    return makeExpr<GroupExpr>(std::move(inner), loc);
}

Expr Parser::parseUnary() {
    Token op = advance();
    SourceLocation loc = op.location;
    
    UnaryOp unaryOp = (op.type == TokenType::Minus) ? UnaryOp::Neg : UnaryOp::Not;
    Expr operand = parseExpression(Precedence::Unary);
    
    return makeExpr<UnaryExpr>(unaryOp, std::move(operand), loc);
}

// ============================================================================
// Type Annotation Parsing
// ============================================================================

std::optional<TypeAnnotation> Parser::parseTypeAnnotation() {
    if (!match(TokenType::Colon)) {
        return std::nullopt;
    }
    return parseType();
}

TypeAnnotation Parser::parseType() {
    Token token = peek();
    TypeAnnotation result;
    
    // Accept type keywords as type names
    if (token.type == TokenType::Int) {
        advance();
        result = TypeAnnotation("int");
    } else if (token.type == TokenType::Float) {
        advance();
        result = TypeAnnotation("float");
    } else if (token.type == TokenType::Bool) {
        advance();
        result = TypeAnnotation("bool");
    } else if (token.type == TokenType::String) {
        advance();
        result = TypeAnnotation("string");
    } else if (token.type == TokenType::None) {
        advance();
        result = TypeAnnotation("none");
    } else if (token.type == TokenType::Map) {
        advance();
        result = TypeAnnotation("map");
    } else if (token.type == TokenType::Array) {
        advance();
        result = TypeAnnotation("array");
    } else if (token.type == TokenType::Identifier) {
        // Accept identifiers for custom types
        advance();
        result = TypeAnnotation(token.getString());
    } else {
        throw std::runtime_error("Expected type name, got " + tokenTypeToString(token.type));
    }
    
    // Check for generic type arguments: Type<T, U, ...>
    if (match(TokenType::Less)) {
        std::vector<TypeAnnotation> typeArgs;
        do {
            typeArgs.push_back(parseType());
        } while (match(TokenType::Comma));
        consume(TokenType::Greater, "Expected '>' after type arguments");
        result.typeArgs = std::move(typeArgs);
    }
    
    return result;
}

// ============================================================================
// Utility Methods
// ============================================================================

Token Parser::advance() {
    if (!isAtEnd()) {
        current_++;
    }
    return previous();
}

Token Parser::peek() const {
    return tokens_[current_];
}

Token Parser::previous() const {
    return tokens_[current_ - 1];
}

bool Parser::check(TokenType type) const {
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

template<typename... Types>
bool Parser::matchAny(Types... types) {
    return (... || match(types));
}

Token Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) {
        return advance();
    }
    throw std::runtime_error(message);
}

void Parser::synchronize() {
    advance();
    
    while (!isAtEnd()) {
        if (previous().type == TokenType::Newline) return;
        
        switch (peek().type) {
            case TokenType::Fn:
            case TokenType::Let:
            case TokenType::Var:
            case TokenType::If:
            case TokenType::While:
            case TokenType::For:
            case TokenType::Return:
                return;
            default:
                break;
        }
        
        advance();
    }
}

void Parser::error(const std::string& message) {
    SourceLocation loc;
    if (!tokens_.empty()) {
        loc = isAtEnd() ? previous().location : peek().location;
    }
    errors_.emplace_back(ErrorSeverity::Error, ErrorCategory::Parser, message, loc);
}

void Parser::errorAtCurrent(const std::string& message) {
    Token token = peek();
    errors_.emplace_back(ErrorSeverity::Error, ErrorCategory::Parser, message, token.location);
}

void Parser::errorAtToken(const Token& token, const std::string& message) {
    errors_.emplace_back(ErrorSeverity::Error, ErrorCategory::Parser, message, token.location);
}

bool Parser::isAtEnd() const {
    return current_ >= tokens_.size() || peek().type == TokenType::EndOfFile;
}

Parser::Precedence Parser::getTokenPrecedence(TokenType type) const {
    switch (type) {
        case TokenType::Or:
            return Precedence::Or;
        case TokenType::And:
            return Precedence::And;
        case TokenType::EqualEqual:
        case TokenType::NotEqual:
            return Precedence::Equality;
        case TokenType::Less:
        case TokenType::LessEqual:
        case TokenType::Greater:
        case TokenType::GreaterEqual:
            return Precedence::Comparison;
        case TokenType::Plus:
        case TokenType::Minus:
            return Precedence::Term;
        case TokenType::Star:
        case TokenType::Slash:
        case TokenType::Percent:
            return Precedence::Factor;
        case TokenType::LeftParen:
        case TokenType::LeftBracket:
        case TokenType::Dot:
            return Precedence::Call;
        case TokenType::DotDot:
            // Range operator has lower precedence than unary minus
            // so -1..2 is parsed as (-1)..2 not -(1..2)
            return Precedence::Term;
        default:
            return Precedence::None;
    }
}

BinaryOp Parser::tokenToBinaryOp(TokenType type) const {
    switch (type) {
        case TokenType::Plus: return BinaryOp::Add;
        case TokenType::Minus: return BinaryOp::Sub;
        case TokenType::Star: return BinaryOp::Mul;
        case TokenType::Slash: return BinaryOp::Div;
        case TokenType::Percent: return BinaryOp::Mod;
        case TokenType::EqualEqual: return BinaryOp::Eq;
        case TokenType::NotEqual: return BinaryOp::NotEq;
        case TokenType::Less: return BinaryOp::Lt;
        case TokenType::LessEqual: return BinaryOp::LtEq;
        case TokenType::Greater: return BinaryOp::Gt;
        case TokenType::GreaterEqual: return BinaryOp::GtEq;
        case TokenType::And: return BinaryOp::And;
        case TokenType::Or: return BinaryOp::Or;
        default:
            throw std::runtime_error("Unknown binary operator: " + 
                tokenTypeToString(type));
    }
}

void Parser::skipNewlines() {
    while (match(TokenType::Newline)) {}
}

// ============================================================================
// New Expression Parsing Methods
// ============================================================================

Expr Parser::parseArrayLiteral() {
    Token bracket = advance();  // consume '['
    SourceLocation loc = bracket.location;
    
    std::vector<Expr> elements;
    skipNewlines();
    
    if (!check(TokenType::RightBracket)) {
        do {
            skipNewlines();
            elements.push_back(parseExpression());
            skipNewlines();
        } while (match(TokenType::Comma));
    }
    
    skipNewlines();
    consume(TokenType::RightBracket, "Expected ']' after array elements");
    
    return makeExpr<ArrayLiteralExpr>(std::move(elements), loc);
}

Expr Parser::parseMapLiteral() {
    Token brace = advance();  // consume '{'
    SourceLocation loc = brace.location;
    
    std::vector<std::pair<Expr, Expr>> entries;
    skipNewlines();
    
    if (!check(TokenType::RightBrace)) {
        do {
            skipNewlines();
            
            // Parse key (can be string or identifier)
            Expr key = parseExpression();
            
            consume(TokenType::Colon, "Expected ':' after map key");
            skipNewlines();
            
            // Parse value
            Expr value = parseExpression();
            
            entries.push_back({std::move(key), std::move(value)});
            skipNewlines();
        } while (match(TokenType::Comma));
    }
    
    skipNewlines();
    consume(TokenType::RightBrace, "Expected '}' after map entries");
    
    return makeExpr<MapLiteralExpr>(std::move(entries), loc);
}

Expr Parser::parseMatchExpression() {
    Token matchTok = advance();  // consume 'match'
    SourceLocation loc = matchTok.location;
    
    // Parse the value to match against
    Expr value = parseExpression();
    
    consume(TokenType::LeftBrace, "Expected '{' after match expression");
    skipNewlines();
    
    std::vector<MatchCase> cases;
    
    while (!check(TokenType::RightBrace) && !isAtEnd()) {
        skipNewlines();
        if (check(TokenType::RightBrace)) break;
        
        SourceLocation caseLoc = peek().location;
        
        // Parse pattern
        Expr pattern = parseExpression();
        
        // Check for optional guard
        std::optional<Expr> guard;
        if (match(TokenType::If)) {
            guard = parseExpression();
        }
        
        // Expect => or : for the body
        if (!match(TokenType::FatArrow)) {
            consume(TokenType::Colon, "Expected '=>' or ':' after match pattern");
        }
        skipNewlines();
        
        // Parse body expression
        Expr body = parseExpression();
        
        cases.push_back(MatchCase(std::move(pattern), std::move(guard), std::move(body), caseLoc));
        
        // Expect comma or end of match
        skipNewlines();
        if (!check(TokenType::RightBrace)) {
            match(TokenType::Comma);
        }
        skipNewlines();
    }
    
    consume(TokenType::RightBrace, "Expected '}' after match cases");
    
    return makeExpr<MatchExpr>(std::move(value), std::move(cases), loc);
}

Expr Parser::parseAwaitExpression() {
    Token awaitTok = advance();  // consume 'await'
    SourceLocation loc = awaitTok.location;
    
    Expr operand = parseExpression(Precedence::Unary);
    
    return makeExpr<AwaitExpr>(std::move(operand), loc);
}

Expr Parser::parseSpawnExpression() {
    Token spawnTok = advance();  // consume 'spawn'
    SourceLocation loc = spawnTok.location;
    
    // Parse the function call
    Expr callee = parsePrefixExpression();
    
    // If followed by (, it's a call
    if (match(TokenType::LeftParen)) {
        std::vector<Expr> args;
        if (!check(TokenType::RightParen)) {
            do {
                args.push_back(parseExpression());
            } while (match(TokenType::Comma));
        }
        consume(TokenType::RightParen, "Expected ')' after spawn arguments");
        return makeExpr<SpawnExpr>(std::move(callee), std::move(args), loc);
    }
    
    // No arguments
    return makeExpr<SpawnExpr>(std::move(callee), std::vector<Expr>{}, loc);
}

// ============================================================================
// New Statement Parsing Methods
// ============================================================================

Stmt Parser::parseImportStatement() {
    // Check if this is 'from module import ...' or 'import module'
    bool fromSyntax = check(TokenType::From);
    
    SourceLocation loc;
    if (fromSyntax) {
        Token fromTok = advance();  // consume 'from'
        loc = fromTok.location;
    } else {
        loc = previous().location;  // 'import' was already consumed
    }
    
    // Parse module path
    std::string modulePath;
    Token pathToken = consume(TokenType::Identifier, "Expected module name");
    modulePath = pathToken.getString();
    
    // Support dotted paths: std.math
    while (match(TokenType::Dot)) {
        Token next = consume(TokenType::Identifier, "Expected module name after '.'");
        modulePath += "." + next.getString();
    }
    
    std::vector<std::pair<std::string, std::string>> imports;
    bool importAll = false;
    
    if (fromSyntax) {
        // from module import names
        consume(TokenType::Import, "Expected 'import' after module path");
        
        // Check for wildcard import
        if (match(TokenType::Star)) {
            importAll = true;
        } else {
            // Parse import names
            do {
                Token name = consume(TokenType::Identifier, "Expected import name");
                std::string alias = name.getString();
                
                // Check for 'as alias'
                if (match(TokenType::As)) {
                    Token aliasTok = consume(TokenType::Identifier, "Expected alias after 'as'");
                    alias = aliasTok.getString();
                }
                
                imports.push_back({name.getString(), alias});
            } while (match(TokenType::Comma));
        }
    } else {
        // Simple import: import module
        // Can optionally have 'as alias'
        std::string alias = modulePath;
        if (match(TokenType::As)) {
            Token aliasTok = consume(TokenType::Identifier, "Expected alias after 'as'");
            alias = aliasTok.getString();
        }
        imports.push_back({modulePath, alias});
    }
    
    matchAny(TokenType::Newline, TokenType::Semicolon);
    
    return makeStmt<ImportStmt>(modulePath, std::move(imports), importAll, loc);
}

Stmt Parser::parseAsyncFunctionDef() {
    // 'async' has already been consumed
    SourceLocation loc = previous().location;
    
    consume(TokenType::Fn, "Expected 'fn' after 'async'");
    
    Token name = consume(TokenType::Identifier, "Expected function name after 'async fn'");
    
    // Parse generic type parameters if present: fn name<T, U>(...)
    std::vector<TypeAnnotation> genericParams;
    if (match(TokenType::Less)) {
        do {
            Token typeParam = consume(TokenType::Identifier, "Expected type parameter");
            genericParams.push_back(TypeAnnotation(typeParam.getString()));
        } while (match(TokenType::Comma));
        consume(TokenType::Greater, "Expected '>' after type parameters");
    }
    
    consume(TokenType::LeftParen, "Expected '(' after function name");
    
    std::vector<Parameter> params;
    if (!check(TokenType::RightParen)) {
        do {
            Token paramName = consume(TokenType::Identifier, "Expected parameter name");
            consume(TokenType::Colon, "Expected ':' after parameter name");
            TypeAnnotation paramType = parseType();
            params.emplace_back(paramName.getString(), paramType, paramName.location);
        } while (match(TokenType::Comma));
    }
    
    consume(TokenType::RightParen, "Expected ')' after parameters");
    
    std::optional<TypeAnnotation> returnType;
    if (match(TokenType::Arrow)) {
        returnType = parseType();
    }
    
    // Accept either ':' (for backwards compat) or directly '{' for curly brace syntax
    match(TokenType::Colon);  // Optional colon
    
    AstPtr<BlockStmt> body = parseBlock();
    
    return makeStmt<FunctionDef>(name.getString(), std::move(params), returnType, 
                                  std::move(body), loc, true, std::move(genericParams));
}

// ============================================================================
// New Expression Parsing: self, new
// ============================================================================

Expr Parser::parseNewExpression() {
    Token newTok = advance();  // consume 'new'
    SourceLocation loc = newTok.location;
    
    // Parse type name
    Token typeName = consume(TokenType::Identifier, "Expected type name after 'new'");
    
    // Parse constructor arguments
    consume(TokenType::LeftParen, "Expected '(' after type name");
    
    std::vector<Expr> args;
    if (!check(TokenType::RightParen)) {
        do {
            args.push_back(parseExpression());
        } while (match(TokenType::Comma));
    }
    
    consume(TokenType::RightParen, "Expected ')' after constructor arguments");
    
    return makeExpr<NewExpr>(typeName.getString(), std::move(args), loc);
}

Expr Parser::parseSelfExpression() {
    Token selfTok = advance();  // consume 'self'
    return makeExpr<SelfExpr>(selfTok.location);
}

// ============================================================================
// Struct/Class/Trait/Impl Parsing
// ============================================================================

FieldDef Parser::parseFieldDef(Visibility defaultVis) {
    SourceLocation loc = peek().location;
    
    // Check for visibility modifier
    Visibility vis = defaultVis;
    if (match(TokenType::Pub)) {
        vis = Visibility::Public;
    } else if (match(TokenType::Priv)) {
        vis = Visibility::Private;
    }
    
    // Parse field name
    Token name = consume(TokenType::Identifier, "Expected field name");
    
    // Parse type
    consume(TokenType::Colon, "Expected ':' after field name");
    TypeAnnotation type = parseType();
    
    // Parse optional default value
    std::optional<Expr> defaultValue;
    if (match(TokenType::Equal)) {
        defaultValue = parseExpression();
    }
    
    matchAny(TokenType::Newline, TokenType::Semicolon, TokenType::Comma);
    
    return FieldDef(name.getString(), std::move(type), std::move(defaultValue), vis, loc);
}

MethodDef Parser::parseMethodDef(Visibility defaultVis) {
    SourceLocation loc = peek().location;
    
    // Check for visibility modifier
    Visibility vis = defaultVis;
    if (match(TokenType::Pub)) {
        vis = Visibility::Public;
    } else if (match(TokenType::Priv)) {
        vis = Visibility::Private;
    }
    
    // Check for static/async
    bool isStatic = false;
    bool isAsync = false;
    
    // Note: We don't have a static keyword yet, so for now static methods
    // are those that don't have 'self' as first parameter
    
    if (match(TokenType::Async)) {
        isAsync = true;
    }
    
    consume(TokenType::Fn, "Expected 'fn' for method definition");
    
    // Method name can be 'new' (special constructor method) or any identifier
    Token name;
    if (check(TokenType::New)) {
        name = advance();  // Allow 'new' as method name
        name.type = TokenType::Identifier;  // Treat as identifier
        // Adjust lexeme if needed
    } else {
        name = consume(TokenType::Identifier, "Expected method name");
    }
    
    // Parse generic parameters
    std::vector<TypeAnnotation> genericParams;
    if (match(TokenType::Less)) {
        do {
            Token typeParam = consume(TokenType::Identifier, "Expected type parameter");
            genericParams.push_back(TypeAnnotation(typeParam.getString()));
        } while (match(TokenType::Comma));
        consume(TokenType::Greater, "Expected '>' after type parameters");
    }
    
    consume(TokenType::LeftParen, "Expected '(' after method name");
    
    std::vector<Parameter> params;
    
    // Check for self parameter
    if (check(TokenType::Self)) {
        advance();  // consume 'self'
        // self is implicitly typed as Self
        params.emplace_back("self", TypeAnnotation("Self"), loc);
        if (check(TokenType::Comma)) {
            advance();  // consume comma after self
        }
    } else {
        isStatic = true;
    }
    
    // Parse remaining parameters
    if (!check(TokenType::RightParen)) {
        do {
            Token paramName = consume(TokenType::Identifier, "Expected parameter name");
            consume(TokenType::Colon, "Expected ':' after parameter name");
            TypeAnnotation paramType = parseType();
            params.emplace_back(paramName.getString(), paramType, paramName.location);
        } while (match(TokenType::Comma));
    }
    
    consume(TokenType::RightParen, "Expected ')' after parameters");
    
    // Parse return type
    std::optional<TypeAnnotation> returnType;
    if (match(TokenType::Arrow)) {
        returnType = parseType();
    }
    
    // Parse body (optional for trait method declarations)
    AstPtr<BlockStmt> body;
    skipNewlines();
    if (check(TokenType::LeftBrace)) {
        body = parseBlock();
    } else {
        // Method declaration without body (for traits)
        matchAny(TokenType::Newline, TokenType::Semicolon);
    }
    
    return MethodDef(name.getString(), std::move(params), returnType,
                     std::move(body), isAsync, isStatic, vis,
                     std::move(genericParams), loc);
}

Stmt Parser::parseStructDef() {
    SourceLocation loc = previous().location;  // 'struct' was already consumed
    
    Token name = consume(TokenType::Identifier, "Expected struct name");
    
    // Parse generic parameters
    std::vector<TypeAnnotation> genericParams;
    if (match(TokenType::Less)) {
        do {
            Token typeParam = consume(TokenType::Identifier, "Expected type parameter");
            genericParams.push_back(TypeAnnotation(typeParam.getString()));
        } while (match(TokenType::Comma));
        consume(TokenType::Greater, "Expected '>' after type parameters");
    }
    
    consume(TokenType::LeftBrace, "Expected '{' after struct name");
    skipNewlines();
    
    std::vector<FieldDef> fields;
    std::vector<MethodDef> methods;
    
    while (!check(TokenType::RightBrace) && !isAtEnd()) {
        skipNewlines();
        if (check(TokenType::RightBrace)) break;
        
        // Check if this is a method (starts with fn, async, pub, priv before fn)
        bool isMethod = check(TokenType::Fn) || check(TokenType::Async);
        if (check(TokenType::Pub) || check(TokenType::Priv)) {
            // Look ahead to see if fn comes after visibility
            size_t savedPos = current_;
            advance();  // skip visibility
            isMethod = check(TokenType::Fn) || check(TokenType::Async);
            current_ = savedPos;  // restore position
        }
        
        if (isMethod) {
            methods.push_back(parseMethodDef());
        } else {
            fields.push_back(parseFieldDef());
        }
        
        skipNewlines();
    }
    
    consume(TokenType::RightBrace, "Expected '}' after struct body");
    
    return makeStmt<StructDef>(name.getString(), std::move(fields),
                               std::move(methods), std::move(genericParams), loc);
}

Stmt Parser::parseClassDef() {
    SourceLocation loc = previous().location;  // 'class' was already consumed
    
    Token name = consume(TokenType::Identifier, "Expected class name");
    
    // Parse generic parameters
    std::vector<TypeAnnotation> genericParams;
    if (match(TokenType::Less)) {
        do {
            Token typeParam = consume(TokenType::Identifier, "Expected type parameter");
            genericParams.push_back(TypeAnnotation(typeParam.getString()));
        } while (match(TokenType::Comma));
        consume(TokenType::Greater, "Expected '>' after type parameters");
    }
    
    // Parse optional base class and implemented traits in either order:
    //   class Dog : Animal impl Drawable, Printable { }
    //   class Dog impl Drawable, Printable : Animal { }
    //   class Dog impl Drawable, Printable { }
    std::optional<std::string> baseClass;
    std::vector<std::string> implementedTraits;
    while (true) {
        if (match(TokenType::Colon)) {
            if (baseClass.has_value()) {
                throw std::runtime_error("Class can only specify one base class");
            }
            Token baseName = consume(TokenType::Identifier, "Expected base class name");
            baseClass = baseName.getString();
            continue;
        }

        if (match(TokenType::Impl)) {
            do {
                Token traitName = consume(TokenType::Identifier, "Expected trait name after 'impl'");
                implementedTraits.push_back(traitName.getString());
            } while (match(TokenType::Comma));
            continue;
        }

        break;
    }
    
    consume(TokenType::LeftBrace, "Expected '{' after class declaration");
    skipNewlines();
    
    std::vector<FieldDef> fields;
    std::vector<MethodDef> methods;
    
    while (!check(TokenType::RightBrace) && !isAtEnd()) {
        skipNewlines();
        if (check(TokenType::RightBrace)) break;
        
        // Check if this is a method
        bool isMethod = check(TokenType::Fn) || check(TokenType::Async);
        if (check(TokenType::Pub) || check(TokenType::Priv)) {
            size_t savedPos = current_;
            advance();
            isMethod = check(TokenType::Fn) || check(TokenType::Async);
            current_ = savedPos;
        }
        
        if (isMethod) {
            methods.push_back(parseMethodDef());
        } else {
            fields.push_back(parseFieldDef());
        }
        
        skipNewlines();
    }
    
    consume(TokenType::RightBrace, "Expected '}' after class body");
    
    return makeStmt<ClassDef>(name.getString(), baseClass, std::move(implementedTraits),
                              std::move(fields), std::move(methods),
                              std::move(genericParams), loc);
}

Stmt Parser::parseTraitDef() {
    SourceLocation loc = previous().location;  // 'trait' was already consumed
    
    Token name = consume(TokenType::Identifier, "Expected trait name");
    
    // Parse generic parameters
    std::vector<TypeAnnotation> genericParams;
    if (match(TokenType::Less)) {
        do {
            Token typeParam = consume(TokenType::Identifier, "Expected type parameter");
            genericParams.push_back(TypeAnnotation(typeParam.getString()));
        } while (match(TokenType::Comma));
        consume(TokenType::Greater, "Expected '>' after type parameters");
    }
    
    consume(TokenType::LeftBrace, "Expected '{' after trait name");
    skipNewlines();
    
    std::vector<MethodDef> methods;
    
    while (!check(TokenType::RightBrace) && !isAtEnd()) {
        skipNewlines();
        if (check(TokenType::RightBrace)) break;
        
        methods.push_back(parseMethodDef());
        skipNewlines();
    }
    
    consume(TokenType::RightBrace, "Expected '}' after trait body");
    
    return makeStmt<TraitDef>(name.getString(), std::move(methods),
                              std::move(genericParams), loc);
}

Stmt Parser::parseImplBlock() {
    SourceLocation loc = previous().location;  // 'impl' was already consumed
    
    // Parse: impl Type { ... } or impl Trait for Type { ... }
    Token firstName = consume(TokenType::Identifier, "Expected type or trait name");
    
    std::optional<std::string> traitName;
    std::string targetType;
    
    if (match(TokenType::For)) {
        // impl Trait for Type
        traitName = firstName.getString();
        Token typeName = consume(TokenType::Identifier, "Expected type name after 'for'");
        targetType = typeName.getString();
    } else {
        // impl Type (inherent impl)
        targetType = firstName.getString();
    }
    
    // Parse generic parameters
    std::vector<TypeAnnotation> genericParams;
    if (match(TokenType::Less)) {
        do {
            Token typeParam = consume(TokenType::Identifier, "Expected type parameter");
            genericParams.push_back(TypeAnnotation(typeParam.getString()));
        } while (match(TokenType::Comma));
        consume(TokenType::Greater, "Expected '>' after type parameters");
    }
    
    consume(TokenType::LeftBrace, "Expected '{' after impl declaration");
    skipNewlines();
    
    std::vector<MethodDef> methods;
    
    while (!check(TokenType::RightBrace) && !isAtEnd()) {
        skipNewlines();
        if (check(TokenType::RightBrace)) break;
        
        methods.push_back(parseMethodDef());
        skipNewlines();
    }
    
    consume(TokenType::RightBrace, "Expected '}' after impl body");
    
    return makeStmt<ImplBlock>(traitName, targetType, std::move(methods),
                               std::move(genericParams), loc);
}

} // namespace astra
