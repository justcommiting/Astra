/**
 * AST.hpp - Abstract Syntax Tree definitions for Astra
 * 
 * Uses std::variant for type-safe AST node representation.
 * Supports:
 * - Expressions (literals, binary ops, unary ops, identifiers, calls)
 * - Statements (let/var declarations, return, print, if, while)
 * - Function definitions
 */

#ifndef ASTRA_AST_HPP
#define ASTRA_AST_HPP

#include <memory>
#include <string>
#include <variant>
#include <vector>
#include <optional>
#include <cstdint>
#include "lexer/Token.hpp"

namespace astra {
    struct AssignStmt;
    struct IndexAssignStmt;

    // Forward declarations for recursive variant types
struct IntLiteralExpr;
struct FloatLiteralExpr;
struct BoolLiteralExpr;
struct StringLiteralExpr;
struct NoneLiteralExpr;
struct IdentifierExpr;
struct BinaryExpr;
struct UnaryExpr;
struct CallExpr;
struct GroupExpr;
struct ArrayLiteralExpr;
struct MapLiteralExpr;
struct IndexExpr;
struct MatchExpr;
struct AwaitExpr;
struct SpawnExpr;
struct FieldAccessExpr;
struct NewExpr;
struct SelfExpr;

struct LetStmt;
struct VarStmt;
struct ReturnStmt;
struct PrintStmt;
struct ExprStmt;
struct BlockStmt;
struct IfStmt;
struct WhileStmt;
struct ForStmt;
struct FunctionDef;
struct RegionStmt;
struct BreakStmt;
struct ContinueStmt;
struct ImportStmt;
struct StructDef;
struct ClassDef;
struct TraitDef;
struct ImplBlock;
struct Program;

// Use unique_ptr for owning AST nodes
template<typename T>
using AstPtr = std::unique_ptr<T>;

/**
 * Type annotation in the source code.
 */
struct TypeAnnotation {
    std::string name;  // Type name (int, float, bool, string, or custom type)
    std::optional<std::vector<TypeAnnotation>> typeArgs;  // For generic types
    
    TypeAnnotation() = default;
    explicit TypeAnnotation(const std::string& n) : name(n) {}
    
    bool isUnknown() const { return name.empty(); }
};

/**
 * Expression variant type - represents all expression types.
 */
using Expr = std::variant<
    AstPtr<IntLiteralExpr>,
    AstPtr<FloatLiteralExpr>,
    AstPtr<BoolLiteralExpr>,
    AstPtr<StringLiteralExpr>,
    AstPtr<NoneLiteralExpr>,
    AstPtr<IdentifierExpr>,
    AstPtr<BinaryExpr>,
    AstPtr<UnaryExpr>,
    AstPtr<CallExpr>,
    AstPtr<GroupExpr>,
    AstPtr<ArrayLiteralExpr>,
    AstPtr<MapLiteralExpr>,
    AstPtr<IndexExpr>,
    AstPtr<MatchExpr>,
    AstPtr<AwaitExpr>,
    AstPtr<SpawnExpr>,
    AstPtr<FieldAccessExpr>,
    AstPtr<NewExpr>,
    AstPtr<SelfExpr>
>;

/**
 * Statement variant type - represents all statement types.
 */
using Stmt = std::variant<
    AstPtr<LetStmt>,
    AstPtr<VarStmt>,
    AstPtr<ReturnStmt>,
    AstPtr<PrintStmt>,
    AstPtr<ExprStmt>,
    AstPtr<BlockStmt>,
    AstPtr<IfStmt>,
    AstPtr<WhileStmt>,
    AstPtr<ForStmt>,
    AstPtr<FunctionDef>,
    AstPtr<AssignStmt>,
    AstPtr<IndexAssignStmt>,
    AstPtr<RegionStmt>,
    AstPtr<BreakStmt>,
    AstPtr<ContinueStmt>,
    AstPtr<ImportStmt>,
    AstPtr<StructDef>,
    AstPtr<ClassDef>,
    AstPtr<TraitDef>,
    AstPtr<ImplBlock>>
    ;

// ============================================================================
// Expression Nodes
// ============================================================================

/**
 * Integer literal expression: 42
 */
struct IntLiteralExpr {
    int64_t value;
    SourceLocation location;
    
