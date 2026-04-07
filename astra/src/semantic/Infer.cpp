/**
 * Infer.cpp - Type inference implementation for Astra
 *
 * Performs type inference and type checking on the AST.
 * Uses gradual typing with std::optional to represent unknown types.
 */

#include "semantic/Infer.hpp"
#include <unordered_set>

namespace astra {

void TypeInference::inferProgram(Program& program) {
    // Predeclare user-defined nominal types so references work regardless of declaration order.
    for (auto& stmt : program.statements) {
        if (auto* structDef = std::get_if<AstPtr<StructDef>>(&stmt)) {
            if (!symbols_.lookup((*structDef)->name)) {
                symbols_.define((*structDef)->name, Symbol((*structDef)->name, TypeUtils::makeDynamic(), false));
            }
        } else if (auto* classDef = std::get_if<AstPtr<ClassDef>>(&stmt)) {
            if (!symbols_.lookup((*classDef)->name)) {
                symbols_.define((*classDef)->name, Symbol((*classDef)->name, TypeUtils::makeDynamic(), false));
            }
        } else if (auto* traitDef = std::get_if<AstPtr<TraitDef>>(&stmt)) {
            if (!symbols_.lookup((*traitDef)->name)) {
                symbols_.define((*traitDef)->name, Symbol((*traitDef)->name, TypeUtils::makeDynamic(), false));
            }
        }
    }

    for (auto& stmt : program.statements) {
        inferStatement(stmt);
    }
}

bool TypeInference::hasErrors() const { return !errors_.empty(); }
const std::vector<AstraError>& TypeInference::getErrors() const { return errors_; }

void TypeInference::inferStatement(Stmt& stmt) {
    std::visit([this](auto& s) { inferStmt(*s); }, stmt);
}

void TypeInference::inferStmt(LetStmt& stmt) {
    OptionalType initType = inferExpression(stmt.initializer);

    OptionalType declaredType;
    if (stmt.typeAnnotation) {
        declaredType = TypeUtils::parseType(stmt.typeAnnotation->name);
        if (declaredType && initType) {
            if (!TypeUtils::isAssignable(*initType, *declaredType)) {
                error("Type mismatch in let declaration", stmt.location);
            }
        }
    }

    // Check for empty array literal without type annotation
    if (!initType && !declaredType) {
        // Check if initializer is an empty array
        if (std::holds_alternative<AstPtr<ArrayLiteralExpr>>(stmt.initializer)) {
            const auto& arrExpr = std::get<AstPtr<ArrayLiteralExpr>>(stmt.initializer);
            if (arrExpr && arrExpr->elements.empty()) {
                error("Cannot infer type of empty array literal. "
                      "Provide explicit type annotation, e.g., 'let " + stmt.name +
                      ": Array<int> = []'", stmt.location);
            }
        }
    }

    OptionalType finalType = declaredType ? declaredType : initType;
    Symbol sym(stmt.name, finalType, false);
    if (!symbols_.define(stmt.name, sym)) {
        error("Variable '" + stmt.name + "' already defined", stmt.location);
    }
}

void TypeInference::inferStmt(VarStmt& stmt) {
    OptionalType initType = inferExpression(stmt.initializer);

    OptionalType declaredType;
    if (stmt.typeAnnotation) {
        declaredType = TypeUtils::parseType(stmt.typeAnnotation->name);
        if (declaredType && initType) {
            if (!TypeUtils::isAssignable(*initType, *declaredType)) {
                error("Type mismatch in var declaration", stmt.location);
            }
        }
    }

    // Check for empty array literal without type annotation
    if (!initType && !declaredType) {
        // Check if initializer is an empty array
        if (std::holds_alternative<AstPtr<ArrayLiteralExpr>>(stmt.initializer)) {
            const auto& arrExpr = std::get<AstPtr<ArrayLiteralExpr>>(stmt.initializer);
            if (arrExpr && arrExpr->elements.empty()) {
                error("Cannot infer type of empty array literal. "
                      "Provide explicit type annotation, e.g., 'var " + stmt.name +
                      ": Array<int> = []'", stmt.location);
            }
        }
    }

    OptionalType finalType = declaredType ? declaredType : initType;
    Symbol sym(stmt.name, finalType, true);
    if (!symbols_.define(stmt.name, sym)) {
        error("Variable '" + stmt.name + "' already defined", stmt.location);
    }
}

void TypeInference::inferStmt(FunctionDef& stmt) {
    // Handle generic type parameters
    std::vector<std::string> typeParams;
    for (const auto& param : stmt.genericParams) {
        typeParams.push_back(param.name);
    }

    // Build function signature
    std::string sig = "(";
    bool first = true;
    for (const auto& param : stmt.parameters) {
        if (!first) sig += ", ";
        sig += param.type.name;
        first = false;
    }
    sig += ") -> ";
    bool hasDeclaredReturnType = stmt.returnType.has_value();
    if (stmt.returnType) {
        sig += stmt.returnType->name;
        currentFunctionReturnType_ = TypeUtils::parseType(stmt.returnType->name);
    } else {
        sig += "none";
        currentFunctionReturnType_ = TypeUtils::makeNone();
    }

    Symbol fnSym(stmt.name, Type(sig), false);
    fnSym.genericParams = typeParams;
    if (!symbols_.define(stmt.name, fnSym)) {
        error("Function '" + stmt.name + "' already defined", stmt.location);
    }

    symbols_.pushScope();

    // Add generic type parameters to scope
    for (const auto& typeParam : typeParams) {
        Symbol paramSym(typeParam, Type::generic(typeParam), false);
        symbols_.define(typeParam, paramSym);
    }

    for (const auto& param : stmt.parameters) {
        auto type = TypeUtils::parseType(param.type.name);
        Symbol paramSym(param.name, type, false);
        symbols_.define(param.name, paramSym);
    }

    // Track return statement analysis - save outer state
    bool savedHasReturn = functionHasReturn_;
    bool savedAllPathsReturn = functionAllPathsReturn_;
    functionHasReturn_ = false;
    functionAllPathsReturn_ = false;
    bool hadIncompleteBranchingReturn = false;

    inferBlock(*stmt.body);

    // Check for missing return statement
    if (hasDeclaredReturnType && !TypeUtils::isNone(*currentFunctionReturnType_)) {
        if (!functionHasReturn_) {
            error("Function '" + stmt.name + "' declares return type '" + stmt.returnType->name +
                  "' but has no return statement", stmt.location);
        } else if (!functionAllPathsReturn_ && hadIncompleteBranchingReturn) {
            // Has return but not all paths return (e.g., if without else)
            error("Function '" + stmt.name + "' may exit without returning a value. " +
                  "All code paths must return a value when return type is declared", stmt.location);
        }
    }

    // Restore outer function's return tracking
    functionHasReturn_ = savedHasReturn;
    functionAllPathsReturn_ = savedAllPathsReturn;

    symbols_.popScope();
    currentFunctionReturnType_ = std::nullopt;
}

void TypeInference::inferStmt(ReturnStmt& stmt) {
    if (stmt.value) {
        OptionalType valueType = inferExpression(*stmt.value);
        if (currentFunctionReturnType_ && valueType) {
            if (!TypeUtils::isAssignable(*valueType, *currentFunctionReturnType_)) {
                error("Return type mismatch: expected '" + (*currentFunctionReturnType_).toString() +
                      "', got '" + (*valueType).toString() + "'", stmt.location);
            }
        } else if (currentFunctionReturnType_ && !valueType) {
            // valueType is none/unknown - check if returning none when type expected
            if (!TypeUtils::isNone(*currentFunctionReturnType_)) {
                error("Return type mismatch: expected '" + (*currentFunctionReturnType_).toString() +
                      "', got 'none'", stmt.location);
            }
        }
    } else {
        // Return without value
        if (currentFunctionReturnType_ && !TypeUtils::isNone(*currentFunctionReturnType_)) {
            error("Return statement without value in function returning '" +
                  (*currentFunctionReturnType_).toString() + "'", stmt.location);
        }
    }
    functionHasReturn_ = true;
}

void TypeInference::inferStmt(PrintStmt& stmt) {
    inferExpression(stmt.value);
}

void TypeInference::inferStmt(ExprStmt& stmt) {
    inferExpression(stmt.expression);
}

void TypeInference::inferStmt(BlockStmt& stmt) {
    inferBlock(stmt);
}

void TypeInference::inferStmt(IfStmt& stmt) {
    OptionalType condType = inferExpression(stmt.condition);
    if (condType &&
        !TypeUtils::isPrimitiveOf(*condType, PrimitiveType::Bool) &&
        !TypeUtils::isDynamic(*condType)) {
        error("If condition must be a boolean", stmt.location);
    }

    // Track return analysis for if/else
    bool beforeIfHasReturn = functionHasReturn_;
    bool beforeIfAllPathsReturn = functionAllPathsReturn_;

    symbols_.pushScope();
    inferBlock(*stmt.thenBranch);
    symbols_.popScope();

    bool thenReturns = functionHasReturn_ && !beforeIfHasReturn;
    bool elseReturns = false;

    if (stmt.elseBranch) {
        std::visit([this, &elseReturns](auto& branch) {
            bool beforeElse = functionHasReturn_;
            symbols_.pushScope();
            if constexpr (std::is_same_v<std::decay_t<decltype(branch)>, AstPtr<IfStmt>>) {
                inferStmt(*branch);
                // For elif, check if it returns
                elseReturns = functionHasReturn_ && !beforeElse;
            } else {
                inferBlock(*branch);
                elseReturns = functionHasReturn_ && !beforeElse;
            }
            symbols_.popScope();
        }, *stmt.elseBranch);
    }

    // If both branches return, mark that all paths return
    if (thenReturns && elseReturns) {
        functionAllPathsReturn_ = true;
    } else if (thenReturns && !stmt.elseBranch) {
        // If has return but no else - this is incomplete branching
        // The function doesn't unconditionally return, reset to state before if
        // This allows the function return check to detect missing return
        functionHasReturn_ = beforeIfHasReturn;
        functionAllPathsReturn_ = beforeIfAllPathsReturn;
    }
}

void TypeInference::inferStmt(WhileStmt& stmt) {
    OptionalType condType = inferExpression(stmt.condition);
    if (condType &&
        !TypeUtils::isPrimitiveOf(*condType, PrimitiveType::Bool) &&
        !TypeUtils::isDynamic(*condType)) {
        error("While condition must be a boolean", stmt.location);
    }

    // While loops don't guarantee all paths return (loop may not execute)
    bool beforeLoop = functionHasReturn_;

    symbols_.pushScope();
    inferBlock(*stmt.body);
    symbols_.popScope();

    // Reset return tracking after loop - loop body returns don't mean function returns
    functionHasReturn_ = beforeLoop;
}

void TypeInference::inferStmt(ForStmt& stmt) {
    // Infer the type of the iterable
    OptionalType iterType = inferExpression(stmt.iterable);

    // Create a new scope for the loop
    symbols_.pushScope();

    // Define the loop variable (assume int for now since we mainly support range)
    Symbol loopVar(stmt.variable, TypeUtils::makeInt(), false);
    symbols_.define(stmt.variable, loopVar);

    // Infer types in the loop body
    inferBlock(*stmt.body);

    symbols_.popScope();
}

void TypeInference::inferStmt(BreakStmt&) {
    // Break doesn't need type inference
}

void TypeInference::inferStmt(ContinueStmt&) {
    // Continue doesn't need type inference
}

void TypeInference::inferStmt(AssignStmt& stmt) {
    auto symbol = symbols_.lookup(stmt.name);
    if (!symbol) {
        error("Undefined variable '" + stmt.name + "'", stmt.location);
        return;
    }
    if (!symbol->isMutable) {
        error("Cannot assign to immutable variable '" + stmt.name + "'", stmt.location);
        return;
    }

    OptionalType valueType = inferExpression(stmt.value);
    if (symbol->type && valueType) {
        if (!TypeUtils::isAssignable(*valueType, *symbol->type)) {
            error("Type mismatch in assignment to '" + stmt.name + "'", stmt.location);
        }
    }
}

void TypeInference::inferStmt(IndexAssignStmt& stmt) {
    // Infer type of array expression
    inferExpression(stmt.array);

    // Infer type of index expression
    inferExpression(stmt.index);

    // Infer type of value being assigned
    inferExpression(stmt.value);

    // Array assignment doesn't need additional type checking beyond expression inference
}

void TypeInference::inferStmt(RegionStmt& stmt) {
    // Region creates a new scope for variables
    // All variables defined in the region cannot escape
    symbols_.pushScope();
    inferBlock(*stmt.body);
    symbols_.popScope();
}

void TypeInference::inferStmt(ImportStmt&) {
    // Imports don't add local bindings directly
    // Module contents are resolved at runtime
}

void TypeInference::inferStmt(StructDef& stmt) {
    if (!symbols_.lookup(stmt.name)) {
        Symbol structSym(stmt.name, TypeUtils::makeDynamic(), false);
        symbols_.define(stmt.name, structSym);
    }

    // Type check method bodies
    for (const auto& method : stmt.methods) {
        if (method.body) {
            symbols_.pushScope();
            // Add self parameter
            Symbol selfSym("self", TypeUtils::makeDynamic(), false);
            symbols_.define("self", selfSym);
            for (const auto& param : method.parameters) {
                if (param.name != "self") {
                    Symbol paramSym(param.name, TypeUtils::parseType(param.type.name), false);
                    symbols_.define(param.name, paramSym);
                }
            }
            inferBlock(*method.body);
            symbols_.popScope();
        }
    }
}

void TypeInference::inferStmt(ClassDef& stmt) {
    if (!symbols_.lookup(stmt.name)) {
        Symbol classSym(stmt.name, TypeUtils::makeDynamic(), false);
        symbols_.define(stmt.name, classSym);
    }

    if (stmt.baseClass && *stmt.baseClass == stmt.name) {
        error("Class '" + stmt.name + "' cannot inherit from itself", stmt.location);
    }

    if (stmt.baseClass && !symbols_.lookup(*stmt.baseClass)) {
        error("Unknown base class '" + *stmt.baseClass + "'", stmt.location);
    }

    std::unordered_set<std::string> seenTraits;
    for (const auto& traitName : stmt.implementedTraits) {
        if (!seenTraits.insert(traitName).second) {
            error("Duplicate implemented trait '" + traitName + "' in class '" + stmt.name + "'", stmt.location);
            continue;
        }
        if (!symbols_.lookup(traitName)) {
            error("Unknown trait '" + traitName + "' in class '" + stmt.name + "'", stmt.location);
        }
    }

    for (const auto& method : stmt.methods) {
        if (method.body) {
            symbols_.pushScope();
            Symbol selfSym("self", TypeUtils::makeDynamic(), false);
            symbols_.define("self", selfSym);
            for (const auto& param : method.parameters) {
                if (param.name != "self") {
                    Symbol paramSym(param.name, TypeUtils::parseType(param.type.name), false);
                    symbols_.define(param.name, paramSym);
                }
            }
            inferBlock(*method.body);
            symbols_.popScope();
        }
    }
}

void TypeInference::inferStmt(TraitDef& stmt) {
    if (!symbols_.lookup(stmt.name)) {
        Symbol traitSym(stmt.name, TypeUtils::makeDynamic(), false);
        symbols_.define(stmt.name, traitSym);
    }
}

void TypeInference::inferStmt(ImplBlock& stmt) {
    if (!symbols_.lookup(stmt.targetType)) {
        error("Unknown impl target type '" + stmt.targetType + "'", stmt.location);
    }
    if (stmt.traitName && !symbols_.lookup(*stmt.traitName)) {
        error("Unknown trait '" + *stmt.traitName + "' in impl block", stmt.location);
    }

    // Type check impl methods
    for (const auto& method : stmt.methods) {
        if (method.body) {
            symbols_.pushScope();
            Symbol selfSym("self", TypeUtils::makeDynamic(), false);
            symbols_.define("self", selfSym);
            for (const auto& param : method.parameters) {
                if (param.name != "self") {
                    Symbol paramSym(param.name, TypeUtils::parseType(param.type.name), false);
                    symbols_.define(param.name, paramSym);
                }
            }
            inferBlock(*method.body);
            symbols_.popScope();
        }
    }
}

void TypeInference::inferBlock(BlockStmt& block) {
    for (auto& stmt : block.statements) {
        inferStatement(stmt);
    }
}

OptionalType TypeInference::inferExpression(Expr& expr) {
    return std::visit([this](auto& e) -> OptionalType {
        return inferExpr(*e);
    }, expr);
}

OptionalType TypeInference::inferExpr(IntLiteralExpr&) { return TypeUtils::makeInt(); }
OptionalType TypeInference::inferExpr(FloatLiteralExpr&) { return TypeUtils::makeFloat(); }
OptionalType TypeInference::inferExpr(BoolLiteralExpr&) { return TypeUtils::makeBool(); }
OptionalType TypeInference::inferExpr(StringLiteralExpr&) { return TypeUtils::makeString(); }
OptionalType TypeInference::inferExpr(NoneLiteralExpr&) { return TypeUtils::makeNone(); }

OptionalType TypeInference::inferExpr(IdentifierExpr& expr) {
    auto symbol = symbols_.lookup(expr.name);
    if (!symbol) {
        // Check if this is a built-in function (not in symbol table but registered at runtime)
        static const std::unordered_set<std::string> builtinFunctions = {
            // Type conversion
            "to_int", "to_float", "str", "to_string", "to_bool",
            // Command-line args
            "args", "arg_count", "arg",
            // Math
            "abs", "min", "max", "clamp", "sin", "cos", "tan", "asin", "acos", "atan", "atan2",
            "radians", "degrees", "exp", "log", "log10", "log2", "pow", "sqrt", "cbrt", "hypot",
            "floor", "ceil", "round", "trunc", "sign", "fmod", "isnan", "isinf", "isfinite",
            "PI", "E",
            // String
            "len", "concat", "repeat", "char_at", "upper", "lower", "capitalize", "title",
            "swapcase", "trim", "ltrim", "rtrim", "contains", "startswith", "endswith",
            "find", "rfind", "count", "replace", "substr", "split", "reverse", "lpad", "rpad",
            "isdigit", "isalpha", "isalnum", "isspace", "islower", "isupper", "ord", "chr",
            // Input
            "input",
            // Range
            "range",
            // Array
            "array", "array_of", "array_get", "array_set", "array_get_or", "array_push",
            "array_pop", "array_first", "array_last", "array_insert", "array_remove",
            "array_push_inplace", "array_len", "array_empty", "array_contains", "array_find",
            "array_slice", "array_concat", "array_reverse", "array_join",
            // Map
            "map", "map_from", "map_get", "map_get_or", "map_set", "map_has", "map_len",
            "map_empty", "map_keys", "map_values", "map_entries", "map_remove", "map_clear",
            "map_merge",
            // Channel/Concurrency
            "channel", "channel_buffered", "message", "channel_send", "channel_recv",
            "channel_close", "channel_is_closed", "sleep", "sleep_ms",
            "spawn", "await", "all", "race",
            // File I/O
            "read_file", "write_file", "read_lines", "write_lines", "append_file",
            "copy_file", "move_file", "delete_file",
            // Filesystem
            "file_exists", "is_dir", "is_file", "list_dir", "mkdir", "mkdir_all",
            "remove_dir", "rename", "copy_dir", "get_cwd", "set_cwd", "absolute_path",
            "relative_path", "parent_path", "file_name", "extension", "file_size",
            "last_modified", "is_absolute", "is_symlink", "read_symlink", "create_symlink",
            "hard_link", "set_permissions", "get_permissions", "is_readable", "is_writable",
            "is_executable", "temp_dir", "temp_file",
            // Current FS/CLI names used by examples/runtime
            "current_dir", "change_dir", "join_path", "get_filename", "get_extension",
            "get_stem", "get_parent", "create_dir", "delete_dir", "delete_dir_recursive",
            "rename_path",
            // CLI
            "cli_parse", "cli_add_argument", "cli_get", "cli_has", "cli_help",
            "cli_args", "parse_flags", "has_opt", "get_opt", "generate_help", "cli_exit",
            // Async HTTP
            "http_get", "http_post", "http_put", "http_delete", "http_request",
            // Async helpers
            "async_sleep", "async_resolved", "async_await", "async_all", "async_race", "is_future",
            // Grid
            "Grid.new", "grid_new", "Grid.from_array", "grid_from_array", "grid_get",
            "grid_set", "grid_width", "grid_height", "grid_size", "grid_fill", "grid_copy",
            "grid_row", "grid_col", "grid_to_array", "grid_empty", "grid_count",
            // Print
            "print",
            // Error handling
            "error", "panic",
            // Type
            "type"
        };

        if (builtinFunctions.count(expr.name) > 0) {
            // Built-in function - return dynamic type
            return TypeUtils::makeDynamic();
        }

        error("Undefined variable '" + expr.name + "'", expr.location);
        return TypeUtils::makeDynamic();
    }
    return symbol->type;
}

OptionalType TypeInference::inferExpr(ArrayLiteralExpr& expr) {
    // Empty array has no type information - cannot infer element type
    if (expr.elements.empty()) {
        // Return nullopt to indicate unknown type
        // This will trigger an error if not resolved by context (e.g., type annotation)
        return std::nullopt;
    }

    // Infer element types and find common element type
    OptionalType commonElemType;
    for (auto& elem : expr.elements) {
        OptionalType elemType = inferExpression(elem);
        if (elemType) {
            if (!commonElemType) {
                commonElemType = elemType;
            } else if (!TypeUtils::isSame(*commonElemType, *elemType)) {
                // Promote to dynamic if types differ
                commonElemType = TypeUtils::makeDynamic();
            }
        }
    }
    // Return array type with inferred element type
    if (commonElemType) {
        return TypeUtils::arrayType(*commonElemType);
    }
    return TypeUtils::arrayType(TypeUtils::makeDynamic());
}

OptionalType TypeInference::inferExpr(MapLiteralExpr& expr) {
    // Infer key and value types, find common value type
    OptionalType commonValueType;
    for (auto& [key, value] : expr.entries) {
        inferExpression(key);  // Keys should be strings
        OptionalType valType = inferExpression(value);
        if (valType) {
            if (!commonValueType) {
                commonValueType = valType;
            } else if (!TypeUtils::isSame(*commonValueType, *valType)) {
                // Promote to dynamic if types differ
                commonValueType = TypeUtils::makeDynamic();
            }
        }
    }
    // Return map type with inferred value type (keys are always string)
    if (commonValueType) {
        return TypeUtils::mapType(TypeUtils::makeString(), *commonValueType);
    }
    return TypeUtils::mapType(TypeUtils::makeString(), TypeUtils::makeDynamic());
}

OptionalType TypeInference::inferExpr(IndexExpr& expr) {
    OptionalType objType = inferExpression(expr.object);
    inferExpression(expr.index);

    // If object is an array, return element type
    if (objType && TypeUtils::isArray(*objType)) {
        return TypeUtils::elementType(*objType);
    }
    // If object is a map, return value type
    if (objType && TypeUtils::isMap(*objType)) {
        return TypeUtils::valueType(*objType);
    }
    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(MatchExpr& expr) {
    OptionalType matchedType = inferExpression(expr.value);
    OptionalType resultType;

    for (auto& matchCase : expr.cases) {
        symbols_.pushScope();

        inferMatchPattern(matchCase.pattern, matchedType);

        if (matchCase.guard) {
            OptionalType guardType = inferExpression(*matchCase.guard);
            if (guardType &&
                !TypeUtils::isPrimitiveOf(*guardType, PrimitiveType::Bool) &&
                !TypeUtils::isDynamic(*guardType)) {
                error("Match guard must be a boolean", matchCase.location);
            }
        }

        OptionalType bodyType = inferExpression(matchCase.body);
        if (!resultType) {
            resultType = bodyType;
        }

        symbols_.popScope();
    }

    return resultType ? resultType : TypeUtils::makeDynamic();
}

void TypeInference::inferMatchPattern(Expr& pattern, const OptionalType& matchedType) {
    if (auto* identifier = std::get_if<AstPtr<IdentifierExpr>>(&pattern)) {
        const std::string& name = (*identifier)->name;
        if (name == "_") {
            return; // wildcard
        }

        // Variable binding pattern: bind matched value type in case scope
        Symbol binding(name, matchedType ? matchedType : TypeUtils::makeDynamic(), false);
        symbols_.define(name, binding);
        return;
    }

    if (auto* arrayPattern = std::get_if<AstPtr<ArrayLiteralExpr>>(&pattern)) {
        OptionalType elemType = inferMatchPatternElementType(matchedType);
        for (auto& elem : (*arrayPattern)->elements) {
            inferMatchPattern(elem, elemType);
        }
        return;
    }

    if (auto* mapPattern = std::get_if<AstPtr<MapLiteralExpr>>(&pattern)) {
        OptionalType valueType;
        if (matchedType && TypeUtils::isMap(*matchedType)) {
            valueType = TypeUtils::valueType(*matchedType);
        }

        for (auto& [keyExpr, valuePattern] : (*mapPattern)->entries) {
            inferExpression(keyExpr);
            inferMatchPattern(valuePattern, valueType ? valueType : TypeUtils::makeDynamic());
        }
        return;
    }

    // Literal/expression pattern
    inferExpression(pattern);
}

OptionalType TypeInference::inferMatchPatternElementType(const OptionalType& matchedType) {
    if (!matchedType) {
        return TypeUtils::makeDynamic();
    }
    if (TypeUtils::isArray(*matchedType)) {
        return TypeUtils::elementType(*matchedType);
    }
    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(AwaitExpr& expr) {
    // Await returns the inner type of the future
    inferExpression(expr.operand);
    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(SpawnExpr& expr) {
    inferExpression(expr.callee);
    for (auto& arg : expr.arguments) {
        inferExpression(arg);
    }
    // Spawn returns a future type
    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(FieldAccessExpr& expr) {
    inferExpression(expr.object);
    // Field access returns dynamic type for now
    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(NewExpr& expr) {
    for (auto& arg : expr.arguments) {
        inferExpression(arg);
    }
    // New returns instance of the type
    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(SelfExpr&) {
    // Self refers to current instance
    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(BinaryExpr& expr) {
    OptionalType leftType = inferExpression(expr.left);
    OptionalType rightType = inferExpression(expr.right);

    switch (expr.op) {
        case BinaryOp::Add:
        case BinaryOp::Sub:
        case BinaryOp::Mul:
        case BinaryOp::Div:
        case BinaryOp::Mod:
            if (leftType && rightType) {
                if (TypeUtils::isPrimitiveOf(*leftType, PrimitiveType::Float) ||
                    TypeUtils::isPrimitiveOf(*rightType, PrimitiveType::Float)) {
                    return TypeUtils::makeFloat();
                }
                if (TypeUtils::isNumeric(*leftType) && TypeUtils::isNumeric(*rightType)) {
                    return TypeUtils::makeInt();
                }
                if (expr.op == BinaryOp::Add &&
                    TypeUtils::isPrimitiveOf(*leftType, PrimitiveType::String) &&
                    TypeUtils::isPrimitiveOf(*rightType, PrimitiveType::String)) {
                    return TypeUtils::makeString();
                }
            }
            return TypeUtils::makeDynamic();

        case BinaryOp::Eq:
        case BinaryOp::NotEq:
        case BinaryOp::Lt:
        case BinaryOp::LtEq:
        case BinaryOp::Gt:
        case BinaryOp::GtEq:
            return TypeUtils::makeBool();

        case BinaryOp::And:
        case BinaryOp::Or:
            return TypeUtils::makeBool();
    }
    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(UnaryExpr& expr) {
    OptionalType operandType = inferExpression(expr.operand);

    switch (expr.op) {
        case UnaryOp::Neg:
            if (operandType && !TypeUtils::isNumeric(*operandType)) {
                error("Negation requires numeric type", expr.location);
            }
            return operandType;
        case UnaryOp::Not:
            return TypeUtils::makeBool();
    }
    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(CallExpr& expr) {
    // Get callee type
    OptionalType calleeType = inferExpression(expr.callee);

    // Collect argument types
    std::vector<Type> argTypes;
    for (auto& arg : expr.arguments) {
        OptionalType argType = inferExpression(arg);
        if (argType) {
            argTypes.push_back(*argType);
        } else {
            argTypes.push_back(TypeUtils::makeDynamic());
        }
    }

    // If callee is an identifier, try to look up the function
    if (auto* identExpr = std::get_if<AstPtr<IdentifierExpr>>(&expr.callee)) {
        const std::string& funcName = (*identExpr)->name;
        auto funcSym = symbols_.lookup(funcName);

        // Check if this is a built-in function (not in symbol table but registered at runtime)
        // These are known built-in functions that should not trigger "undefined variable" errors
        static const std::unordered_set<std::string> builtinFunctions = {
            // Type conversion
            "to_int", "to_float", "str", "to_string", "to_bool",
            // Command-line args
            "args", "arg_count", "arg",
            // Math
            "abs", "min", "max", "clamp", "sin", "cos", "tan", "asin", "acos", "atan", "atan2",
            "radians", "degrees", "exp", "log", "log10", "log2", "pow", "sqrt", "cbrt", "hypot",
            "floor", "ceil", "round", "trunc", "sign", "fmod", "isnan", "isinf", "isfinite",
            "PI", "E",
            // String
            "len", "concat", "repeat", "char_at", "upper", "lower", "capitalize", "title",
            "swapcase", "trim", "ltrim", "rtrim", "contains", "startswith", "endswith",
            "find", "rfind", "count", "replace", "substr", "split", "reverse", "lpad", "rpad",
            "isdigit", "isalpha", "isalnum", "isspace", "islower", "isupper", "ord", "chr",
            // Input
            "input",
            // Range
            "range",
            // Array
            "array", "array_of", "array_get", "array_set", "array_get_or", "array_push",
            "array_pop", "array_first", "array_last", "array_insert", "array_remove",
            "array_push_inplace", "array_len", "array_empty", "array_contains", "array_find",
            "array_slice", "array_concat", "array_reverse", "array_join",
            // Map
            "map", "map_from", "map_get", "map_get_or", "map_set", "map_has", "map_len",
            "map_empty", "map_keys", "map_values", "map_entries", "map_remove", "map_clear",
            "map_merge",
            // Channel/Concurrency
            "channel", "channel_buffered", "message", "channel_send", "channel_recv",
            "channel_close", "channel_is_closed", "sleep", "sleep_ms",
            "spawn", "await", "all", "race",
            // File I/O
            "read_file", "write_file", "read_lines", "write_lines", "append_file",
            "copy_file", "move_file", "delete_file",
            // Filesystem
            "file_exists", "is_dir", "is_file", "list_dir", "mkdir", "mkdir_all",
            "remove_dir", "rename", "copy_dir", "get_cwd", "set_cwd", "absolute_path",
            "relative_path", "parent_path", "file_name", "extension", "file_size",
            "last_modified", "is_absolute", "is_symlink", "read_symlink", "create_symlink",
            "hard_link", "set_permissions", "get_permissions", "is_readable", "is_writable",
            "is_executable", "temp_dir", "temp_file",
            // Current FS/CLI names used by examples/runtime
            "current_dir", "change_dir", "join_path", "get_filename", "get_extension",
            "get_stem", "get_parent", "create_dir", "delete_dir", "delete_dir_recursive",
            "rename_path",
            // CLI
            "cli_parse", "cli_add_argument", "cli_get", "cli_has", "cli_help",
            "cli_args", "parse_flags", "has_opt", "get_opt", "generate_help", "cli_exit",
            // Async HTTP
            "http_get", "http_post", "http_put", "http_delete", "http_request",
            // Async helpers
            "async_sleep", "async_resolved", "async_await", "async_all", "async_race", "is_future",
            // Grid
            "Grid.new", "grid_new", "Grid.from_array", "grid_from_array", "grid_get",
            "grid_set", "grid_width", "grid_height", "grid_size", "grid_fill", "grid_copy",
            "grid_row", "grid_col", "grid_to_array", "grid_empty", "grid_count",
            // Print
            "print",
            // Error handling
            "error", "panic",
            // Type
            "type"
        };

        if (builtinFunctions.count(funcName) > 0) {
            // Built-in function - return dynamic type (builtins are type-checked at runtime)
            return TypeUtils::makeDynamic();
        }

        if (funcSym && !funcSym->genericParams.empty()) {
            // This is a generic function - try to infer type arguments
            // For now, use dynamic typing for generic calls
            // but validate that the argument count matches
            return TypeUtils::makeDynamic();
        }

        // Check if we can infer the return type from the function symbol
        if (funcSym && funcSym->type && funcSym->type->isFunction()) {
            // Parse return type from signature if possible
            const std::string& sig = funcSym->type->signature;
            constexpr size_t kArrowLength = 2;  // Length of "->"
            auto arrowPos = sig.find("->");
            if (arrowPos != std::string::npos) {
                std::string retTypeName = sig.substr(arrowPos + kArrowLength);
                // Trim leading whitespace efficiently using find_first_not_of
                auto firstNonSpace = retTypeName.find_first_not_of(' ');
                if (firstNonSpace != std::string::npos && firstNonSpace > 0) {
                    retTypeName = retTypeName.substr(firstNonSpace);
                }
                return TypeUtils::parseType(retTypeName);
            }
        }
    }

    return TypeUtils::makeDynamic();
}

OptionalType TypeInference::inferExpr(GroupExpr& expr) {
    return inferExpression(expr.inner);
}

void TypeInference::error(const std::string& message, const SourceLocation& loc) {
    errors_.emplace_back(ErrorSeverity::Error, ErrorCategory::Semantic, message, loc);
}

} // namespace astra
