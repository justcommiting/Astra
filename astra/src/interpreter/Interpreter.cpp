/**
 * Interpreter.cpp - AST interpreter implementation for Astra
 * 
 * Walks the AST and executes statements using tree-walking interpretation.
 * Includes built-in standard library functions for math, string, array, and concurrency operations.
 */

#include "interpreter/Interpreter.hpp"
#include "debug/DebugLogger.hpp"
#include "stdlib/Math.hpp"
#include "stdlib/String.hpp"
#include "stdlib/Array.hpp"
#include "stdlib/Map.hpp"
#include "stdlib/Channel.hpp"
#include "stdlib/IO.hpp"
#include "stdlib/FS.hpp"
#include "stdlib/CLI.hpp"
#include "stdlib/AsyncHTTP.hpp"
#include "stdlib/Grid.hpp"
#include "runtime/AsyncRuntime.hpp"
#include "lexer/Lexer.hpp"
#include "parser/Parser.hpp"
#include <iostream>
#include <cmath>
#include <fstream>
#include <sstream>
#include <filesystem>

namespace astra {

namespace {

template<typename T>
class ScopedState {
public:
    ScopedState(T& slot, T value)
        : slot_(slot), previous_(slot) {
        slot_ = value;
    }

    ~ScopedState() {
        slot_ = previous_;
    }

    ScopedState(const ScopedState&) = delete;
    ScopedState& operator=(const ScopedState&) = delete;

private:
    T& slot_;
    T previous_;
};

class LoopDepthGuard {
public:
    explicit LoopDepthGuard(size_t& loopDepth)
        : loopDepth_(loopDepth) {
        ++loopDepth_;
    }

    ~LoopDepthGuard() {
        --loopDepth_;
    }

    LoopDepthGuard(const LoopDepthGuard&) = delete;
    LoopDepthGuard& operator=(const LoopDepthGuard&) = delete;

private:
    size_t& loopDepth_;
};

} // namespace

/**
 * Helper for std::visit with multiple lambdas.
 */
template<class... Ts>
struct overloaded : Ts... { using Ts::operator()...; };
template<class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

Interpreter::Interpreter()
    : globalEnv_(std::make_shared<Environment>())
    , currentEnv_(globalEnv_)
{
    initBuiltins();
}

Value Interpreter::execute(const Program& program) {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Interpreter, 
              "Starting program execution with " << program.statements.size() << " statements");
    
    Value lastValue = Value::none();
    
    for (const auto& stmt : program.statements) {
        // Check if this is an expression statement to capture its value
        if (std::holds_alternative<AstPtr<ExprStmt>>(stmt)) {
            const auto& exprStmt = std::get<AstPtr<ExprStmt>>(stmt);
            lastValue = evaluate(exprStmt->expression);
        } else {
            executeStatement(stmt);
        }
    }
    
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Interpreter, "Program execution completed");
    return lastValue;
}

void Interpreter::executeStatement(const Stmt& stmt) {
    std::visit(overloaded{
    [&](const AstPtr<LetStmt>& s) { visit(*s); },
    [&](const AstPtr<VarStmt>& s) { visit(*s); },
    [&](const AstPtr<AssignStmt>& s) { visit(*s); },
    [&](const AstPtr<IndexAssignStmt>& s) { visit(*s); },
    [&](const AstPtr<ReturnStmt>& s) { visit(*s); },
    [&](const AstPtr<PrintStmt>& s) { visit(*s); },
    [&](const AstPtr<ExprStmt>& s) { visit(*s); },
    [&](const AstPtr<BlockStmt>& s) { visit(*s); },
    [&](const AstPtr<IfStmt>& s) { visit(*s); },
    [&](const AstPtr<WhileStmt>& s) { visit(*s); },
    [&](const AstPtr<ForStmt>& s) { visit(*s); },
    [&](const AstPtr<BreakStmt>& s) { visit(*s); },
    [&](const AstPtr<ContinueStmt>& s) { visit(*s); },
    [&](const AstPtr<FunctionDef>& s) { visit(*s); },
    [&](const AstPtr<RegionStmt>& s) { visit(*s); },
    [&](const AstPtr<ImportStmt>& s) { visit(*s); },
    [&](const AstPtr<StructDef>& s) { visit(*s); },
    [&](const AstPtr<ClassDef>& s) { visit(*s); },
    [&](const AstPtr<TraitDef>& s) { visit(*s); },
    [&](const AstPtr<ImplBlock>& s) { visit(*s); }
}, stmt);

}

Value Interpreter::evaluate(const Expr& expr) {
    return std::visit([this](const auto& e) -> Value {
        return this->visit(*e);
    }, expr);
}

// Statement visitors

void Interpreter::visit(const LetStmt& stmt) {
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Interpreter, 
              "Declaring immutable variable: " << stmt.name);
    
    Value value = evaluate(stmt.initializer);
    
    DEBUG_LOG(DebugLevel::Trace, DebugCategory::Interpreter, 
              "Variable " << stmt.name << " = " << value.toString());
    
    // let declarations are immutable
    currentEnv_->define(stmt.name, value, false);
}

void Interpreter::visit(const VarStmt& stmt) {
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Interpreter, 
              "Declaring mutable variable: " << stmt.name);
    
    Value value = evaluate(stmt.initializer);
    
    DEBUG_LOG(DebugLevel::Trace, DebugCategory::Interpreter, 
              "Variable " << stmt.name << " = " << value.toString());
    
    // var declarations are mutable
    currentEnv_->define(stmt.name, value, true);
}

void Interpreter::visit(const AssignStmt& stmt) {
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Interpreter,
              "Assigning to variable: " << stmt.name);

    Value value = evaluate(stmt.value);

    DEBUG_LOG(DebugLevel::Trace, DebugCategory::Interpreter,
              "Variable " << stmt.name << " := " << value.toString());

    currentEnv_->assign(stmt.name, value);
}

void Interpreter::visit(const IndexAssignStmt& stmt) {
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Interpreter,
              "Index assignment");

    // Evaluate the array/map expression
    Value arrayValue = evaluate(stmt.array);

    // Evaluate the index expression
    Value indexValue = evaluate(stmt.index);

    // Evaluate the value to assign
    Value value = evaluate(stmt.value);

    DEBUG_LOG(DebugLevel::Trace, DebugCategory::Interpreter,
              "Array index assignment: array[" << indexValue.toString() << "] = " << value.toString());

    // Perform the index assignment based on the type
    if (arrayValue.type() == Value::Type::Array) {
        // Convert float index to int if needed (common in arithmetic like y * width + x)
        int64_t index;
        if (indexValue.type() == Value::Type::Int) {
            index = indexValue.asInt();
        } else if (indexValue.type() == Value::Type::Float) {
            index = static_cast<int64_t>(indexValue.asFloat());
        } else {
            RuntimeError err("array index must be an integer, got " + indexValue.toString(),
                             stmt.location.filename, stmt.location.line, stmt.location.column);
            err.withErrorType("TypeMismatch");
            throw err;
        }
        auto& arr = arrayValue.arrayObject()->mutableElements();

        // Bounds checking for array assignment
#ifdef ASTRA_BOUNDS_CHECKING
        if (index < 0 || index >= static_cast<int64_t>(arr.size())) {
            RuntimeError err("index " + std::to_string(index) + " out of bounds (length: " +
                             std::to_string(arr.size()) + ")",
                             stmt.location.filename, stmt.location.line, stmt.location.column);
            err.withErrorType("IndexOutOfBounds");
            throw err;
        }
#endif

        arr[index] = value;
    } else if (arrayValue.type() == Value::Type::Map) {
        auto& map = arrayValue.mapObject()->mutableEntries();
        map[indexValue.toString()] = value;
    } else {
        RuntimeError err("Cannot index into value of type " + arrayValue.toString(),
                         stmt.location.filename, stmt.location.line, stmt.location.column);
        err.withErrorType("InvalidIndex");
        throw err;
    }
}

void Interpreter::visit(const ReturnStmt& stmt) {
    Value value;
    if (stmt.value) {
        value = evaluate(*stmt.value);
    }
    throw ReturnValue(std::move(value));
}