    IntLiteralExpr(int64_t v, SourceLocation loc)
        : value(v), location(loc) {}
};

/**
 * Float literal expression: 3.14
 */
struct FloatLiteralExpr {
    double value;
    SourceLocation location;
    
    FloatLiteralExpr(double v, SourceLocation loc)
        : value(v), location(loc) {}
};

/**
 * Boolean literal expression: true, false
 */
struct BoolLiteralExpr {
    bool value;
    SourceLocation location;
    
    BoolLiteralExpr(bool v, SourceLocation loc)
        : value(v), location(loc) {}
};

/**
 * String literal expression: "hello"
 */
struct StringLiteralExpr {
    std::string value;
    SourceLocation location;
    
    StringLiteralExpr(const std::string& v, SourceLocation loc)
        : value(v), location(loc) {}
};

/**
 * None literal expression: none
 */
struct NoneLiteralExpr {
    SourceLocation location;
    
    explicit NoneLiteralExpr(SourceLocation loc)
        : location(loc) {}
};

/**
 * Identifier expression: variableName
 */
struct IdentifierExpr {
    std::string name;
    SourceLocation location;
    
    IdentifierExpr(const std::string& n, SourceLocation loc)
        : name(n), location(loc) {}
};

/**
 * Binary operator types.
 */
enum class BinaryOp {
    Add,        // +
    Sub,        // -
    Mul,        // *
    Div,        // /
    Mod,        // %
    Eq,         // ==
    NotEq,      // !=
    Lt,         // <
    LtEq,       // <=
    Gt,         // >
    GtEq,       // >=
    And,        // and
    Or          // or
};

/**
 * Binary expression: a + b
 */
struct BinaryExpr {
    Expr left;
    BinaryOp op;
    Expr right;
    SourceLocation location;
    
    BinaryExpr(Expr l, BinaryOp o, Expr r, SourceLocation loc)
        : left(std::move(l)), op(o), right(std::move(r)), location(loc) {}
};

/**
 * Unary operator types.
 */
enum class UnaryOp {
    Neg,        // -
    Not         // not
};

/**
 * Unary expression: -x, not x
 */
struct UnaryExpr {
    UnaryOp op;
    Expr operand;
    SourceLocation location;
    
    UnaryExpr(UnaryOp o, Expr e, SourceLocation loc)
        : op(o), operand(std::move(e)), location(loc) {}
};

/**
 * Function call expression: func(arg1, arg2)
 */
struct CallExpr {
    Expr callee;
    std::vector<Expr> arguments;
    SourceLocation location;
    
    CallExpr(Expr c, std::vector<Expr> args, SourceLocation loc)
        : callee(std::move(c)), arguments(std::move(args)), location(loc) {}
};

/**
 * Grouped/parenthesized expression: (expr)
 */
struct GroupExpr {
    Expr inner;
    SourceLocation location;
    
    GroupExpr(Expr e, SourceLocation loc)
        : inner(std::move(e)), location(loc) {}
};

/**
 * Array literal expression: [1, 2, 3]
 */
struct ArrayLiteralExpr {
    std::vector<Expr> elements;
    SourceLocation location;
    
    ArrayLiteralExpr(std::vector<Expr> elems, SourceLocation loc)
        : elements(std::move(elems)), location(loc) {}
};

/**
 * Map/dictionary literal expression: {"key": value, "key2": value2}
 */
struct MapLiteralExpr {
    std::vector<std::pair<Expr, Expr>> entries;  // Key-value pairs
    SourceLocation location;
    
    MapLiteralExpr(std::vector<std::pair<Expr, Expr>> kvs, SourceLocation loc)
        : entries(std::move(kvs)), location(loc) {}
};

/**
 * Index expression: arr[index] or map[key]
 */
struct IndexExpr {
    Expr object;
    Expr index;
    SourceLocation location;
    
    IndexExpr(Expr obj, Expr idx, SourceLocation loc)
        : object(std::move(obj)), index(std::move(idx)), location(loc) {}
};

/**
 * Match case/arm for pattern matching
 */
struct MatchCase {
    Expr pattern;                              // Pattern to match against
    std::optional<Expr> guard;                  // Optional guard condition (if expr)
    Expr body;                                  // Result expression
    SourceLocation location;
    
