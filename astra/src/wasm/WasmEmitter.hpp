/**
 * WasmEmitter.hpp - WebAssembly code generator for Astra
 * 
 * Provides WebAssembly compilation target for Astra programs:
 * - WAT (WebAssembly Text format) generation
 * - WASM binary generation (via external tools)
 * - JavaScript interop support
 * - Memory management for the WASM linear memory
 * 
 * Usage:
 *   WasmEmitter emitter;
 *   emitter.emitProgram(program);
 *   std::string wat = emitter.getWatString();
 *   // Compile to .wasm using wat2wasm or similar
 */

#ifndef ASTRA_WASM_EMITTER_HPP
#define ASTRA_WASM_EMITTER_HPP

#include "parser/AST.hpp"
#include <string>
#include <sstream>
#include <vector>
#include <map>
#include <stack>
#include <cstdint>

namespace astra {
namespace wasm {

/**
 * WASM value types.
 */
enum class WasmType {
    I32,    // 32-bit integer
    I64,    // 64-bit integer
    F32,    // 32-bit float
    F64,    // 64-bit float
    Void    // No return value
};

inline std::string wasmTypeToString(WasmType type) {
    switch (type) {
        case WasmType::I32: return "i32";
        case WasmType::I64: return "i64";
        case WasmType::F32: return "f32";
        case WasmType::F64: return "f64";
        case WasmType::Void: return "";
    }
    return "";
}

/**
 * WASM function signature.
 */
struct WasmFuncType {
    std::vector<WasmType> params;
    WasmType result;
    
    std::string toWat() const {
        std::string sig = "(func";
        for (auto p : params) {
            sig += " (param " + wasmTypeToString(p) + ")";
        }
        if (result != WasmType::Void) {
            sig += " (result " + wasmTypeToString(result) + ")";
        }
        sig += ")";
        return sig;
    }
};

/**
 * Local variable info for WASM functions.
 */
struct WasmLocal {
    std::string name;
    WasmType type;
    int index;
};

/**
 * WASM module builder.
 * 
 * Generates WebAssembly Text format (WAT) from Astra AST.
 */
class WasmEmitter {
public:
    WasmEmitter() {
        initRuntime();
    }
    
    /**
     * Emit a complete program to WAT.
     */
    void emitProgram(const Program& program) {
        // Start module
        out_ << "(module\n";
        
        // Emit imports
        emitImports();
        
        // Emit memory
        emitMemory();
        
        // First pass: collect function declarations
        for (const auto& stmt : program.statements) {
            std::visit([this](const auto& s) {
                using T = std::decay_t<decltype(*s)>;
                if constexpr (std::is_same_v<T, FunctionDef>) {
                    declareFunction(*s);
                }
            }, stmt);
        }
        
        // Second pass: emit function bodies
        for (const auto& stmt : program.statements) {
            emitStatement(stmt);
        }
        
        // Emit runtime functions
        emitRuntimeFunctions();
        
        // Emit main function wrapper
        emitMainWrapper();
        
        // End module
        out_ << ")\n";
    }
    
    /**
     * Get the generated WAT as a string.
     */
    std::string getWatString() const {
        return out_.str();
    }
    
    /**
     * Reset the emitter for reuse.
     */
    void reset() {
        out_.str("");
        out_.clear();
        functions_.clear();
        locals_.clear();
        nextLocalIndex_ = 0;
        currentFunctionName_.clear();
    }
    
private:
    void initRuntime() {
        // Add runtime function declarations
        runtimeFunctions_["print_i32"] = {"print_i32", {WasmType::I32}, WasmType::Void};
        runtimeFunctions_["print_f64"] = {"print_f64", {WasmType::F64}, WasmType::Void};
        runtimeFunctions_["print_str"] = {"print_str", {WasmType::I32, WasmType::I32}, WasmType::Void};
    }
    