void Interpreter::visit(const PrintStmt& stmt) {
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Interpreter, "Executing print statement");
    
    Value value = evaluate(stmt.value);
    
    DEBUG_LOG(DebugLevel::Trace, DebugCategory::Interpreter, 
              "Printing value: " << value.toString());
    
    std::cout << value.toString() << std::endl;
}

void Interpreter::visit(const ExprStmt& stmt) {
    evaluate(stmt.expression);
}

void Interpreter::visit(const BlockStmt& stmt) {
    auto blockEnv = std::make_shared<Environment>(currentEnv_);
    ScopedState<std::shared_ptr<Environment>> envScope(currentEnv_, blockEnv);
    
    for (const auto& s : stmt.statements) {
        executeStatement(s);
    }
}

void Interpreter::visit(const IfStmt& stmt) {
    Value condition = evaluate(stmt.condition);
    
    if (condition.toBool()) {
        visit(*stmt.thenBranch);
    } else if (stmt.elseBranch) {
        std::visit([this](const auto& branch) {
            this->visit(*branch);
        }, *stmt.elseBranch);
    }
}

void Interpreter::visit(const WhileStmt& stmt) {
    LoopDepthGuard loopDepthGuard(loopDepth_);

    while (evaluate(stmt.condition).toBool()) {
        try {
            visit(*stmt.body);
        } catch (const ContinueSignal&) {
            continue;
        } catch (const BreakSignal&) {
            break;
        }
    }
}

void Interpreter::visit(const ForStmt& stmt) {
    // Evaluate the iterable expression
    Value iterable = evaluate(stmt.iterable);
    
    // Create a new environment for the loop
    auto loopEnv = std::make_shared<Environment>(currentEnv_);
    ScopedState<std::shared_ptr<Environment>> envScope(currentEnv_, loopEnv);
    LoopDepthGuard loopDepthGuard(loopDepth_);
    
    // Check if this is a range object (array with exactly 2 or 3 elements: [start, end] or [start, end, step])
    if (iterable.isArray()) {
        const auto& arr = iterable.asArray();
        if ((arr.size() == 2 || arr.size() == 3) && arr[0].isInt() && arr[1].isInt()) {
            // It's a range: [start, end] or [start, end, step]
            int64_t start = arr[0].asInt();
            int64_t end = arr[1].asInt();
            int64_t step = arr.size() >= 3 && arr[2].isInt() ? arr[2].asInt() : 1;

            if (step == 0) {
                throw RuntimeError("range step cannot be zero");
            }

            for (int64_t i = start; (step > 0) ? (i < end) : (i > end); i += step) {
                // Loop variable is immutable (cannot be reassigned within the loop body)
                currentEnv_->define(stmt.variable, Value(i), false);
                try {
                    visit(*stmt.body);
                } catch (const ContinueSignal&) {
                    continue;
                } catch (const BreakSignal&) {
                    break;
                }
            }
        } else {
            // It's a regular array, iterate over elements
            for (const auto& element : arr) {
                // Loop variable is immutable (cannot be reassigned within the loop body)
                currentEnv_->define(stmt.variable, element, false);
                try {
                    visit(*stmt.body);
                } catch (const ContinueSignal&) {
                    continue;
                } catch (const BreakSignal&) {
                    break;
                }
            }
        }
    } else if (iterable.isString()) {
        // Iterate over string characters
        const std::string& str = iterable.asString();
        for (size_t i = 0; i < str.length(); ++i) {
            // Loop variable is immutable (cannot be reassigned within the loop body)
            currentEnv_->define(stmt.variable, Value(std::string(1, str[i])), false);
            try {
                visit(*stmt.body);
            } catch (const ContinueSignal&) {
                continue;
            } catch (const BreakSignal&) {
                break;
            }
        }
    } else if (iterable.isInt()) {
        // Special case: for i in 10 means for i in range(0, 10)
        int64_t end = iterable.asInt();
        for (int64_t i = 0; i < end; ++i) {
            // Loop variable is immutable (cannot be reassigned within the loop body)
            currentEnv_->define(stmt.variable, Value(i), false);
            try {
                visit(*stmt.body);
            } catch (const ContinueSignal&) {
                continue;
            } catch (const BreakSignal&) {
                break;
            }
        }
    } else {
        throw RuntimeError("Cannot iterate over " + iterable.toString());
    }
}

void Interpreter::visit(const BreakStmt&) {
    if (loopDepth_ == 0) {
        throw RuntimeError("'break' used outside of loop");
    }
    throw BreakSignal();
}

void Interpreter::visit(const ContinueStmt&) {
    if (loopDepth_ == 0) {
        throw RuntimeError("'continue' used outside of loop");
    }
    throw ContinueSignal();
}

void Interpreter::visit(const FunctionDef& stmt) {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Interpreter, 
              "Defining function: " << stmt.name << " with " << stmt.parameters.size() << " parameters");
    
    // Store a pointer to the function definition for later calling
    functions_[stmt.name] = &stmt;
    
    // Create a callable function object that calls back into the interpreter
    auto funcObj = ArcPtr<FunctionObject>(new FunctionObject(
        [this, &stmt](const std::vector<Value>& args) -> Value {
            return this->callAstraFunction(stmt, args);
        },
        stmt.name
    ));
    
    // Function names are immutable
    currentEnv_->define(stmt.name, Value(funcObj), false);
}

Value Interpreter::callAstraFunction(const FunctionDef& func, const std::vector<Value>& args) {
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Interpreter, 
              "Calling function: " << func.name << " with " << args.size() << " arguments");
    
    // Create a new environment for the function call
    auto funcEnv = std::make_shared<Environment>(globalEnv_);
    ScopedState<std::shared_ptr<Environment>> envScope(currentEnv_, funcEnv);
    
    // Bind parameters to arguments (parameters are immutable by default)
    for (size_t i = 0; i < func.parameters.size() && i < args.size(); ++i) {
        DEBUG_LOG(DebugLevel::Trace, DebugCategory::Interpreter, 
                  "  Parameter " << func.parameters[i].name << " = " << args[i].toString());
        funcEnv->define(func.parameters[i].name, args[i], false);
    }
    
    // Execute the function body
    Value result;
    try {
        visit(*func.body);
    } catch (const ReturnValue& rv) {
        result = rv.value;
        DEBUG_LOG(DebugLevel::Trace, DebugCategory::Interpreter, 
                  "Function " << func.name << " returned: " << result.toString());
    }
    
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Interpreter, 
              "Function " << func.name << " completed");
    
    return result;
}

void Interpreter::visit(const RegionStmt& stmt) {
    // Region creates a scoped block for stack allocation
    // All variables defined in this region are automatically freed when it ends
    // For the interpreter, this is the same as a regular block
    // The main difference would be in LLVM lowering where region-aware allocation is used
    
    auto regionEnv = std::make_shared<Environment>(currentEnv_);
    ScopedState<std::shared_ptr<Environment>> envScope(currentEnv_, regionEnv);
    
    // Execute the region body
    for (const auto& s : stmt.body->statements) {
        executeStatement(s);
    }
    
}

// Expression visitors

Value Interpreter::visit(const IntLiteralExpr& expr) {
    return Value(expr.value);
}

Value Interpreter::visit(const FloatLiteralExpr& expr) {
    return Value(expr.value);
}

Value Interpreter::visit(const BoolLiteralExpr& expr) {
    return Value(expr.value);
}

Value Interpreter::visit(const StringLiteralExpr& expr) {
    return Value(expr.value);
}

Value Interpreter::visit(const NoneLiteralExpr&) {
    return Value();
}

Value Interpreter::visit(const IdentifierExpr& expr) {
    return currentEnv_->get(expr.name);
}

Value Interpreter::visit(const BinaryExpr& expr) {
    Value left = evaluate(expr.left);
    Value right = evaluate(expr.right);
    return applyBinaryOp(expr.op, left, right, expr.location);
}

Value Interpreter::visit(const UnaryExpr& expr) {
    Value operand = evaluate(expr.operand);
    
    switch (expr.op) {
        case UnaryOp::Neg:
            if (operand.isInt()) {
                return Value(-operand.asInt());
            }
            return Value(-operand.toNumber());
        case UnaryOp::Not:
            return Value(!operand.toBool());
    }
    
    return Value();
}