    MatchCase(Expr pat, std::optional<Expr> g, Expr b, SourceLocation loc)
        : pattern(std::move(pat)), guard(std::move(g)), body(std::move(b)), location(loc) {}
};

/**
 * Match expression for pattern matching:
 * match value {
 *     pattern1 => result1,
 *     pattern2 if guard => result2,
 *     _ => default
 * }
 */
struct MatchExpr {
    Expr value;                     // Value to match against
    std::vector<MatchCase> cases;   // Match cases/arms
    SourceLocation location;
    
    MatchExpr(Expr val, std::vector<MatchCase> cs, SourceLocation loc)
        : value(std::move(val)), cases(std::move(cs)), location(loc) {}
};

/**
 * Await expression: await future
 */
struct AwaitExpr {
    Expr operand;
    SourceLocation location;
    
    AwaitExpr(Expr op, SourceLocation loc)
        : operand(std::move(op)), location(loc) {}
};

/**
 * Spawn expression: spawn function_call()
 */
struct SpawnExpr {
    Expr callee;
    std::vector<Expr> arguments;
    SourceLocation location;
    
    SpawnExpr(Expr c, std::vector<Expr> args, SourceLocation loc)
        : callee(std::move(c)), arguments(std::move(args)), location(loc) {}
};

/**
 * Field access expression: object.field
 */
struct FieldAccessExpr {
    Expr object;
    std::string field;
    SourceLocation location;
    
    FieldAccessExpr(Expr obj, std::string f, SourceLocation loc)
        : object(std::move(obj)), field(std::move(f)), location(loc) {}
};

/**
 * New expression for instantiating structs/classes: new TypeName(args)
 */
struct NewExpr {
    std::string typeName;
    std::vector<Expr> arguments;
    SourceLocation location;
    
    NewExpr(std::string name, std::vector<Expr> args, SourceLocation loc)
        : typeName(std::move(name)), arguments(std::move(args)), location(loc) {}
};

/**
 * Self expression: self reference in method bodies
 */
struct SelfExpr {
    SourceLocation location;
    
    explicit SelfExpr(SourceLocation loc) : location(loc) {}
};

// ============================================================================
// Statement Nodes
// ============================================================================

/**
 * Let (immutable) variable declaration: let x: int = 10
 */
struct LetStmt {
    std::string name;
    std::optional<TypeAnnotation> typeAnnotation;
    Expr initializer;
    SourceLocation location;
    
    LetStmt(const std::string& n, std::optional<TypeAnnotation> type, Expr init, SourceLocation loc)
        : name(n), typeAnnotation(type), initializer(std::move(init)), location(loc) {}
};

/**
 * Var (mutable) variable declaration: var x: int = 10
 */
struct VarStmt {
    std::string name;
    std::optional<TypeAnnotation> typeAnnotation;
    Expr initializer;
    SourceLocation location;
    
    VarStmt(const std::string& n, std::optional<TypeAnnotation> type, Expr init, SourceLocation loc)
        : name(n), typeAnnotation(type), initializer(std::move(init)), location(loc) {}
};

/**
 * Return statement: return expr
 */
struct ReturnStmt {
    std::optional<Expr> value;
    SourceLocation location;
    
    ReturnStmt(std::optional<Expr> v, SourceLocation loc)
        : value(std::move(v)), location(loc) {}
};

/**
 * Print statement: print(expr)
 */
struct PrintStmt {
    Expr value;
    SourceLocation location;
    
    PrintStmt(Expr v, SourceLocation loc)
        : value(std::move(v)), location(loc) {}
};

/**
 * Expression statement: expr
 */
struct ExprStmt {
    Expr expression;
    SourceLocation location;
    
    ExprStmt(Expr e, SourceLocation loc)
        : expression(std::move(e)), location(loc) {}
};

/**
 * Block statement - a list of statements
 */
struct BlockStmt {
    std::vector<Stmt> statements;
    SourceLocation location;
    
