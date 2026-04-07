/**
 * Infer.hpp - Type inference for the Astra language
 *
 * Provides gradual type inference:
 * - Infers types from initializers
 * - Propagates type information through expressions
 * - Falls back to dynamic Value when types are unknown
 */

#ifndef ASTRA_INFER_HPP
#define ASTRA_INFER_HPP

#include "error/ErrorReporter.hpp"
#include "semantic/TypeSystem.hpp"
#include "parser/AST.hpp"
#include <vector>
#include <string>

namespace astra {

/**
 * Type inferrer for Astra.
 *
 * Walks the AST and infers types where not explicitly annotated.
 * Uses bidirectional inference:
 * - Top-down: expected types flow down from context
 * - Bottom-up: actual types flow up from expressions
 */
class TypeInference {
public:
    TypeInference() = default;

    /**
     * Infer types for an entire program.
     * Populates the type context with inferred information.
     */
    void inferProgram(Program& program);

    /**
     * Check if there were any type errors.
     */
    bool hasErrors() const;

    /**
     * Get type errors.
     */
    const std::vector<AstraError>& getErrors() const;

private:
    SymbolTable symbols_;
    std::vector<AstraError> errors_;
    OptionalType currentFunctionReturnType_;
    bool functionHasReturn_;
    bool functionAllPathsReturn_;

    // Statement inference
    void inferStatement(Stmt& stmt);
    void inferBlock(BlockStmt& block);
    OptionalType inferExpression(Expr& expr);

    // Expression inference
    OptionalType inferExpr(IntLiteralExpr& expr);
    OptionalType inferExpr(FloatLiteralExpr& expr);
    OptionalType inferExpr(BoolLiteralExpr& expr);
    OptionalType inferExpr(StringLiteralExpr& expr);
    OptionalType inferExpr(NoneLiteralExpr& expr);
    OptionalType inferExpr(IdentifierExpr& expr);
    OptionalType inferExpr(BinaryExpr& expr);
    OptionalType inferExpr(UnaryExpr& expr);
    OptionalType inferExpr(CallExpr& expr);
    OptionalType inferExpr(GroupExpr& expr);
    OptionalType inferExpr(ArrayLiteralExpr& expr);
    OptionalType inferExpr(MapLiteralExpr& expr);
    OptionalType inferExpr(IndexExpr& expr);
    OptionalType inferExpr(MatchExpr& expr);
    OptionalType inferExpr(AwaitExpr& expr);
    OptionalType inferExpr(SpawnExpr& expr);
    OptionalType inferExpr(FieldAccessExpr& expr);
    OptionalType inferExpr(NewExpr& expr);
    OptionalType inferExpr(SelfExpr& expr);

    // Statement type inference (Let, Var, Function, etc.)
    void inferStmt(LetStmt& stmt);
    void inferStmt(VarStmt& stmt);
    void inferStmt(FunctionDef& stmt);
    void inferStmt(ReturnStmt& stmt);
    void inferStmt(PrintStmt& stmt);
    void inferStmt(ExprStmt& stmt);
    void inferStmt(BlockStmt& stmt);
    void inferStmt(IfStmt& stmt);
    void inferStmt(WhileStmt& stmt);
    void inferStmt(ForStmt& stmt);
    void inferStmt(BreakStmt& stmt);
    void inferStmt(ContinueStmt& stmt);
    void inferStmt(AssignStmt& stmt);
    void inferStmt(IndexAssignStmt& stmt);
    void inferStmt(RegionStmt& stmt);
    void inferStmt(ImportStmt& stmt);
    void inferStmt(StructDef& stmt);
    void inferStmt(ClassDef& stmt);
    void inferStmt(TraitDef& stmt);
    void inferStmt(ImplBlock& stmt);

    // Match pattern inference helpers
    void inferMatchPattern(Expr& pattern, const OptionalType& matchedType);
    OptionalType inferMatchPatternElementType(const OptionalType& matchedType);

    // Error reporting
    void error(const std::string& message, const SourceLocation& loc);
};

} // namespace astra

#endif // ASTRA_INFER_HPP