Value Interpreter::visit(const CallExpr& expr) {
    // First, check if this is a direct call to a built-in function
    if (auto* identifier = std::get_if<AstPtr<IdentifierExpr>>(&expr.callee)) {
        const std::string& name = (*identifier)->name;
        
        // Check if it's a built-in function
        if (hasBuiltin(name)) {
            DEBUG_LOG(DebugLevel::Trace, DebugCategory::Interpreter, 
                      "Calling builtin function: " << name << " with " << expr.arguments.size() << " args");
            
            std::vector<Value> args;
            for (const auto& arg : expr.arguments) {
                args.push_back(evaluate(arg));
            }
            Value result = callBuiltin(name, args);
            
            DEBUG_LOG(DebugLevel::Trace, DebugCategory::Interpreter, 
                      "Builtin " << name << " returned: " << result.toString());
            
            return result;
        }
    }
    
    Value callee = evaluate(expr.callee);
    
    if (callee.isFunction()) {
        std::vector<Value> args;
        for (const auto& arg : expr.arguments) {
            args.push_back(evaluate(arg));
        }
        return callee.functionObject()->call(args);
    }
    
    RuntimeError err("Can only call functions, got " + callee.toString(),
                     expr.location.filename, expr.location.line, expr.location.column);
    err.withErrorType("CallOnNonFunction");
    throw err;
}

Value Interpreter::visit(const GroupExpr& expr) {
    return evaluate(expr.inner);
}

Value Interpreter::visit(const ArrayLiteralExpr& expr) {
    std::vector<Value> elements;
    for (const auto& elem : expr.elements) {
        elements.push_back(evaluate(elem));
    }
    return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
}

Value Interpreter::visit(const MapLiteralExpr& expr) {
    auto mapObj = ArcPtr<MapObject>(new MapObject());
    
    for (const auto& [keyExpr, valueExpr] : expr.entries) {
        Value key = evaluate(keyExpr);
        Value value = evaluate(valueExpr);
        mapObj->set(key.toString(), value);
    }
    
    return Value(mapObj);
}

Value Interpreter::visit(const IndexExpr& expr) {
    Value object = evaluate(expr.object);
    Value index = evaluate(expr.index);

    if (object.isArray()) {
        const auto& elements = object.asArray();
        int64_t idx = index.isInt() ? index.asInt() : static_cast<int64_t>(index.toNumber());
        int64_t originalIdx = idx;  // Keep original for error message

        // Handle negative indices (from end of array)
        if (idx < 0) {
            idx = static_cast<int64_t>(elements.size()) + idx;
        }

        // Bounds checking - enabled in debug mode by default
#ifdef ASTRA_BOUNDS_CHECKING
        if (idx < 0 || static_cast<size_t>(idx) >= elements.size()) {
            RuntimeError err("index " + std::to_string(originalIdx) + " out of bounds (length: " +
                             std::to_string(elements.size()) + ")",
                             expr.location.filename, expr.location.line, expr.location.column);
            err.withErrorType("IndexOutOfBounds");
            throw err;
        }
#endif

        return elements[static_cast<size_t>(idx)];
    }

    if (object.isMap()) {
        std::string key = index.toString();
        return object.mapObject()->get(key);
    }

    if (object.isString()) {
        const std::string& str = object.asString();
        int64_t idx = index.isInt() ? index.asInt() : static_cast<int64_t>(index.toNumber());
        int64_t originalIdx = idx;  // Keep original for error message

        // Handle negative indices (from end of string)
        if (idx < 0) {
            idx = static_cast<int64_t>(str.length()) + idx;
        }

        // Bounds checking for string access
#ifdef ASTRA_BOUNDS_CHECKING
        if (idx < 0 || static_cast<size_t>(idx) >= str.length()) {
            RuntimeError err("index " + std::to_string(originalIdx) + " out of bounds (length: " +
                             std::to_string(str.length()) + ")",
                             expr.location.filename, expr.location.line, expr.location.column);
            err.withErrorType("IndexOutOfBounds");
            throw err;
        }
#endif

        return Value(std::string(1, str[static_cast<size_t>(idx)]));
    }

    RuntimeError err("Cannot index into value of type " + object.toString(),
                     expr.location.filename, expr.location.line, expr.location.column);
    err.withErrorType("InvalidIndex");
    throw err;
}

Value Interpreter::visit(const MatchExpr& expr) {
    Value value = evaluate(expr.value);
    
    for (const auto& matchCase : expr.cases) {
        auto caseEnv = std::make_shared<Environment>(currentEnv_);
        ScopedState<std::shared_ptr<Environment>> envScope(currentEnv_, caseEnv);

        if (matchPattern(matchCase.pattern, value)) {
            // Check guard if present
            if (matchCase.guard) {
                Value guardResult = evaluate(*matchCase.guard);
                if (!guardResult.toBool()) {
                    continue;  // Guard failed, try next case
                }
            }
            return evaluate(matchCase.body);
        }
    }
    
    throw RuntimeError("No matching pattern found in match expression");
}

/**
 * Match a pattern against a value.
 * 
 * Currently supports:
 * - Wildcard patterns (_) which match anything
 * - Literal patterns (numbers, strings, booleans)
 * - Variable binding patterns (bind matched value to name)
 * - Destructuring patterns for arrays: [a, b, c]
 * - Destructuring patterns for maps (planned)
 */
bool Interpreter::matchPattern(const Expr& pattern, const Value& value) {
    // Check if pattern is a wildcard (identifier "_")
    if (auto* identifier = std::get_if<AstPtr<IdentifierExpr>>(&pattern)) {
        if ((*identifier)->name == "_") {
            return true;  // Wildcard matches everything
        }
        // Variable binding: bind the value to this name in current scope (immutable)
        currentEnv_->define((*identifier)->name, value, false);
        return true;
    }
    
    // Check for array destructuring pattern: [a, b, c]
    if (auto* arrayPattern = std::get_if<AstPtr<ArrayLiteralExpr>>(&pattern)) {
        if (!value.isArray()) {
            return false;  // Can only destructure arrays
        }
        
        const auto& elements = value.asArray();
        const auto& patterns = (*arrayPattern)->elements;
        
        // Check if sizes match (or pattern ends with "..." for rest)
        if (patterns.size() != elements.size()) {
            return false;
        }
        
        // Match each element
        for (size_t i = 0; i < patterns.size(); ++i) {
            if (!matchPattern(patterns[i], elements[i])) {
                return false;
            }
        }
        
        return true;
    }
    
    // Check for map destructuring pattern: {key: pattern, ...}
    if (auto* mapPattern = std::get_if<AstPtr<MapLiteralExpr>>(&pattern)) {
        if (!value.isMap()) {
            return false;  // Can only destructure maps
        }
        
        auto mapObj = value.mapObject();
        
        // Match each key-value pair in the pattern
        for (const auto& [keyExpr, valuePattern] : (*mapPattern)->entries) {
            // Get the key (must be a string or identifier)
            std::string key;
            if (auto* strKey = std::get_if<AstPtr<StringLiteralExpr>>(&keyExpr)) {
                key = (*strKey)->value;
            } else if (auto* idKey = std::get_if<AstPtr<IdentifierExpr>>(&keyExpr)) {
                key = (*idKey)->name;
            } else {
                return false;  // Invalid key type
            }
            
            // Check if the map has this key
            if (!mapObj->has(key)) {
                return false;
            }
            
            // Match the value pattern
            if (!matchPattern(valuePattern, mapObj->get(key))) {
                return false;
            }
        }
        
        return true;
    }
    
    // Evaluate the pattern and compare
    Value patternValue = evaluate(const_cast<Expr&>(pattern));
    
    // Compare values
    if (value.type() != patternValue.type()) {
        if (value.isNumeric() && patternValue.isNumeric()) {
            return value.toNumber() == patternValue.toNumber();
        }
        return false;
    }
    
    switch (value.type()) {
        case Value::Type::None:
            return true;
        case Value::Type::Int:
            return value.asInt() == patternValue.asInt();
        case Value::Type::Float:
            return value.asFloat() == patternValue.asFloat();
        case Value::Type::Bool:
            return value.asBool() == patternValue.asBool();
        case Value::Type::String:
            return value.asString() == patternValue.asString();
        default:
            return false;
    }
}