    BlockStmt(std::vector<Stmt> stmts, SourceLocation loc)
        : statements(std::move(stmts)), location(loc) {}
};

/**
 * If statement: if condition: body else: elseBody
 */
struct IfStmt {
    Expr condition;
    AstPtr<BlockStmt> thenBranch;
    std::optional<std::variant<AstPtr<IfStmt>, AstPtr<BlockStmt>>> elseBranch;
    SourceLocation location;
    
    IfStmt(Expr cond, AstPtr<BlockStmt> thenB, 
           std::optional<std::variant<AstPtr<IfStmt>, AstPtr<BlockStmt>>> elseB,
           SourceLocation loc)
        : condition(std::move(cond)), thenBranch(std::move(thenB)), 
          elseBranch(std::move(elseB)), location(loc) {}
};

/**
 * While loop: while condition: body
 */
struct WhileStmt {
    Expr condition;
    AstPtr<BlockStmt> body;
    SourceLocation location;
    
    WhileStmt(Expr cond, AstPtr<BlockStmt> b, SourceLocation loc)
        : condition(std::move(cond)), body(std::move(b)), location(loc) {}
};

/**
 * For loop: for var in range(start, end) { body }
 * or: for var in iterable { body }
 * 
 * Currently supports range-based iteration:
 *   for i in range(0, 10) { ... }  -- iterates from 0 to 9
 */
struct ForStmt {
    std::string variable;           // Loop variable name
    Expr iterable;                   // Expression that produces values to iterate (e.g., range call)
    AstPtr<BlockStmt> body;
    SourceLocation location;
    
    ForStmt(std::string var, Expr iter, AstPtr<BlockStmt> b, SourceLocation loc)
        : variable(std::move(var)), iterable(std::move(iter)), body(std::move(b)), location(loc) {}
};

/**
 * Break statement: break (exits the innermost loop)
 */
struct BreakStmt {
    SourceLocation location;
    
    explicit BreakStmt(SourceLocation loc) : location(loc) {}
};

/**
 * Continue statement: continue (skips to next iteration of innermost loop)
 */
struct ContinueStmt {
    SourceLocation location;
    
    explicit ContinueStmt(SourceLocation loc) : location(loc) {}
};

/**
 * Function parameter
 */
struct Parameter {
    std::string name;
    TypeAnnotation type;
    SourceLocation location;
    
    Parameter(const std::string& n, TypeAnnotation t, SourceLocation loc)
        : name(n), type(t), location(loc) {}
};
    /**
     * Assignment statement: x = expression
     */
    struct AssignStmt {
        std::string name;
        Expr value;
        SourceLocation location;

        AssignStmt(std::string n, Expr v, SourceLocation loc)
            : name(std::move(n)), value(std::move(v)), location(loc) {}
    };

    /**
     * Index assignment statement: arr[index] = expression
     */
    struct IndexAssignStmt {
        Expr array;
        Expr index;
        Expr value;
        SourceLocation location;

        IndexAssignStmt(Expr arr, Expr idx, Expr val, SourceLocation loc)
            : array(std::move(arr)), index(std::move(idx)), value(std::move(val)), location(loc) {}
    };
/**
 * Function definition: fn name(params) -> returnType { body }
 * or async fn name(params) -> returnType { body }
 */
struct FunctionDef {
    std::string name;
    std::vector<Parameter> parameters;
    std::optional<TypeAnnotation> returnType;
    AstPtr<BlockStmt> body;
    bool isAsync;                                   // True if async function
    std::vector<TypeAnnotation> genericParams;     // Generic type parameters
    SourceLocation location;
    
    FunctionDef(const std::string& n, std::vector<Parameter> params,
                std::optional<TypeAnnotation> ret, AstPtr<BlockStmt> b,
                SourceLocation loc, bool async = false,
                std::vector<TypeAnnotation> generics = {})
        : name(n), parameters(std::move(params)), returnType(ret),
          body(std::move(b)), isAsync(async), genericParams(std::move(generics)),
          location(loc) {}
};

/**
 * Import statement: import module or from module import name
 */
struct ImportStmt {
    std::string modulePath;                              // Module path (e.g., "std.math")
    std::vector<std::pair<std::string, std::string>> imports;  // [(name, alias), ...] 
    bool importAll;                                       // import * from module
    SourceLocation location;
    