    void emitImports() {
        out_ << "  ;; Import console.log from JavaScript\n";
        out_ << "  (import \"env\" \"print_i32\" (func $print_i32 (param i32)))\n";
        out_ << "  (import \"env\" \"print_f64\" (func $print_f64 (param f64)))\n";
        out_ << "  (import \"env\" \"print_str\" (func $print_str (param i32 i32)))\n";
        out_ << "\n";
        out_ << "  ;; JavaScript interop functions\n";
        out_ << "  (import \"js\" \"call_js\" (func $call_js (param i32 i32) (result i32)))\n";
        out_ << "  (import \"js\" \"get_js_prop\" (func $get_js_prop (param i32 i32) (result i32)))\n";
        out_ << "  (import \"js\" \"set_js_prop\" (func $set_js_prop (param i32 i32 i32)))\n";
        out_ << "  (import \"js\" \"create_js_object\" (func $create_js_object) (result i32))\n";
        out_ << "  (import \"js\" \"create_js_array\" (func $create_js_array (param i32) (result i32)))\n";
        out_ << "  (import \"js\" \"js_to_string\" (func $js_to_string (param i32) (result i32 i32)))\n";
        out_ << "  (import \"js\" \"string_to_js\" (func $string_to_js (param i32 i32) (result i32)))\n";
        out_ << "\n";
    }
    
    void emitMemory() {
        out_ << "  ;; Memory for heap and strings\n";
        out_ << "  (memory $memory 1)  ;; 1 page = 64KB\n";
        out_ << "  (export \"memory\" (memory $memory))\n";
        out_ << "\n";
        
        // Global heap pointer
        out_ << "  ;; Heap management\n";
        out_ << "  (global $heap_ptr (mut i32) (i32.const 1024))  ;; Start heap after string data\n";
        out_ << "\n";
    }
    
    void declareFunction(const FunctionDef& func) {
        WasmFuncType sig;
        for (const auto& param : func.parameters) {
            sig.params.push_back(astraTypeToWasm(param.type.name));
        }
        sig.result = func.returnType ? astraTypeToWasm(func.returnType->name) : WasmType::Void;
        functions_[func.name] = sig;
    }
    
    void emitStatement(const Stmt& stmt) {
        std::visit([this](const auto& s) {
            using T = std::decay_t<decltype(*s)>;
            
            if constexpr (std::is_same_v<T, FunctionDef>) {
                emitFunctionDef(*s);
            } else if constexpr (std::is_same_v<T, LetStmt>) {
                emitLetStmt(*s);
            } else if constexpr (std::is_same_v<T, VarStmt>) {
                emitVarStmt(*s);
            } else if constexpr (std::is_same_v<T, ReturnStmt>) {
                emitReturnStmt(*s);
            } else if constexpr (std::is_same_v<T, PrintStmt>) {
                emitPrintStmt(*s);
            } else if constexpr (std::is_same_v<T, ExprStmt>) {
                emitExprStmt(*s);
            } else if constexpr (std::is_same_v<T, IfStmt>) {
                emitIfStmt(*s);
            } else if constexpr (std::is_same_v<T, WhileStmt>) {
                emitWhileStmt(*s);
            } else if constexpr (std::is_same_v<T, ForStmt>) {
                emitForStmt(*s);
            }
            // Other statement types are not directly emitted at top level
        }, stmt);
    }
    
    void emitFunctionDef(const FunctionDef& func) {
        currentFunctionName_ = func.name;
        locals_.clear();
        nextLocalIndex_ = 0;
        
        out_ << "  (func $" << func.name;
        
        // Parameters
        for (const auto& param : func.parameters) {
            WasmType type = astraTypeToWasm(param.type.name);
            out_ << " (param $" << param.name << " " << wasmTypeToString(type) << ")";
            locals_[param.name] = {param.name, type, nextLocalIndex_++};
        }
        
        // Return type
        if (func.returnType) {
            WasmType type = astraTypeToWasm(func.returnType->name);
            if (type != WasmType::Void) {
                out_ << " (result " << wasmTypeToString(type) << ")";
            }
        }
        
        out_ << "\n";
        
        // Collect local variables from body
        collectLocals(*func.body);
        
        // Emit local declarations
        for (const auto& [name, local] : locals_) {
            if (local.index >= static_cast<int>(func.parameters.size())) {
                out_ << "    (local $" << name << " " << wasmTypeToString(local.type) << ")\n";
            }
        }
        
        // Emit body
        for (const auto& stmt : func.body->statements) {
            emitStatementInFunction(stmt);
        }
        
        out_ << "  )\n";
        out_ << "  (export \"" << func.name << "\" (func $" << func.name << "))\n";
        out_ << "\n";
        
        currentFunctionName_.clear();
    }
    