Value Interpreter::visit(const AwaitExpr& expr) {
    // Evaluate the operand (which should be a future or an async function result)
    Value operand = evaluate(expr.operand);
    
    // If operand is a function (future wrapper), call it to get the result
    if (operand.isFunction()) {
        const auto& funcName = operand.functionObject()->name();
        // If it's a future, calling it waits for the result
        if (funcName.find("future") != std::string::npos || 
            funcName.find("async") != std::string::npos ||
            funcName.find("task") != std::string::npos) {
            return operand.functionObject()->call({});
        }
        // Otherwise, just return the operand
        return operand;
    }
    
    // For non-function values, just return them (they're already resolved)
    return operand;
}

Value Interpreter::visit(const SpawnExpr& expr) {
    // Spawn creates a task that runs concurrently via the event loop
    Value callee = evaluate(expr.callee);
    
    if (!callee.isFunction()) {
        throw RuntimeError("spawn requires a function");
    }
    
    // Evaluate arguments
    std::vector<Value> args;
    for (const auto& arg : expr.arguments) {
        args.push_back(evaluate(arg));
    }
    
    // Capture the function object and arguments
    auto funcObj = callee.functionObject();
    auto capturedArgs = args;  // Copy for capture
    
    // Create a future that will hold the result
    auto future = ArcPtr<FutureObject>(new FutureObject());
    auto futureRaw = future.get();
    future->retain();  // Extra retain to ensure future survives the task
    
    // Create a task that executes the function
    auto task = ArcPtr<Task>(new Task([funcObj, capturedArgs, futureRaw]() -> Value {
        try {
            Value result = funcObj->call(capturedArgs);
            futureRaw->setResult(result);
            futureRaw->release();  // Release the extra retain
            return result;
        } catch (const std::exception& e) {
            futureRaw->setError(e.what());
            futureRaw->release();  // Release the extra retain
            throw;
        }
    }, "spawned_task"));
    
    // Schedule the task on the event loop
    EventLoop::instance().schedule(std::move(task));
    
    // Run the event loop to process the task
    // (This is synchronous for now but uses the event loop infrastructure)
    EventLoop::instance().run();
    
    // Return a wrapper function that returns the future's result when called
    auto awaitFn = ArcPtr<FunctionObject>(new FunctionObject(
        [future](const std::vector<Value>&) -> Value {
            return future->tryGet();
        },
        "task_future"
    ));
    
    // If the task completed, return the result directly
    if (future->isReady()) {
        return future->tryGet();
    }
    
    return Value(awaitFn);
}

Value Interpreter::visit(const FieldAccessExpr& expr) {
    Value object = evaluate(expr.object);
    
    // Handle struct/class instance field and method access
    if (object.isMap()) {
        auto map = object.mapObject();
        
        // First, check if it's a direct field access
        if (map->has(expr.field)) {
            return map->get(expr.field);
        }
        
        // Check for method on the type
        std::string typeKey = "__type__";
        if (map->has(typeKey)) {
            std::string typeName = map->get(typeKey).toString();
            std::string methodKey = typeName + "." + expr.field;
            
            // Check in impl methods first
            if (implMethods_.find(methodKey) != implMethods_.end()) {
                const MethodDef* methodDef = implMethods_[methodKey];
                
                // Create a bound method that captures the instance.
                // Note: Value copy is efficient as it uses ARC for heap data (maps, arrays).
                // The map object itself uses shared pointers internally.
                Value capturedObj = object;
                auto boundMethod = ArcPtr<FunctionObject>(new FunctionObject(
                    [this, capturedObj, methodDef](const std::vector<Value>& args) -> Value {
                        // Create method environment
                        auto methodEnv = std::make_shared<Environment>(globalEnv_);
                        ScopedState<std::shared_ptr<Environment>> envScope(currentEnv_, methodEnv);
                        
                        // Bind 'self' to the captured object
                        Value selfValue = capturedObj;
                        ScopedState<Value*> selfScope(currentSelf_, &selfValue);
                        methodEnv->define("self", selfValue, false);
                        
                        // Bind parameters (skip 'self' in parameter list if present)
                        size_t argIdx = 0;
                        for (size_t i = 0; i < methodDef->parameters.size(); ++i) {
                            if (methodDef->parameters[i].name != "self") {
                                if (argIdx < args.size()) {
                                    methodEnv->define(methodDef->parameters[i].name, args[argIdx], false);
                                }
                                argIdx++;
                            }
                        }
                        
                        // Execute method body
                        Value result;
                        if (methodDef->body) {
                            try {
                                for (const auto& s : methodDef->body->statements) {
                                    executeStatement(s);
                                }
                            } catch (const ReturnValue& rv) {
                                result = rv.value;
                            }
                        }
                        
                        return result;
                    },
                    methodKey + "_bound"
                ));
                
                return Value(boundMethod);
            }
            
            // Check in environment for methods defined on struct/class
            if (currentEnv_->exists(methodKey)) {
                Value methodValue = currentEnv_->get(methodKey);
                
                // Create a bound method that automatically passes the instance.
                // Note: Value copy is efficient due to ARC - only the reference count increases.
                if (methodValue.isFunction()) {
                    Value capturedObj = object;
                    auto originalFunc = methodValue.functionObject();
                    auto boundMethod = ArcPtr<FunctionObject>(new FunctionObject(
                        [capturedObj, originalFunc](const std::vector<Value>& args) -> Value {
                            // Prepend the object as the first argument (self)
                            std::vector<Value> allArgs;
                            allArgs.push_back(capturedObj);
                            allArgs.insert(allArgs.end(), args.begin(), args.end());
                            return originalFunc->call(allArgs);
                        },
                        methodKey + "_bound"
                    ));
                    
                    return Value(boundMethod);
                }
                
                return methodValue;
            }
        }
    }
    
    RuntimeError err("Cannot access field '" + expr.field + "' on " + object.toString(),
                     expr.location.filename, expr.location.line, expr.location.column);
    err.withErrorType("InvalidFieldAccess");
    throw err;
}

Value Interpreter::visit(const NewExpr& expr) {
    // Look up the struct/class definition
    std::string typeName = expr.typeName;
    
    // Create a new map object to represent the instance
    auto instance = ArcPtr<MapObject>(new MapObject());
    
    // Set the type marker
    instance->set("__type__", Value(typeName));
    
    // Check if we have a struct definition
    if (structs_.find(typeName) != structs_.end()) {
        const StructDef* structDef = structs_[typeName];
        
        // Initialize fields with default values
        size_t argIndex = 0;
        for (const auto& field : structDef->fields) {
            if (argIndex < expr.arguments.size()) {
                instance->set(field.name, evaluate(const_cast<Expr&>(expr.arguments[argIndex])));
                argIndex++;
            } else if (field.defaultValue) {
                instance->set(field.name, evaluate(const_cast<Expr&>(*field.defaultValue)));
            } else {
                instance->set(field.name, Value());  // none
            }
        }
        
        return Value(instance);
    }
    
    // Check if we have a class definition
    if (classes_.find(typeName) != classes_.end()) {
        const ClassDef* classDef = classes_[typeName];
        
        // Initialize fields with default values
        size_t argIndex = 0;
        for (const auto& field : classDef->fields) {
            if (argIndex < expr.arguments.size()) {
                instance->set(field.name, evaluate(const_cast<Expr&>(expr.arguments[argIndex])));
                argIndex++;
            } else if (field.defaultValue) {
                instance->set(field.name, evaluate(const_cast<Expr&>(*field.defaultValue)));
            } else {
                instance->set(field.name, Value());
            }
        }
        
        return Value(instance);
    }
    
    RuntimeError err("Unknown type: " + typeName, expr.location.filename, expr.location.line, expr.location.column);
    err.withErrorType("UndefinedType");
    throw err;
}

Value Interpreter::visit(const SelfExpr& expr) {
    if (currentSelf_) {
        return *currentSelf_;
    }
    RuntimeError err("'self' used outside of method context", expr.location.filename, expr.location.line, expr.location.column);
    err.withErrorType("InvalidSelfUsage");
    throw err;
}