    ImportStmt(const std::string& path, 
               std::vector<std::pair<std::string, std::string>> imps,
               bool all, SourceLocation loc)
        : modulePath(path), imports(std::move(imps)), importAll(all), location(loc) {}
};

/**
 * Region statement for region-based memory management.
 * All allocations made inside the region are stack-allocated and
 * automatically freed when the region scope ends.
 * 
 * region { body }
 * 
 * Variables defined in a region cannot escape the region scope.
 */
struct RegionStmt {
    AstPtr<BlockStmt> body;
    SourceLocation location;
    
    RegionStmt(AstPtr<BlockStmt> b, SourceLocation loc)
        : body(std::move(b)), location(loc) {}
};

/**
 * Visibility modifier for struct/class members
 */
enum class Visibility {
    Public,
    Private
};

/**
 * Field definition within a struct/class
 */
struct FieldDef {
    std::string name;
    TypeAnnotation type;
    std::optional<Expr> defaultValue;
    Visibility visibility;
    SourceLocation location;
    
    FieldDef(std::string n, TypeAnnotation t, std::optional<Expr> def,
             Visibility vis, SourceLocation loc)
        : name(std::move(n)), type(std::move(t)), defaultValue(std::move(def)),
          visibility(vis), location(loc) {}
};

/**
 * Method definition within a struct/class/trait
 */
struct MethodDef {
    std::string name;
    std::vector<Parameter> parameters;
    std::optional<TypeAnnotation> returnType;
    AstPtr<BlockStmt> body;           // nullptr for trait method declarations
    bool isAsync;
    bool isStatic;                    // static methods don't take self
    Visibility visibility;
    std::vector<TypeAnnotation> genericParams;
    SourceLocation location;
    
    MethodDef(std::string n, std::vector<Parameter> params,
              std::optional<TypeAnnotation> ret, AstPtr<BlockStmt> b,
              bool async, bool stat, Visibility vis,
              std::vector<TypeAnnotation> generics, SourceLocation loc)
        : name(std::move(n)), parameters(std::move(params)), returnType(ret),
          body(std::move(b)), isAsync(async), isStatic(stat), visibility(vis),
          genericParams(std::move(generics)), location(loc) {}
};

/**
 * Struct definition:
 * 
 * struct Point {
 *     x: float
 *     y: float
 *     
 *     fn distance(self, other: Point) -> float {
 *         return sqrt((self.x - other.x)^2 + (self.y - other.y)^2)
 *     }
 * }
 */
struct StructDef {
    std::string name;
    std::vector<FieldDef> fields;
    std::vector<MethodDef> methods;
    std::vector<TypeAnnotation> genericParams;
    SourceLocation location;
    
    StructDef(std::string n, std::vector<FieldDef> f, std::vector<MethodDef> m,
              std::vector<TypeAnnotation> generics, SourceLocation loc)
        : name(std::move(n)), fields(std::move(f)), methods(std::move(m)),
          genericParams(std::move(generics)), location(loc) {}
};

/**
 * Class definition (like struct but with inheritance):
 * 
 * class Animal {
 *     name: string
 *     
 *     fn speak(self) -> string {
 *         return "..."
 *     }
 * }
 * 
 * class Dog : Animal {
 *     fn speak(self) -> string {
 *         return "Woof!"
 *     }
 * }
 */
struct ClassDef {
    std::string name;
    std::optional<std::string> baseClass;         // Parent class (single inheritance)
    std::vector<std::string> implementedTraits;   // Traits this class implements
    std::vector<FieldDef> fields;
    std::vector<MethodDef> methods;
    std::vector<TypeAnnotation> genericParams;
    SourceLocation location;
    
    ClassDef(std::string n, std::optional<std::string> base,
             std::vector<std::string> traits,
             std::vector<FieldDef> f, std::vector<MethodDef> m,
             std::vector<TypeAnnotation> generics, SourceLocation loc)
        : name(std::move(n)), baseClass(std::move(base)),
          implementedTraits(std::move(traits)),
          fields(std::move(f)), methods(std::move(m)),
          genericParams(std::move(generics)), location(loc) {}
};

/**
 * Trait definition (interface):
 * 
 * trait Drawable {
 *     fn draw(self)
 *     
 *     fn visible(self) -> bool {
 *         return true
 *     }
 * }
 */
struct TraitDef {
    std::string name;
    std::vector<MethodDef> methods;              // Method signatures (body optional)
    std::vector<TypeAnnotation> genericParams;
    SourceLocation location;
    