    void collectLocals(const BlockStmt& block) {
        for (const auto& stmt : block.statements) {
            std::visit([this](const auto& s) {
                using T = std::decay_t<decltype(*s)>;
                
                if constexpr (std::is_same_v<T, LetStmt>) {
                    WasmType type = s->typeAnnotation ? 
                                   astraTypeToWasm(s->typeAnnotation->name) : 
                                   WasmType::F64;  // Default to f64
                    locals_[s->name] = {s->name, type, nextLocalIndex_++};
                } else if constexpr (std::is_same_v<T, VarStmt>) {
                    WasmType type = s->typeAnnotation ? 
                                   astraTypeToWasm(s->typeAnnotation->name) : 
                                   WasmType::F64;
                    locals_[s->name] = {s->name, type, nextLocalIndex_++};
                } else if constexpr (std::is_same_v<T, ForStmt>) {
                    locals_[s->variable] = {s->variable, WasmType::I64, nextLocalIndex_++};
                    if (s->body) collectLocals(*s->body);
                } else if constexpr (std::is_same_v<T, IfStmt>) {
                    if (s->thenBranch) collectLocals(*s->thenBranch);
                    if (s->elseBranch) {
                        std::visit([this](const auto& branch) {
                            using BT = std::decay_t<decltype(branch)>;
                            if constexpr (std::is_same_v<BT, AstPtr<BlockStmt>>) {
                                collectLocals(*branch);
                            }
                        }, *s->elseBranch);
                    }
                } else if constexpr (std::is_same_v<T, WhileStmt>) {
                    if (s->body) collectLocals(*s->body);
                }
            }, stmt);
        }
    }
    
    void emitStatementInFunction(const Stmt& stmt) {
        std::visit([this](const auto& s) {
            using T = std::decay_t<decltype(*s)>;
            
            if constexpr (std::is_same_v<T, LetStmt>) {
                emitLetStmt(*s);
            } else if constexpr (std::is_same_v<T, VarStmt>) {
                emitVarStmt(*s);
            } else if constexpr (std::is_same_v<T, AssignStmt>) {
                emitAssignStmt(*s);
            } else if constexpr (std::is_same_v<T, ReturnStmt>) {
                emitReturnStmt(*s);
            } else if constexpr (std::is_same_v<T, PrintStmt>) {
                emitPrintStmt(*s);
            } else if constexpr (std::is_same_v<T, ExprStmt>) {
                emitExprStmt(*s);
            } else if constexpr (std::is_same_v<T, IfStmt>) {
                emitIfStmt(*s);
            } else if constexpr (std::is_same_v<T, WhileStmt>) {
                emitWhileStmt(*s);
            } else if constexpr (std::is_same_v<T, ForStmt>) {
                emitForStmt(*s);
            } else if constexpr (std::is_same_v<T, BreakStmt>) {
                out_ << "    br $break\n";
            } else if constexpr (std::is_same_v<T, ContinueStmt>) {
                out_ << "    br $continue\n";
            }
        }, stmt);
    }
    
    void emitLetStmt(const LetStmt& stmt) {
        out_ << "    ;; let " << stmt.name << "\n";
        emitExpression(stmt.initializer);
        out_ << "    local.set $" << stmt.name << "\n";
    }
    
    void emitVarStmt(const VarStmt& stmt) {
        out_ << "    ;; var " << stmt.name << "\n";
        emitExpression(stmt.initializer);
        out_ << "    local.set $" << stmt.name << "\n";
    }
    
    void emitAssignStmt(const AssignStmt& stmt) {
        emitExpression(stmt.value);
        out_ << "    local.set $" << stmt.name << "\n";
    }
    
    void emitReturnStmt(const ReturnStmt& stmt) {
        if (stmt.value) {
            emitExpression(*stmt.value);
        }
        out_ << "    return\n";
    }
    
    void emitPrintStmt(const PrintStmt& stmt) {
        // For now, assume numeric output
        emitExpression(stmt.value);
        // Determine type and call appropriate print function
        out_ << "    call $print_f64\n";
    }
    
    void emitExprStmt(const ExprStmt& stmt) {
        emitExpression(stmt.expression);
        out_ << "    drop\n";  // Discard the result
    }
    
    void emitIfStmt(const IfStmt& stmt) {
        out_ << "    ;; if\n";
        emitExpression(stmt.condition);
        out_ << "    if\n";
        
        for (const auto& s : stmt.thenBranch->statements) {
            emitStatementInFunction(s);
        }
        
        if (stmt.elseBranch) {
            out_ << "    else\n";
            std::visit([this](const auto& branch) {
                using T = std::decay_t<decltype(branch)>;
                if constexpr (std::is_same_v<T, AstPtr<BlockStmt>>) {
                    for (const auto& s : branch->statements) {
                        emitStatementInFunction(s);
                    }
                } else if constexpr (std::is_same_v<T, AstPtr<IfStmt>>) {
                    // Nested if-else
                    const Stmt nested = branch;
                    emitStatementInFunction(nested);
                }
            }, *stmt.elseBranch);
        }
        
        out_ << "    end\n";
    }
    