void Interpreter::visit(const StructDef& stmt) {
    // Register the struct definition
    structs_[stmt.name] = &stmt;
    
    // Register methods as functions with qualified names
    for (const auto& method : stmt.methods) {
        std::string methodName = stmt.name + "." + method.name;
        
        // Store method definition pointer for bound method creation
        implMethods_[methodName] = &method;
        
        auto methodFn = ArcPtr<FunctionObject>(new FunctionObject(
            [this, &method](const std::vector<Value>& args) -> Value {
                // Create method environment
                auto methodEnv = std::make_shared<Environment>(globalEnv_);
                ScopedState<std::shared_ptr<Environment>> envScope(currentEnv_, methodEnv);
                
                // Bind 'self' if this is not a static method
                Value selfValue;
                size_t paramOffset = 0;
                
                if (!method.isStatic && !args.empty()) {
                    selfValue = args[0];
                    ScopedState<Value*> selfScope(currentSelf_, &selfValue);
                    methodEnv->define("self", selfValue, false);
                    paramOffset = 1;

                    // Bind other parameters (immutable by default)
                    for (size_t i = 1; i < method.parameters.size() && (i + paramOffset - 1) < args.size(); ++i) {
                        methodEnv->define(method.parameters[i].name, args[i + paramOffset - 1], false);
                    }

                    // Execute method body
                    Value result;
                    if (method.body) {
                        try {
                            for (const auto& s : method.body->statements) {
                                executeStatement(s);
                            }
                        } catch (const ReturnValue& rv) {
                            result = rv.value;
                        }
                    }

                    return result;
                }
                
                // Bind other parameters (immutable by default)
                for (size_t i = 1; i < method.parameters.size() && (i + paramOffset - 1) < args.size(); ++i) {
                    methodEnv->define(method.parameters[i].name, args[i + paramOffset - 1], false);
                }
                
                // Execute method body
                Value result;
                if (method.body) {
                    try {
                        for (const auto& s : method.body->statements) {
                            executeStatement(s);
                        }
                    } catch (const ReturnValue& rv) {
                        result = rv.value;
                    }
                }
                
                return result;
            },
            methodName
        ));
        
        // Method names are immutable
        currentEnv_->define(methodName, Value(methodFn), false);
    }
    
    // Create a constructor function
    auto constructorFn = ArcPtr<FunctionObject>(new FunctionObject(
        [this, &stmt](const std::vector<Value>& args) -> Value {
            auto instance = ArcPtr<MapObject>(new MapObject());
            instance->set("__type__", Value(stmt.name));
            
            // Initialize fields
            size_t argIndex = 0;
            for (const auto& field : stmt.fields) {
                if (argIndex < args.size()) {
                    instance->set(field.name, args[argIndex]);
                    argIndex++;
                } else if (field.defaultValue) {
                    instance->set(field.name, evaluate(const_cast<Expr&>(*field.defaultValue)));
                } else {
                    instance->set(field.name, Value());
                }
            }
            
            return Value(instance);
        },
        stmt.name
    ));
    
    // Constructor/type names are immutable
    currentEnv_->define(stmt.name, Value(constructorFn), false);
}

void Interpreter::visit(const ClassDef& stmt) {
    // Register the class definition
    classes_[stmt.name] = &stmt;
    
    // Register methods
    for (const auto& method : stmt.methods) {
        std::string methodName = stmt.name + "." + method.name;
        
        // Store method definition pointer for bound method creation
        implMethods_[methodName] = &method;
        
        auto methodFn = ArcPtr<FunctionObject>(new FunctionObject(
            [this, &method](const std::vector<Value>& args) -> Value {
                auto methodEnv = std::make_shared<Environment>(globalEnv_);
                ScopedState<std::shared_ptr<Environment>> envScope(currentEnv_, methodEnv);
                
                Value selfValue;
                size_t paramOffset = 0;
                
                if (!method.isStatic && !args.empty()) {
                    selfValue = args[0];
                    ScopedState<Value*> selfScope(currentSelf_, &selfValue);
                    methodEnv->define("self", selfValue, false);
                    paramOffset = 1;

                    for (size_t i = 1; i < method.parameters.size() && (i + paramOffset - 1) < args.size(); ++i) {
                        methodEnv->define(method.parameters[i].name, args[i + paramOffset - 1], false);
                    }

                    Value result;
                    if (method.body) {
                        try {
                            for (const auto& s : method.body->statements) {
                                executeStatement(s);
                            }
                        } catch (const ReturnValue& rv) {
                            result = rv.value;
                        }
                    }

                    return result;
                }
                
                for (size_t i = 1; i < method.parameters.size() && (i + paramOffset - 1) < args.size(); ++i) {
                    methodEnv->define(method.parameters[i].name, args[i + paramOffset - 1], false);
                }
                
                Value result;
                if (method.body) {
                    try {
                        for (const auto& s : method.body->statements) {
                            executeStatement(s);
                        }
                    } catch (const ReturnValue& rv) {
                        result = rv.value;
                    }
                }
                
                return result;
            },
            methodName
        ));
        
        // Method names are immutable
        currentEnv_->define(methodName, Value(methodFn), false);
    }
    
    // Constructor
    auto constructorFn = ArcPtr<FunctionObject>(new FunctionObject(
        [this, &stmt](const std::vector<Value>& args) -> Value {
            auto instance = ArcPtr<MapObject>(new MapObject());
            instance->set("__type__", Value(stmt.name));
            
            size_t argIndex = 0;
            for (const auto& field : stmt.fields) {
                if (argIndex < args.size()) {
                    instance->set(field.name, args[argIndex]);
                    argIndex++;
                } else if (field.defaultValue) {
                    instance->set(field.name, evaluate(const_cast<Expr&>(*field.defaultValue)));
                } else {
                    instance->set(field.name, Value());
                }
            }
            
            return Value(instance);
        },
        stmt.name
    ));
    
    // Constructor/type names are immutable
    currentEnv_->define(stmt.name, Value(constructorFn), false);
}

void Interpreter::visit(const TraitDef& stmt) {
    // Register the trait definition
    traits_[stmt.name] = &stmt;
    
    // Traits themselves don't create callable functions
    // They define a contract that impl blocks must fulfill
}

void Interpreter::visit(const ImplBlock& stmt) {
    // Register the methods from the impl block
    for (const auto& method : stmt.methods) {
        std::string methodName = stmt.targetType + "." + method.name;
        
        // Store method definition pointer for bound method creation
        implMethods_[methodName] = &method;
        
        auto methodFn = ArcPtr<FunctionObject>(new FunctionObject(
            [this, &method](const std::vector<Value>& args) -> Value {
                auto methodEnv = std::make_shared<Environment>(globalEnv_);
                ScopedState<std::shared_ptr<Environment>> envScope(currentEnv_, methodEnv);
                
                Value selfValue;
                size_t paramOffset = 0;
                
                if (!method.isStatic && !args.empty()) {
                    selfValue = args[0];
                    ScopedState<Value*> selfScope(currentSelf_, &selfValue);
                    methodEnv->define("self", selfValue, false);
                    paramOffset = 1;

                    for (size_t i = 1; i < method.parameters.size() && (i + paramOffset - 1) < args.size(); ++i) {
                        methodEnv->define(method.parameters[i].name, args[i + paramOffset - 1], false);
                    }

                    Value result;
                    if (method.body) {
                        try {
                            for (const auto& s : method.body->statements) {
                                executeStatement(s);
                            }
                        } catch (const ReturnValue& rv) {
                            result = rv.value;
                        }
                    }

                    return result;
                }
                
                for (size_t i = 1; i < method.parameters.size() && (i + paramOffset - 1) < args.size(); ++i) {
                    methodEnv->define(method.parameters[i].name, args[i + paramOffset - 1], false);
                }
                
                Value result;
                if (method.body) {
                    try {
                        for (const auto& s : method.body->statements) {
                            executeStatement(s);
                        }
                    } catch (const ReturnValue& rv) {
                        result = rv.value;
                    }
                }
                
                return result;
            },
            methodName
        ));
        
        // Method names are immutable
        currentEnv_->define(methodName, Value(methodFn), false);
    }
}

void Interpreter::visit(const ImportStmt& stmt) {
    // Load the module if not already loaded
    if (loadedModules_.find(stmt.modulePath) == loadedModules_.end()) {
        loadModule(stmt.modulePath);
        loadedModules_[stmt.modulePath] = true;
    }
}