    TraitDef(std::string n, std::vector<MethodDef> m,
             std::vector<TypeAnnotation> generics, SourceLocation loc)
        : name(std::move(n)), methods(std::move(m)),
          genericParams(std::move(generics)), location(loc) {}
};

/**
 * Impl block for implementing traits or adding methods to types:
 * 
 * impl Drawable for Circle {
 *     fn draw(self) {
 *         print("Drawing circle")
 *     }
 * }
 * 
 * impl Point {
 *     fn new(x: float, y: float) -> Point {
 *         return Point { x: x, y: y }
 *     }
 * }
 */
struct ImplBlock {
    std::optional<std::string> traitName;         // None for inherent impl
    std::string targetType;                        // Type being implemented
    std::vector<MethodDef> methods;
    std::vector<TypeAnnotation> genericParams;
    SourceLocation location;
    
    ImplBlock(std::optional<std::string> trait, std::string target,
              std::vector<MethodDef> m,
              std::vector<TypeAnnotation> generics, SourceLocation loc)
        : traitName(std::move(trait)), targetType(std::move(target)),
          methods(std::move(m)), genericParams(std::move(generics)),
          location(loc) {}
};

/**
 * Program - the root of the AST
 */
struct Program {
    std::vector<Stmt> statements;

    Program() = default;
    explicit Program(std::vector<Stmt> stmts) : statements(std::move(stmts)) {}

    // Move assignment
    Program& operator=(Program&& other) noexcept {
        if (this != &other) {
            statements = std::move(other.statements);
        }
        return *this;
    }

    // Move constructor
    Program(Program&& other) noexcept : statements(std::move(other.statements)) {}

    // Copy constructor - creates empty program (deep copy not supported)
    Program(const Program& other) : statements() {
        (void)other; // Deep copy of variant<unique_ptr> not supported
    }

    // Copy assignment - creates empty program (deep copy not supported)
    Program& operator=(const Program& other) {
        if (this != &other) {
            statements.clear(); // Deep copy not supported
        }
        (void)other;
        return *this;
    }
};

// ============================================================================
// Helper Functions
// ============================================================================

/**
 * Create an expression from a literal value.
 */
template<typename T, typename... Args>
Expr makeExpr(Args&&... args) {
    return Expr{std::make_unique<T>(std::forward<Args>(args)...)};
}

/**
 * Create a statement.
 */
template<typename T, typename... Args>
Stmt makeStmt(Args&&... args) {
    return Stmt{std::make_unique<T>(std::forward<Args>(args)...)};
}

/**
 * Get the source location of an expression.
 */
inline SourceLocation getExprLocation(const Expr& expr) {
    return std::visit([](const auto& e) -> SourceLocation {
        return e->location;
    }, expr);
}

/**
 * Get the source location of a statement.
 */
inline SourceLocation getStmtLocation(const Stmt& stmt) {
    return std::visit([](const auto& s) -> SourceLocation {
        return s->location;
    }, stmt);
}


/**
 * Convert BinaryOp to string for debugging.
 */
inline std::string binaryOpToString(BinaryOp op) {
    switch (op) {
        case BinaryOp::Add: return "+";
        case BinaryOp::Sub: return "-";
        case BinaryOp::Mul: return "*";
        case BinaryOp::Div: return "/";
        case BinaryOp::Mod: return "%";
        case BinaryOp::Eq: return "==";
        case BinaryOp::NotEq: return "!=";
        case BinaryOp::Lt: return "<";
        case BinaryOp::LtEq: return "<=";
        case BinaryOp::Gt: return ">";
        case BinaryOp::GtEq: return ">=";
        case BinaryOp::And: return "and";
        case BinaryOp::Or: return "or";
    }
    return "?";
}

/**
 * Convert UnaryOp to string for debugging.
 */
inline std::string unaryOpToString(UnaryOp op) {
    switch (op) {
        case UnaryOp::Neg: return "-";
        case UnaryOp::Not: return "not";
    }
    return "?";
}

} // namespace astra

#endif // ASTRA_AST_HPP