    void emitWhileStmt(const WhileStmt& stmt) {
        out_ << "    ;; while\n";
        out_ << "    block $break\n";
        out_ << "    loop $continue\n";
        
        emitExpression(stmt.condition);
        out_ << "    i32.eqz\n";
        out_ << "    br_if $break\n";
        
        for (const auto& s : stmt.body->statements) {
            emitStatementInFunction(s);
        }
        
        out_ << "    br $continue\n";
        out_ << "    end\n";
        out_ << "    end\n";
    }
    
    void emitForStmt(const ForStmt& stmt) {
        out_ << "    ;; for " << stmt.variable << " in iterable\n";
        
        // For range-based iteration, we assume the iterable is a range
        // This generates a simple counter loop
        out_ << "    ;; Initialize loop variable\n";
        out_ << "    i64.const 0\n";
        out_ << "    local.set $" << stmt.variable << "\n";
        
        out_ << "    block $break\n";
        out_ << "    loop $continue\n";
        
        // Emit body
        for (const auto& s : stmt.body->statements) {
            emitStatementInFunction(s);
        }
        
        // Increment loop variable
        out_ << "    local.get $" << stmt.variable << "\n";
        out_ << "    i64.const 1\n";
        out_ << "    i64.add\n";
        out_ << "    local.set $" << stmt.variable << "\n";
        
        // Check condition (simplified: loop 10 times by default)
        // In a full implementation, this would use the actual range bounds
        out_ << "    local.get $" << stmt.variable << "\n";
        out_ << "    i64.const 10\n";  // Placeholder bound
        out_ << "    i64.lt_s\n";
        out_ << "    br_if $continue\n";
        
        out_ << "    end\n";
        out_ << "    end\n";
    }
    
    void emitExpression(const Expr& expr) {
        std::visit([this](const auto& e) {
            using T = std::decay_t<decltype(*e)>;
            
            if constexpr (std::is_same_v<T, IntLiteralExpr>) {
                out_ << "    i64.const " << e->value << "\n";
            } else if constexpr (std::is_same_v<T, FloatLiteralExpr>) {
                out_ << "    f64.const " << e->value << "\n";
            } else if constexpr (std::is_same_v<T, BoolLiteralExpr>) {
                out_ << "    i32.const " << (e->value ? 1 : 0) << "\n";
            } else if constexpr (std::is_same_v<T, IdentifierExpr>) {
                out_ << "    local.get $" << e->name << "\n";
            } else if constexpr (std::is_same_v<T, BinaryExpr>) {
                emitBinaryExpr(*e);
            } else if constexpr (std::is_same_v<T, UnaryExpr>) {
                emitUnaryExpr(*e);
            } else if constexpr (std::is_same_v<T, CallExpr>) {
                emitCallExpr(*e);
            } else if constexpr (std::is_same_v<T, GroupExpr>) {
                emitExpression(e->inner);
            } else {
                out_ << "    ;; (unsupported expression type)\n";
                out_ << "    f64.const 0\n";
            }
        }, expr);
    }
    
    void emitBinaryExpr(const BinaryExpr& expr) {
        emitExpression(expr.left);
        emitExpression(expr.right);
        
        // Assume f64 for now
        switch (expr.op) {
            case BinaryOp::Add: out_ << "    f64.add\n"; break;
            case BinaryOp::Sub: out_ << "    f64.sub\n"; break;
            case BinaryOp::Mul: out_ << "    f64.mul\n"; break;
            case BinaryOp::Div: out_ << "    f64.div\n"; break;
            case BinaryOp::Mod: 
                // WASM doesn't have f64 mod, need to implement
                out_ << "    ;; mod (not directly supported)\n";
                break;
            case BinaryOp::Eq: out_ << "    f64.eq\n"; break;
            case BinaryOp::NotEq: out_ << "    f64.ne\n"; break;
            case BinaryOp::Lt: out_ << "    f64.lt\n"; break;
            case BinaryOp::LtEq: out_ << "    f64.le\n"; break;
            case BinaryOp::Gt: out_ << "    f64.gt\n"; break;
            case BinaryOp::GtEq: out_ << "    f64.ge\n"; break;
            case BinaryOp::And: out_ << "    i32.and\n"; break;
            case BinaryOp::Or: out_ << "    i32.or\n"; break;
        }
    }
    