void Interpreter::loadModule(const std::string& modulePath) {
    // Convert module path to file path (e.g., "std.math" -> "modules/std/math.astra")
    std::string filePath = modulePath;
    for (auto& c : filePath) {
        if (c == '.') c = '/';
    }
    
    // Try multiple locations
    std::vector<std::string> searchPaths = {
        "modules/" + filePath + ".astra",
        filePath + ".astra",
        "../modules/" + filePath + ".astra"
    };
    
    std::string source;
    bool found = false;
    
    for (const auto& path : searchPaths) {
        std::ifstream file(path);
        if (file.is_open()) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            source = buffer.str();
            found = true;
            break;
        }
    }
    
    if (!found) {
        // Module not found - this is OK, might be a built-in
        // For std library modules, the functions are already registered
        return;
    }
    
    // Parse and execute the module
    Lexer lexer(source, modulePath);
    std::vector<Token> tokens = lexer.tokenize();
    
    Parser parser(std::move(tokens));
    Program program = parser.parse();
    
    if (parser.hasErrors()) {
        throw RuntimeError("Failed to parse module: " + modulePath);
    }
    
    // Execute the module
    execute(program);
}

Value Interpreter::applyBinaryOp(BinaryOp op, const Value& left, const Value& right, const SourceLocation& loc) {
    switch (op) {
        case BinaryOp::Add:
            if (left.isString() || right.isString()) {
                return Value(left.toString() + right.toString());
            }
            if (left.isFloat() || right.isFloat()) {
                return Value(left.toNumber() + right.toNumber());
            }
            if (left.isInt() && right.isInt()) {
                return Value(left.asInt() + right.asInt());
            }
            return Value(left.toNumber() + right.toNumber());
            
        case BinaryOp::Sub:
            if (left.isFloat() || right.isFloat()) {
                return Value(left.toNumber() - right.toNumber());
            }
            if (left.isInt() && right.isInt()) {
                return Value(left.asInt() - right.asInt());
            }
            return Value(left.toNumber() - right.toNumber());
            
        case BinaryOp::Mul:
            if (left.isFloat() || right.isFloat()) {
                return Value(left.toNumber() * right.toNumber());
            }
            if (left.isInt() && right.isInt()) {
                return Value(left.asInt() * right.asInt());
            }
            return Value(left.toNumber() * right.toNumber());
            
        case BinaryOp::Div: {
            // Integer division when both operands are integers
            if (left.isInt() && right.isInt()) {
                int64_t divisor = right.asInt();
                if (divisor == 0) {
                    RuntimeError err("division by zero", loc.filename, loc.line, loc.column);
                    err.withErrorType("DivisionByZero");
                    throw err;
                }
                return Value(left.asInt() / divisor);
            }
            double divisor = right.toNumber();
            if (divisor == 0.0) {
                RuntimeError err("division by zero", loc.filename, loc.line, loc.column);
                err.withErrorType("DivisionByZero");
                throw err;
            }
            return Value(left.toNumber() / divisor);
        }

        case BinaryOp::Mod:
            if (left.isInt() && right.isInt()) {
                int64_t divisor = right.asInt();
                if (divisor == 0) {
                    RuntimeError err("modulo by zero", loc.filename, loc.line, loc.column);
                    err.withErrorType("DivisionByZero");
                    throw err;
                }
                return Value(left.asInt() % divisor);
            }
            if (right.toNumber() == 0.0) {
                RuntimeError err("modulo by zero", loc.filename, loc.line, loc.column);
                err.withErrorType("DivisionByZero");
                throw err;
            }
            return Value(std::fmod(left.toNumber(), right.toNumber()));
            
        case BinaryOp::Eq:
            if (left.type() != right.type()) {
                if (left.isNumeric() && right.isNumeric()) {
                    return Value(left.toNumber() == right.toNumber());
                }
                return Value(false);
            }
            switch (left.type()) {
                case Value::Type::None:
                    return Value(true);
                case Value::Type::Int:
                    return Value(left.asInt() == right.asInt());
                case Value::Type::Float:
                    return Value(left.asFloat() == right.asFloat());
                case Value::Type::Bool:
                    return Value(left.asBool() == right.asBool());
                case Value::Type::String:
                    return Value(left.asString() == right.asString());
                default:
                    return Value(false);
            }
            
        case BinaryOp::NotEq: {
            Value eq = applyBinaryOp(BinaryOp::Eq, left, right, loc);
            return Value(!eq.asBool());
        }
            
        case BinaryOp::Lt:
            if (left.isString() && right.isString()) {
                return Value(left.asString() < right.asString());
            }
            return Value(left.toNumber() < right.toNumber());
            
        case BinaryOp::LtEq:
            if (left.isString() && right.isString()) {
                return Value(left.asString() <= right.asString());
            }
            return Value(left.toNumber() <= right.toNumber());
            
        case BinaryOp::Gt:
            if (left.isString() && right.isString()) {
                return Value(left.asString() > right.asString());
            }
            return Value(left.toNumber() > right.toNumber());
            
        case BinaryOp::GtEq:
            if (left.isString() && right.isString()) {
                return Value(left.asString() >= right.asString());
            }
            return Value(left.toNumber() >= right.toNumber());
            
        case BinaryOp::And:
            return Value(left.toBool() && right.toBool());
            
        case BinaryOp::Or:
            return Value(left.toBool() || right.toBool());
    }
    
    return Value();
}

void Interpreter::registerBuiltin(const std::string& name, BuiltinFunction func) {
    BuiltinRegistry::instance().registerBuiltin(name, std::move(func));
}

bool Interpreter::hasBuiltin(const std::string& name) const {
    return BuiltinRegistry::instance().hasBuiltin(name);
}

Value Interpreter::callBuiltin(const std::string& name, const std::vector<Value>& args) {
    BuiltinFunction builtin = BuiltinRegistry::instance().getBuiltin(name);
    if (builtin) {
        return builtin(args);
    }
    throw RuntimeError("Unknown built-in function: " + name);
}

void Interpreter::setProgramArgs(const std::vector<std::string>& args) {
    programArgs_ = args;
}