    void emitUnaryExpr(const UnaryExpr& expr) {
        emitExpression(expr.operand);
        
        switch (expr.op) {
            case UnaryOp::Neg: out_ << "    f64.neg\n"; break;
            case UnaryOp::Not: out_ << "    i32.eqz\n"; break;
        }
    }
    
    void emitCallExpr(const CallExpr& expr) {
        // Emit arguments
        for (const auto& arg : expr.arguments) {
            emitExpression(arg);
        }
        
        // Get function name
        if (auto* id = std::get_if<AstPtr<IdentifierExpr>>(&expr.callee)) {
            out_ << "    call $" << (*id)->name << "\n";
        }
    }
    
    void emitRuntimeFunctions() {
        out_ << "  ;; Runtime helper functions\n";
        
        // Memory allocation
        out_ << "  (func $alloc (param $size i32) (result i32)\n";
        out_ << "    (local $ptr i32)\n";
        out_ << "    global.get $heap_ptr\n";
        out_ << "    local.set $ptr\n";
        out_ << "    global.get $heap_ptr\n";
        out_ << "    local.get $size\n";
        out_ << "    i32.add\n";
        out_ << "    global.set $heap_ptr\n";
        out_ << "    local.get $ptr\n";
        out_ << "  )\n\n";
    }
    
    void emitMainWrapper() {
        // If there's a main function, export it as _start
        if (functions_.find("main") != functions_.end()) {
            out_ << "  (func $_start\n";
            out_ << "    call $main\n";
            out_ << "    drop\n";
            out_ << "  )\n";
            out_ << "  (export \"_start\" (func $_start))\n";
        }
        
        // Export JavaScript interop functions
        out_ << "\n";
        out_ << "  ;; Export JavaScript interop helpers\n";
        out_ << "  (func $js_call (param $obj i32) (param $method i32) (result i32)\n";
        out_ << "    local.get $obj\n";
        out_ << "    local.get $method\n";
        out_ << "    call $call_js\n";
        out_ << "  )\n";
        out_ << "  (export \"js_call\" (func $js_call))\n";
        out_ << "\n";
        out_ << "  (func $js_get_prop (param $obj i32) (param $prop i32) (result i32)\n";
        out_ << "    local.get $obj\n";
        out_ << "    local.get $prop\n";
        out_ << "    call $get_js_prop\n";
        out_ << "  )\n";
        out_ << "  (export \"js_get_prop\" (func $js_get_prop))\n";
        out_ << "\n";
        out_ << "  (func $js_set_prop (param $obj i32) (param $prop i32) (param $value i32)\n";
        out_ << "    local.get $obj\n";
        out_ << "    local.get $prop\n";
        out_ << "    local.get $value\n";
        out_ << "    call $set_js_prop\n";
        out_ << "  )\n";
        out_ << "  (export \"js_set_prop\" (func $js_set_prop))\n";
    }
    
    /**
     * Convert Astra type name to WASM type.
     * Returns F64 as fallback for unknown types with a warning.
     */
    WasmType astraTypeToWasm(const std::string& typeName) {
        if (typeName == "int") return WasmType::I64;
        if (typeName == "float") return WasmType::F64;
        if (typeName == "bool") return WasmType::I32;
        if (typeName == "string") return WasmType::I32;  // String pointer
        if (typeName == "none") return WasmType::Void;
        
        // For unknown types, default to F64 (most flexible numeric type)
        // TODO(wasm-types): Add user-defined type handling (structs, classes, traits)
        // Implementation approach:
        //   1. Maintain a type registry mapping Astra types to WASM struct types
        //   2. For struct/class types, return I32 (pointer to linear memory)
        //   3. Generate WASM struct definitions in the type section
        // Note: User-defined types work in interpreter mode.
        return WasmType::F64;
    }
    
    std::ostringstream out_;
    std::map<std::string, WasmFuncType> functions_;
    std::map<std::string, WasmFuncType> runtimeFunctions_;
    std::map<std::string, WasmLocal> locals_;
    int nextLocalIndex_ = 0;
    std::string currentFunctionName_;
};

} // namespace wasm
} // namespace astra

#endif // ASTRA_WASM_EMITTER_HPP