void Interpreter::initBuiltins() {
    // ========================================================================
    // Type functions
    // ========================================================================
    
    registerBuiltin("type", [](const std::vector<Value>& args) -> Value {
        if (args.empty()) return Value("none");
        switch (args[0].type()) {
            case Value::Type::None: return Value("none");
            case Value::Type::Int: return Value("int");
            case Value::Type::Float: return Value("float");
            case Value::Type::Bool: return Value("bool");
            case Value::Type::String: return Value("string");
            case Value::Type::Array: return Value("array");
            case Value::Type::Map: return Value("map");
            case Value::Type::Function: return Value("function");
            case Value::Type::Grid: return Value("grid");
        }
        return Value("unknown");
    });
    
    // Use to_int and to_float to avoid conflicts with type keywords
    registerBuiltin("to_int", stdlib::String::to_int);
    registerBuiltin("to_float", stdlib::String::to_float);
    registerBuiltin("str", [](const std::vector<Value>& args) -> Value {
        if (args.empty()) return Value("");
        return Value(args[0].toString());
    });
    registerBuiltin("to_string", [](const std::vector<Value>& args) -> Value {
        if (args.empty()) return Value("");
        return Value(args[0].toString());
    });
    registerBuiltin("to_bool", [](const std::vector<Value>& args) -> Value {
        if (args.empty()) return Value(false);
        return Value(args[0].toBool());
    });
    
    // ========================================================================
    // Command-line argument functions
    // ========================================================================
    
    // args() returns all command-line arguments as an array
    registerBuiltin("args", [this](const std::vector<Value>&) -> Value {
        std::vector<Value> result;
        for (const auto& arg : programArgs_) {
            result.push_back(Value(arg));
        }
        return Value(ArcPtr<ArrayObject>(new ArrayObject(result)));
    });
    
    // arg_count() returns the number of command-line arguments
    registerBuiltin("arg_count", [this](const std::vector<Value>&) -> Value {
        return Value(static_cast<int64_t>(programArgs_.size()));
    });
    
    // arg(index) returns a specific command-line argument by index
    registerBuiltin("arg", [this](const std::vector<Value>& args) -> Value {
        if (args.empty()) {
            throw RuntimeError("arg() requires an index argument");
        }
        
        // Validate that index is an integer type
        if (!args[0].isInt() && !args[0].isFloat()) {
            throw RuntimeError("arg() index must be a number, got " + args[0].toString());
        }
        
        // Warn about non-integer values being truncated
        double numValue = args[0].toNumber();
        if (args[0].isFloat() && numValue != std::floor(numValue)) {
            // Truncate to integer with a warning-like behavior
            // In a full implementation, this could log a warning
        }
        
        int64_t index = args[0].isInt() ? args[0].asInt() : static_cast<int64_t>(numValue);
        int64_t originalIndex = index;  // Store for error message
        
        // Handle negative indices (from end)
        if (index < 0) {
            index = static_cast<int64_t>(programArgs_.size()) + index;
        }
        
        if (index < 0 || static_cast<size_t>(index) >= programArgs_.size()) {
            int64_t size = static_cast<int64_t>(programArgs_.size());
            std::string rangeMsg;
            if (size == 0) {
                rangeMsg = "No arguments available.";
            } else {
                rangeMsg = "Valid range: 0 to " + std::to_string(size - 1) + 
                          " (or -" + std::to_string(size) + " to -1 for negative indices).";
            }
            throw RuntimeError("Argument index " + std::to_string(originalIndex) + " out of bounds. " +
                             "Program has " + std::to_string(size) + " argument(s). " + rangeMsg);
        }
        
        return Value(programArgs_[static_cast<size_t>(index)]);
    });
    
    // ========================================================================
    // Math functions
    // ========================================================================
    
    registerBuiltin("abs", stdlib::Math::abs);
    registerBuiltin("min", stdlib::Math::min);
    registerBuiltin("max", stdlib::Math::max);
    registerBuiltin("clamp", stdlib::Math::clamp);
    
    // Trigonometric
    registerBuiltin("sin", stdlib::Math::sin);
    registerBuiltin("cos", stdlib::Math::cos);
    registerBuiltin("tan", stdlib::Math::tan);
    registerBuiltin("asin", stdlib::Math::asin);
    registerBuiltin("acos", stdlib::Math::acos);
    registerBuiltin("atan", stdlib::Math::atan);
    registerBuiltin("atan2", stdlib::Math::atan2);
    registerBuiltin("radians", stdlib::Math::radians);
    registerBuiltin("degrees", stdlib::Math::degrees);
    
    // Exponential and logarithmic
    registerBuiltin("exp", stdlib::Math::exp);
    registerBuiltin("log", stdlib::Math::log);
    registerBuiltin("log10", stdlib::Math::log10);
    registerBuiltin("log2", stdlib::Math::log2);
    registerBuiltin("pow", stdlib::Math::pow);
    registerBuiltin("sqrt", stdlib::Math::sqrt);
    registerBuiltin("cbrt", stdlib::Math::cbrt);
    registerBuiltin("hypot", stdlib::Math::hypot);
    
    // Rounding
    registerBuiltin("floor", stdlib::Math::floor);
    registerBuiltin("ceil", stdlib::Math::ceil);
    registerBuiltin("round", stdlib::Math::round);
    registerBuiltin("trunc", stdlib::Math::trunc);
    
    // Other math
    registerBuiltin("sign", stdlib::Math::sign);
    registerBuiltin("fmod", stdlib::Math::fmod);
    registerBuiltin("isnan", stdlib::Math::isnan);
    registerBuiltin("isinf", stdlib::Math::isinf);
    registerBuiltin("isfinite", stdlib::Math::isfinite);
    
    // Math constants as zero-argument functions
    // NOTE: Implemented as functions rather than global constants because
    // Astra currently doesn't support global constant definitions.
    // Usage: PI() returns 3.14159..., E() returns 2.71828...
    registerBuiltin("PI", [](const std::vector<Value>&) -> Value {
        return Value(stdlib::Math::PI);
    });
    registerBuiltin("E", [](const std::vector<Value>&) -> Value {
        return Value(stdlib::Math::E);
    });
    
    // ========================================================================
    // String functions
    // ========================================================================
    
    registerBuiltin("len", stdlib::String::len);
    registerBuiltin("concat", stdlib::String::concat);
    registerBuiltin("repeat", stdlib::String::repeat);
    registerBuiltin("char_at", stdlib::String::char_at);
    
    // Case conversion
    registerBuiltin("upper", stdlib::String::upper);
    registerBuiltin("lower", stdlib::String::lower);
    registerBuiltin("capitalize", stdlib::String::capitalize);
    registerBuiltin("title", stdlib::String::title);
    registerBuiltin("swapcase", stdlib::String::swapcase);
    
    // Trimming
    registerBuiltin("trim", stdlib::String::trim);
    registerBuiltin("ltrim", stdlib::String::ltrim);
    registerBuiltin("rtrim", stdlib::String::rtrim);
    
    // Search
    registerBuiltin("contains", stdlib::String::contains);
    registerBuiltin("startswith", stdlib::String::startswith);
    registerBuiltin("endswith", stdlib::String::endswith);
    registerBuiltin("find", stdlib::String::find);
    registerBuiltin("rfind", stdlib::String::rfind);
    registerBuiltin("count", stdlib::String::count);
    
    // Modification
    registerBuiltin("replace", stdlib::String::replace);
    registerBuiltin("substr", stdlib::String::substr);
    registerBuiltin("split", stdlib::String::split);
    registerBuiltin("reverse", stdlib::String::reverse);
    registerBuiltin("lpad", stdlib::String::lpad);
    registerBuiltin("rpad", stdlib::String::rpad);
    
    // Type checking
    registerBuiltin("isdigit", stdlib::String::isdigit);
    registerBuiltin("isalpha", stdlib::String::isalpha);
    registerBuiltin("isalnum", stdlib::String::isalnum);
    registerBuiltin("isspace", stdlib::String::isspace);
    registerBuiltin("islower", stdlib::String::islower);
    registerBuiltin("isupper", stdlib::String::isupper);
    
    // Character conversion
    registerBuiltin("ord", stdlib::String::ord);
    registerBuiltin("chr", stdlib::String::chr);
    
    // ========================================================================
    // Input function
    // ========================================================================
    
    registerBuiltin("input", [](const std::vector<Value>& args) -> Value {
        // Print prompt if provided
        if (!args.empty()) {
            std::cout << args[0].toString();
        }
        
        std::string line;
        if (std::getline(std::cin, line)) {
            return Value(line);
        }
        return Value("");
    });
    
    // ========================================================================
    // Range function (for for-loop iteration)
    // ========================================================================
    
    // range(end) -> [0, end, 1]
    // range(start, end) -> [start, end, 1]
    // range(start, end, step) -> [start, end, step]
    registerBuiltin("range", [](const std::vector<Value>& args) -> Value {
        if (args.empty()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject({Value(static_cast<int64_t>(0)), Value(static_cast<int64_t>(0)), Value(static_cast<int64_t>(1))})));
        }

        int64_t start = 0, end = 0, step = 1;

        if (args.size() == 1) {
            // range(end) -> 0 to end-1
            end = args[0].isInt() ? args[0].asInt() : static_cast<int64_t>(args[0].toNumber());
        } else if (args.size() == 2) {
            // range(start, end)
            start = args[0].isInt() ? args[0].asInt() : static_cast<int64_t>(args[0].toNumber());
            end = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        } else {
            // range(start, end, step)
            start = args[0].isInt() ? args[0].asInt() : static_cast<int64_t>(args[0].toNumber());
            end = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
            step = args[2].isInt() ? args[2].asInt() : static_cast<int64_t>(args[2].toNumber());
        }

        // Return as array [start, end, step] which ForStmt understands
        return Value(ArcPtr<ArrayObject>(new ArrayObject({Value(start), Value(end), Value(step)})));
    });
    
    // ========================================================================
    // Array functions (bounds-checked for memory safety)
    // ========================================================================
    
    // Creation
    registerBuiltin("array", stdlib::Array::array);
    registerBuiltin("array_of", stdlib::Array::array_of);
    
    // Bounds-checked access
    registerBuiltin("array_get", stdlib::Array::array_get);
    registerBuiltin("array_set", stdlib::Array::array_set);
    registerBuiltin("array_get_or", stdlib::Array::array_get_or);
    
    // Modification (immutable - returns new arrays)
    registerBuiltin("array_push", stdlib::Array::array_push);
    registerBuiltin("array_pop", stdlib::Array::array_pop);
    registerBuiltin("array_first", stdlib::Array::array_first);
    registerBuiltin("array_last", stdlib::Array::array_last);
    registerBuiltin("array_insert", stdlib::Array::array_insert);
    registerBuiltin("array_remove", stdlib::Array::array_remove);

    // Modification (in-place - mutable, returns same reference)
    registerBuiltin("array_push_inplace", stdlib::Array::array_push_inplace);
    
    // Query
    registerBuiltin("array_len", stdlib::Array::array_len);
    registerBuiltin("array_empty", stdlib::Array::array_empty);
    registerBuiltin("array_contains", stdlib::Array::array_contains);
    registerBuiltin("array_find", stdlib::Array::array_find);
    
    // Transformation
    registerBuiltin("array_slice", stdlib::Array::array_slice);
    registerBuiltin("array_concat", stdlib::Array::array_concat);
    registerBuiltin("array_reverse", stdlib::Array::array_reverse);
    registerBuiltin("array_join", stdlib::Array::array_join);
    
    // ========================================================================
    // Map/Dictionary functions
    // ========================================================================
    
    // Creation
    registerBuiltin("map", stdlib::Map::map);
    registerBuiltin("map_from", stdlib::Map::map_from);
    
    // Access
    registerBuiltin("map_get", stdlib::Map::map_get);
    registerBuiltin("map_get_or", stdlib::Map::map_get_or);
    registerBuiltin("map_set", stdlib::Map::map_set);
    
    // Query
    registerBuiltin("map_has", stdlib::Map::map_has);
    registerBuiltin("map_len", stdlib::Map::map_len);
    registerBuiltin("map_empty", stdlib::Map::map_empty);
    registerBuiltin("map_keys", stdlib::Map::map_keys);
    registerBuiltin("map_values", stdlib::Map::map_values);
    registerBuiltin("map_entries", stdlib::Map::map_entries);
    
    // Modification
    registerBuiltin("map_remove", stdlib::Map::map_remove);
    registerBuiltin("map_clear", stdlib::Map::map_clear);
    registerBuiltin("map_merge", stdlib::Map::map_merge);
    
    // ========================================================================
    // Channel/Concurrency functions (for structured concurrency)
    // ========================================================================
    
    // Channel creation
    registerBuiltin("channel", stdlib::Channel::channel);
    registerBuiltin("channel_buffered", stdlib::Channel::channel_buffered);
    
    // Message passing
    registerBuiltin("message", stdlib::Channel::message);
    registerBuiltin("unwrap", stdlib::Channel::unwrap);
    
    // Atomic operations (for thread-safe programming)
    registerBuiltin("atomic_inc", stdlib::Channel::atomic_inc);
    registerBuiltin("atomic_dec", stdlib::Channel::atomic_dec);
    registerBuiltin("cas", stdlib::Channel::cas);
    
    // Timing
    registerBuiltin("sleep_ms", stdlib::Channel::sleep_ms);
    
    // ========================================================================
    // File I/O functions
    // ========================================================================
    
    registerBuiltin("read_file", stdlib::IO::read_file);
    registerBuiltin("write_file", stdlib::IO::write_file);
    registerBuiltin("append_file", stdlib::IO::append_file);
    registerBuiltin("read_lines", stdlib::IO::read_lines);
    registerBuiltin("write_lines", stdlib::IO::write_lines);
    
    // ========================================================================
    // Filesystem functions
    // ========================================================================
    
    registerBuiltin("file_exists", stdlib::FS::file_exists);
    registerBuiltin("is_file", stdlib::FS::is_file);
    registerBuiltin("is_dir", stdlib::FS::is_dir);
    registerBuiltin("file_size", stdlib::FS::file_size);
    registerBuiltin("delete_file", stdlib::FS::delete_file);
    registerBuiltin("create_dir", stdlib::FS::create_dir);
    registerBuiltin("delete_dir", stdlib::FS::delete_dir);
    registerBuiltin("delete_dir_recursive", stdlib::FS::delete_dir_recursive);
    registerBuiltin("list_dir", stdlib::FS::list_dir);
    registerBuiltin("current_dir", stdlib::FS::current_dir);
    registerBuiltin("change_dir", stdlib::FS::change_dir);
    registerBuiltin("join_path", stdlib::FS::join_path);
    registerBuiltin("get_filename", stdlib::FS::get_filename);
    registerBuiltin("get_extension", stdlib::FS::get_extension);
    registerBuiltin("get_stem", stdlib::FS::get_stem);
    registerBuiltin("get_parent", stdlib::FS::get_parent);
    registerBuiltin("absolute_path", stdlib::FS::absolute_path);
    registerBuiltin("rename_path", stdlib::FS::rename_path);
    registerBuiltin("copy_file", stdlib::FS::copy_file);

    // ========================================================================
    // CLI functions
    // ========================================================================

    registerBuiltin("cli_args", stdlib::CLI::cli_args);
    registerBuiltin("parse_flags", stdlib::CLI::parse_flags);
    registerBuiltin("has_opt", stdlib::CLI::has_opt);
    registerBuiltin("get_opt", stdlib::CLI::get_opt);
    registerBuiltin("generate_help", stdlib::CLI::generate_help);
    registerBuiltin("cli_exit", stdlib::CLI::cli_exit);

    // ========================================================================
    // Async HTTP functions
    // ========================================================================

    registerBuiltin("http_get", stdlib::AsyncHTTP::http_get);
    registerBuiltin("http_post", stdlib::AsyncHTTP::http_post);
    registerBuiltin("http_put", stdlib::AsyncHTTP::http_put);
    registerBuiltin("http_delete", stdlib::AsyncHTTP::http_delete);

    // ========================================================================
    // Grid functions (2D array abstraction)
    // ========================================================================

    registerBuiltin("Grid.new", stdlib::Grid::grid_new);
    registerBuiltin("grid_new", [](const std::vector<Value>& args) -> Value {
        std::cerr << "[GRID_NEW] called with " << args.size() << " args" << std::endl;
        if (args.size() >= 3) {
            std::cerr << "[GRID_NEW]   args: width=" << args[0].toString()
                      << ", height=" << args[1].toString()
                      << ", default=" << args[2].toString() << std::endl;
        }
        Value result = stdlib::Grid::grid_new(args);
        std::cerr << "[GRID_NEW]   result type: " << (int)result.type() << ", isGrid: " << result.isGrid() << std::endl;
        if (result.isGrid()) {
            auto gridObj = result.gridObject();
            if (gridObj) {
                std::cerr << "[GRID_NEW]   grid: width=" << gridObj->width() << ", height=" << gridObj->height() << std::endl;
            }
        }
        return result;
    });
    registerBuiltin("Grid.from_array", stdlib::Grid::grid_from_array);
    registerBuiltin("grid_get", stdlib::Grid::grid_get);
    registerBuiltin("grid_set", stdlib::Grid::grid_set);
    registerBuiltin("grid_width", stdlib::Grid::grid_width);
    registerBuiltin("grid_height", stdlib::Grid::grid_height);
    registerBuiltin("grid_size", stdlib::Grid::grid_size);
    registerBuiltin("grid_fill", stdlib::Grid::grid_fill);
    registerBuiltin("grid_copy", stdlib::Grid::grid_copy);
    registerBuiltin("grid_row", stdlib::Grid::grid_row);
    registerBuiltin("grid_col", stdlib::Grid::grid_col);
    registerBuiltin("grid_to_array", stdlib::Grid::grid_to_array);
    registerBuiltin("grid_empty", stdlib::Grid::grid_empty);
    registerBuiltin("grid_count", stdlib::Grid::grid_count);

    // ========================================================================
    // Async runtime functions
    // ========================================================================

    // Async sleep - non-blocking sleep using event loop
    registerBuiltin("async_sleep", Async::async_sleep);
    
    // Create a resolved future with a value
    registerBuiltin("async_resolved", Async::async_resolved);
    
    // Await a future (also works as explicit await in builtins)
    registerBuiltin("async_await", Async::async_await);
    
    // Run multiple futures concurrently and wait for all
    registerBuiltin("async_all", Async::async_all);
    
    // Run multiple futures and return first to complete
    registerBuiltin("async_race", Async::async_race);
    
    // Check if a value is a future
    registerBuiltin("is_future", Async::is_future);
}

} // namespace astra
