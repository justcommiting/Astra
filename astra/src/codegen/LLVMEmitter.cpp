/**
 * LLVMEmitter.cpp - LLVM IR code generation for Astra
 * 
 * Generates LLVM IR from the AST. Supports:
 * - Integer math
 * - Branching
 * - Function calls
 * - Returning values
 * 
 * When LLVM is available (ASTRA_HAS_LLVM defined), uses the LLVM C++ API.
 * When LLVM is not available, provides a stub implementation.
 */

#include "parser/AST.hpp"
#include "debug/DebugLogger.hpp"
#include "error/ErrorReporter.hpp"
#include <string>
#include <memory>
#include <iostream>
#include <unordered_map>
#include <sstream>
#include <stdexcept>
#include <vector>

#ifdef ASTRA_HAS_LLVM
#include "codegen/LLVMSuppress.hpp"
ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Verifier.h>
#include <llvm/IR/Function.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Intrinsics.h>
#include <llvm/Support/raw_ostream.h>
ASTRA_LLVM_SUPPRESS_WARNINGS_END
#endif

namespace astra {

/**
 * LLVM IR emitter for code generation.
 */
class LLVMEmitter {
public:
#ifdef ASTRA_HAS_LLVM
    LLVMEmitter(const std::string& moduleName = "astra_module")
        : context_(std::make_unique<llvm::LLVMContext>())
        , module_(std::make_unique<llvm::Module>(moduleName, *context_))
        , builder_(std::make_unique<llvm::IRBuilder<>>(*context_))
    {
        initializeBuiltins();
    }
    
    /**
     * Generate IR for an entire program.
     */
    void emitProgram(const Program& program) {
        DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, 
                  "Starting LLVM IR generation for program with " << program.statements.size() << " statements");

        // Pre-register object layouts so functions/methods can reference user-defined types
        // regardless of declaration order.
        for (const auto& stmt : program.statements) {
            if (auto* structDef = std::get_if<AstPtr<StructDef>>(&stmt)) {
                registerObjectType((*structDef)->name, (*structDef)->fields);
            } else if (auto* classDef = std::get_if<AstPtr<ClassDef>>(&stmt)) {
                registerObjectType((*classDef)->name, (*classDef)->fields);
            }
        }
        
        // Create main function
        llvm::FunctionType* mainType = llvm::FunctionType::get(
            llvm::Type::getInt32Ty(*context_),
            false
        );
        
        llvm::Function* mainFunc = llvm::Function::Create(
            mainType,
            llvm::Function::ExternalLinkage,
            "main",
            module_.get()
        );
        
        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
                  "Created main function entry point");
        
        llvm::BasicBlock* entry = llvm::BasicBlock::Create(*context_, "entry", mainFunc);
        builder_->SetInsertPoint(entry);
        
        // Set current function for variable allocation
        currentFunction_ = mainFunc;
        namedValues_.clear();
        
        // Emit all statements
        for (const auto& stmt : program.statements) {
            emitStatement(stmt);
        }
        
        // Return 0 from main
        builder_->CreateRet(llvm::ConstantInt::get(*context_, llvm::APInt(32, 0)));
        
        DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, 
                  "Completed LLVM IR generation");
    }
    
    /**
     * Emit a function definition.
     */
    void emitFunction(const FunctionDef& func) {
        DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen,
                  "Generating IR for function: " << func.name << " with " << func.parameters.size() << " parameters");

        // Save the current context (outer scope)
        auto savedNamedValues = namedValues_;
        auto savedObjectTypes = variableObjectTypes_;
        auto savedInsertPoint = builder_->saveIP();
        llvm::Function* savedFunction = currentFunction_;
        llvm::Value* savedSelf = currentSelf_;
        auto savedSelfType = currentSelfType_;

        // Determine parameter types
        std::vector<llvm::Type*> paramTypes;
        for (const auto& param : func.parameters) {
            paramTypes.push_back(getLLVMType(param.type.name));
            DEBUG_LOG(DebugLevel::Trace, DebugCategory::Codegen,
                      "  Parameter: " << param.name << " : " << param.type.name);
        }

        // Determine return type
        llvm::Type* returnType = func.returnType
            ? getLLVMType(func.returnType->name)
            : llvm::Type::getVoidTy(*context_);

        DEBUG_LOG(DebugLevel::Trace, DebugCategory::Codegen,
                  "  Return type: " << (func.returnType ? func.returnType->name : "void"));

        // Create function type
        llvm::FunctionType* funcType = llvm::FunctionType::get(returnType, paramTypes, false);

        // Create function
        llvm::Function* function = llvm::Function::Create(
            funcType,
            llvm::Function::ExternalLinkage,
            func.name,
            module_.get()
        );

        // Name parameters
        size_t idx = 0;
        for (auto& arg : function->args()) {
            arg.setName(func.parameters[idx++].name);
        }

        // Create entry block
        llvm::BasicBlock* entry = llvm::BasicBlock::Create(*context_, "entry", function);
        builder_->SetInsertPoint(entry);

        // Store parameters in symbol table
        currentFunction_ = function;
        namedValues_.clear();
        variableObjectTypes_.clear();
        currentSelf_ = nullptr;
        currentSelfType_.clear();

        size_t paramTypeIdx = 0;
        for (auto& arg : function->args()) {
            llvm::AllocaInst* alloca = createEntryBlockAlloca(function, arg.getName().str(), arg.getType());
            builder_->CreateStore(&arg, alloca);
            namedValues_[arg.getName().str()] = alloca;
            if (paramTypeIdx < func.parameters.size()) {
                const std::string& declaredType = func.parameters[paramTypeIdx].type.name;
                if (objectTypes_.find(declaredType) != objectTypes_.end()) {
                    variableObjectTypes_[arg.getName().str()] = declaredType;
                }
            }
            ++paramTypeIdx;
        }

        // Emit function body
        for (const auto& stmt : func.body->statements) {
            emitStatement(stmt);
        }

        // Add implicit return if needed
        if (!builder_->GetInsertBlock()->getTerminator()) {
            if (returnType->isVoidTy()) {
                builder_->CreateRetVoid();
            } else {
                builder_->CreateRet(llvm::Constant::getNullValue(returnType));
            }
        }

        // Verify function
        llvm::verifyFunction(*function);

        // Restore the outer scope's context
        namedValues_ = savedNamedValues;
        variableObjectTypes_ = savedObjectTypes;
        currentSelf_ = savedSelf;
        currentSelfType_ = savedSelfType;
        currentFunction_ = savedFunction;
        builder_->restoreIP(savedInsertPoint);
    }
    
    /**
     * Get the generated IR as a string.
     */
    std::string getIRString() const {
        std::string str;
        llvm::raw_string_ostream os(str);
        module_->print(os, nullptr);
        return str;
    }
    
    /**
     * Get the LLVM module.
     */
    llvm::Module* getModule() { return module_.get(); }
    
    /**
     * Take ownership of the LLVM context (for JIT).
     */
    std::unique_ptr<llvm::LLVMContext> takeContext() { return std::move(context_); }
    
    /**
     * Take ownership of the LLVM module (for JIT).
     */
    std::unique_ptr<llvm::Module> takeModule() { return std::move(module_); }

    /**
     * Verify the module and return true if valid.
     */
    bool verify(std::string& outError) {
        llvm::raw_string_ostream os(outError);
        return !llvm::verifyModule(*module_, &os);
    }

    bool hasErrors() const {
        return !errors_.empty();
    }

    const std::vector<AstraError>& getErrors() const {
        return errors_;
    }

    /**
     * Get the module for verification (const access).
     */
    const llvm::Module& getModule() const { return *module_; }

    /**
     * Print the module IR to a string (for debugging).
     */
    std::string printModule() const {
        std::string result;
        llvm::raw_string_ostream os(result);
        module_->print(os, nullptr);
        return result;
    }

    friend std::pair<std::unique_ptr<llvm::LLVMContext>, std::unique_ptr<llvm::Module>>
    generateIR(const Program& program, const std::string& moduleName);

private:
    std::unique_ptr<llvm::LLVMContext> context_;
    std::unique_ptr<llvm::Module> module_;
    std::unique_ptr<llvm::IRBuilder<>> builder_;
    std::unordered_map<std::string, llvm::AllocaInst*> namedValues_;
    llvm::Function* currentFunction_ = nullptr;
    llvm::Function* printFunc_ = nullptr;
    
    // Region-based memory management functions
    llvm::Function* regionCreateFunc_ = nullptr;
    llvm::Function* regionDestroyFunc_ = nullptr;
    llvm::Function* regionAllocFunc_ = nullptr;
    llvm::Function* stringFromCstrFunc_ = nullptr;
    llvm::Function* stringFromIntFunc_ = nullptr;
    llvm::Function* stringFromFloatFunc_ = nullptr;
    llvm::Function* stringFromBoolFunc_ = nullptr;
    llvm::Function* stringConcatFunc_ = nullptr;
    llvm::Function* stringDataFunc_ = nullptr;
    llvm::Function* stringLenFunc_ = nullptr;
    llvm::Function* getGlobalRegionFunc_ = nullptr;

    // Grid functions
    llvm::Function* gridNewFunc_ = nullptr;
    llvm::Function* gridDestroyFunc_ = nullptr;
    llvm::Function* gridWidthFunc_ = nullptr;
    llvm::Function* gridHeightFunc_ = nullptr;
    llvm::Function* gridGetFunc_ = nullptr;
    llvm::Function* gridSetFunc_ = nullptr;
    llvm::Function* gridCountFunc_ = nullptr;

    // Array/map runtime functions
    llvm::Function* arrayNewFunc_ = nullptr;
    llvm::Function* arrayLenFunc_ = nullptr;
    llvm::Function* arrayGetFunc_ = nullptr;
    llvm::Function* arraySetFunc_ = nullptr;
    llvm::Function* arrayPushFunc_ = nullptr;
    llvm::Function* mapNewFunc_ = nullptr;
    llvm::Function* mapGetFunc_ = nullptr;
    llvm::Function* mapSetFunc_ = nullptr;
    llvm::Function* abortFunc_ = nullptr;
    
    // Current region for allocations
    llvm::Value* currentRegion_ = nullptr;
    
    // AstraString struct type: { i8* data, i64 len, i8* owner }
    llvm::StructType* astraStringType_ = nullptr;

    struct ObjectTypeInfo {
        llvm::StructType* structType = nullptr;
        std::vector<llvm::Type*> fieldTypes;
        std::unordered_map<std::string, size_t> fieldIndices;
        std::vector<std::string> fieldOrder;
    };

    std::unordered_map<std::string, ObjectTypeInfo> objectTypes_;
    llvm::Value* currentSelf_ = nullptr;
    std::string currentSelfType_;
    std::unordered_map<std::string, std::string> variableObjectTypes_;
    
    // Loop context for break/continue support
    struct LoopContext {
        llvm::BasicBlock* exitBlock;      // Where break jumps to
        llvm::BasicBlock* continueBlock;  // Where continue jumps to
    };
    std::vector<LoopContext> loopStack_;
    std::vector<AstraError> errors_;

    void reportError(const std::string& message, const SourceLocation& location = SourceLocation()) {
        errors_.emplace_back(ErrorSeverity::Error, ErrorCategory::Semantic, message, location);

        llvm::errs() << "Error: " << message;
        if (location.line > 0) {
            llvm::errs() << " at line " << location.line << ", column " << location.column;
        }
        if (!location.filename.empty()) {
            llvm::errs() << " in " << location.filename;
        }
        llvm::errs() << "\n";
    }
    
    void initializeBuiltins() {
        llvm::Type* ptrTy = llvm::PointerType::get(*context_, 0);
        llvm::Type* i32Ty = llvm::Type::getInt32Ty(*context_);
        llvm::Type* i64Ty = llvm::Type::getInt64Ty(*context_);
        llvm::Type* doubleTy = llvm::Type::getDoubleTy(*context_);
        
        // Define AstraString struct type: { i8* data, i64 len, i8* owner }
        astraStringType_ = llvm::StructType::create(*context_, {ptrTy, i64Ty, ptrTy}, "AstraString");
        
        // Declare printf
        std::vector<llvm::Type*> printfArgs = { ptrTy };
        llvm::FunctionType* printfType = llvm::FunctionType::get(
            i32Ty,
            printfArgs,
            true  // varargs
        );
        printFunc_ = llvm::Function::Create(
            printfType,
            llvm::Function::ExternalLinkage,
            "printf",
            module_.get()
        );

        // Declare abort: () -> void
        llvm::FunctionType* abortType = llvm::FunctionType::get(
            llvm::Type::getVoidTy(*context_), {}, false);
        abortFunc_ = llvm::Function::Create(
            abortType,
            llvm::Function::ExternalLinkage,
            "abort",
            module_.get()
        );
        
        // Declare astra_region_create: () -> ptr
        llvm::FunctionType* regionCreateType = llvm::FunctionType::get(ptrTy, {}, false);
        regionCreateFunc_ = llvm::Function::Create(
            regionCreateType,
            llvm::Function::ExternalLinkage,
            "astra_region_create",
            module_.get()
        );
        
        // Declare astra_region_destroy: (ptr) -> void
        llvm::FunctionType* regionDestroyType = llvm::FunctionType::get(
            llvm::Type::getVoidTy(*context_), {ptrTy}, false);
        regionDestroyFunc_ = llvm::Function::Create(
            regionDestroyType,
            llvm::Function::ExternalLinkage,
            "astra_region_destroy",
            module_.get()
        );

        // Declare astra_region_alloc: (ptr region, i64 size) -> ptr
        llvm::FunctionType* regionAllocType = llvm::FunctionType::get(ptrTy, {ptrTy, i64Ty}, false);
        regionAllocFunc_ = llvm::Function::Create(
            regionAllocType,
            llvm::Function::ExternalLinkage,
            "astra_region_alloc",
            module_.get()
        );
        
        // Declare astra_get_global_region: () -> ptr
        llvm::FunctionType* getGlobalRegionType = llvm::FunctionType::get(ptrTy, {}, false);
        getGlobalRegionFunc_ = llvm::Function::Create(
            getGlobalRegionType,
            llvm::Function::ExternalLinkage,
            "astra_get_global_region",
            module_.get()
        );
        
        // Declare astra_string_from_cstr: (ptr region, ptr cstr) -> ptr AstraString
        llvm::FunctionType* stringFromCstrType = llvm::FunctionType::get(ptrTy, {ptrTy, ptrTy}, false);
        stringFromCstrFunc_ = llvm::Function::Create(
            stringFromCstrType,
            llvm::Function::ExternalLinkage,
            "astra_string_from_cstr",
            module_.get()
        );
        
        // Declare astra_string_from_int: (ptr region, i64 value) -> ptr AstraString
        llvm::FunctionType* stringFromIntType = llvm::FunctionType::get(ptrTy, {ptrTy, i64Ty}, false);
        stringFromIntFunc_ = llvm::Function::Create(
            stringFromIntType,
            llvm::Function::ExternalLinkage,
            "astra_string_from_int",
            module_.get()
        );
        
        // Declare astra_string_from_float: (ptr region, double value) -> ptr AstraString
        llvm::FunctionType* stringFromFloatType = llvm::FunctionType::get(ptrTy, {ptrTy, doubleTy}, false);
        stringFromFloatFunc_ = llvm::Function::Create(
            stringFromFloatType,
            llvm::Function::ExternalLinkage,
            "astra_string_from_float",
            module_.get()
        );
        
        // Declare astra_string_from_bool: (ptr region, i32 value) -> ptr AstraString
        llvm::FunctionType* stringFromBoolType = llvm::FunctionType::get(ptrTy, {ptrTy, i32Ty}, false);
        stringFromBoolFunc_ = llvm::Function::Create(
            stringFromBoolType,
            llvm::Function::ExternalLinkage,
            "astra_string_from_bool",
            module_.get()
        );
        
        // Declare astra_string_concat: (ptr region, ptr left, ptr right) -> ptr AstraString
        llvm::FunctionType* stringConcatType = llvm::FunctionType::get(ptrTy, {ptrTy, ptrTy, ptrTy}, false);
        stringConcatFunc_ = llvm::Function::Create(
            stringConcatType,
            llvm::Function::ExternalLinkage,
            "astra_string_concat",
            module_.get()
        );
        
        // Declare astra_string_data: (ptr AstraString) -> ptr
        llvm::FunctionType* stringDataType = llvm::FunctionType::get(ptrTy, {ptrTy}, false);
        stringDataFunc_ = llvm::Function::Create(
            stringDataType,
            llvm::Function::ExternalLinkage,
            "astra_string_data",
            module_.get()
        );

        // Declare astra_string_len: (ptr AstraString) -> i64
        llvm::FunctionType* stringLenType = llvm::FunctionType::get(i64Ty, {ptrTy}, false);
        stringLenFunc_ = llvm::Function::Create(
            stringLenType,
            llvm::Function::ExternalLinkage,
            "astra_string_len",
            module_.get()
        );

        // Grid functions
        // astra_grid_new: (i64 width, i64 height, i64 default) -> ptr
        llvm::FunctionType* gridNewType = llvm::FunctionType::get(ptrTy, {i64Ty, i64Ty, i64Ty}, false);
        gridNewFunc_ = llvm::Function::Create(
            gridNewType,
            llvm::Function::ExternalLinkage,
            "astra_grid_new",
            module_.get()
        );

        // astra_grid_destroy: (ptr) -> void
        llvm::FunctionType* gridDestroyType = llvm::FunctionType::get(llvm::Type::getVoidTy(*context_), {ptrTy}, false);
        gridDestroyFunc_ = llvm::Function::Create(
            gridDestroyType,
            llvm::Function::ExternalLinkage,
            "astra_grid_destroy",
            module_.get()
        );

        // astra_grid_width: (ptr) -> i64
        llvm::FunctionType* gridWidthType = llvm::FunctionType::get(i64Ty, {ptrTy}, false);
        gridWidthFunc_ = llvm::Function::Create(
            gridWidthType,
            llvm::Function::ExternalLinkage,
            "astra_grid_width",
            module_.get()
        );

        // astra_grid_height: (ptr) -> i64
        llvm::FunctionType* gridHeightType = llvm::FunctionType::get(i64Ty, {ptrTy}, false);
        gridHeightFunc_ = llvm::Function::Create(
            gridHeightType,
            llvm::Function::ExternalLinkage,
            "astra_grid_height",
            module_.get()
        );

        // astra_grid_get: (ptr, i64 x, i64 y) -> i64
        llvm::FunctionType* gridGetType = llvm::FunctionType::get(i64Ty, {ptrTy, i64Ty, i64Ty}, false);
        gridGetFunc_ = llvm::Function::Create(
            gridGetType,
            llvm::Function::ExternalLinkage,
            "astra_grid_get",
            module_.get()
        );

        // astra_grid_set: (ptr, i64 x, i64 y, i64 value) -> void
        llvm::FunctionType* gridSetType = llvm::FunctionType::get(llvm::Type::getVoidTy(*context_), {ptrTy, i64Ty, i64Ty, i64Ty}, false);
        gridSetFunc_ = llvm::Function::Create(
            gridSetType,
            llvm::Function::ExternalLinkage,
            "astra_grid_set",
            module_.get()
        );

        // astra_grid_count: (ptr, i64 value) -> i64
        llvm::FunctionType* gridCountType = llvm::FunctionType::get(i64Ty, {ptrTy, i64Ty}, false);
        gridCountFunc_ = llvm::Function::Create(
            gridCountType,
            llvm::Function::ExternalLinkage,
            "astra_grid_count",
            module_.get()
        );

        // Array functions
        llvm::FunctionType* arrayNewType = llvm::FunctionType::get(ptrTy, {}, false);
        arrayNewFunc_ = llvm::Function::Create(
            arrayNewType,
            llvm::Function::ExternalLinkage,
            "astra_array_new",
            module_.get()
        );

        llvm::FunctionType* arrayLenType = llvm::FunctionType::get(i64Ty, {ptrTy}, false);
        arrayLenFunc_ = llvm::Function::Create(
            arrayLenType,
            llvm::Function::ExternalLinkage,
            "astra_array_len",
            module_.get()
        );

        llvm::FunctionType* arrayGetType = llvm::FunctionType::get(i64Ty, {ptrTy, i64Ty}, false);
        arrayGetFunc_ = llvm::Function::Create(
            arrayGetType,
            llvm::Function::ExternalLinkage,
            "astra_array_get",
            module_.get()
        );

        llvm::FunctionType* arraySetType = llvm::FunctionType::get(llvm::Type::getVoidTy(*context_), {ptrTy, i64Ty, i64Ty}, false);
        arraySetFunc_ = llvm::Function::Create(
            arraySetType,
            llvm::Function::ExternalLinkage,
            "astra_array_set",
            module_.get()
        );

        llvm::FunctionType* arrayPushType = llvm::FunctionType::get(llvm::Type::getVoidTy(*context_), {ptrTy, i64Ty}, false);
        arrayPushFunc_ = llvm::Function::Create(
            arrayPushType,
            llvm::Function::ExternalLinkage,
            "astra_array_push",
            module_.get()
        );

        // Map functions
        llvm::FunctionType* mapNewType = llvm::FunctionType::get(ptrTy, {}, false);
        mapNewFunc_ = llvm::Function::Create(
            mapNewType,
            llvm::Function::ExternalLinkage,
            "astra_map_new",
            module_.get()
        );

        llvm::FunctionType* mapGetType = llvm::FunctionType::get(i64Ty, {ptrTy, ptrTy}, false);
        mapGetFunc_ = llvm::Function::Create(
            mapGetType,
            llvm::Function::ExternalLinkage,
            "astra_map_get",
            module_.get()
        );

        llvm::FunctionType* mapSetType = llvm::FunctionType::get(llvm::Type::getVoidTy(*context_), {ptrTy, ptrTy, i64Ty}, false);
        mapSetFunc_ = llvm::Function::Create(
            mapSetType,
            llvm::Function::ExternalLinkage,
            "astra_map_set",
            module_.get()
        );
    }
    
    llvm::Type* getLLVMType(const std::string& typeName) {
        if (typeName == "int") return llvm::Type::getInt64Ty(*context_);
        if (typeName == "float") return llvm::Type::getDoubleTy(*context_);
        if (typeName == "bool") return llvm::Type::getInt1Ty(*context_);
        if (typeName == "string") return llvm::PointerType::get(*context_, 0);  // ptr to AstraString
        if (typeName == "array") return llvm::PointerType::get(*context_, 0);  // ptr to array data
        auto it = objectTypes_.find(typeName);
        if (it != objectTypes_.end() && it->second.structType) {
            return llvm::PointerType::get(*context_, 0);
        }
        return llvm::Type::getInt64Ty(*context_);  // Default to int
    }
    
    llvm::AllocaInst* createEntryBlockAlloca(llvm::Function* func, 
                                               const std::string& name,
                                               llvm::Type* type) {
        llvm::IRBuilder<> tmpBuilder(&func->getEntryBlock(), 
                                      func->getEntryBlock().begin());
        return tmpBuilder.CreateAlloca(type, nullptr, name);
    }
    
    /**
     * Get the current region for allocations.
     * Returns the current scope's region, or the global region if none.
     */
    llvm::Value* getCurrentRegion() {
        if (currentRegion_) {
            return currentRegion_;
        }
        // Fall back to global region
        return builder_->CreateCall(getGlobalRegionFunc_, {}, "global_region");
    }
    
    /**
     * Convert a value to an AstraString pointer.
     * Uses region-based allocation for memory safety.
     */
    llvm::Value* convertToAstraString(llvm::Value* value) {
        llvm::Type* type = value->getType();
        llvm::Value* region = getCurrentRegion();
        
        // If already a pointer (AstraString*), return as-is
        if (type->isPointerTy()) {
            return value;
        }
        
        if (type->isIntegerTy(1)) {
            // Boolean: convert using astra_string_from_bool
            llvm::Value* boolAsInt = builder_->CreateZExt(value, llvm::Type::getInt32Ty(*context_));
            return builder_->CreateCall(stringFromBoolFunc_, {region, boolAsInt}, "boolstr");
        } else if (type->isIntegerTy(64)) {
            // Integer: convert using astra_string_from_int
            return builder_->CreateCall(stringFromIntFunc_, {region, value}, "intstr");
        } else if (type->isDoubleTy()) {
            // Float: convert using astra_string_from_float
            return builder_->CreateCall(stringFromFloatFunc_, {region, value}, "floatstr");
        } else {
            // Unknown type: return empty string
            llvm::Value* emptyStr = builder_->CreateGlobalString("");
            return builder_->CreateCall(stringFromCstrFunc_, {region, emptyStr}, "emptystr");
        }
    }
    
    /**
     * Concatenate two values as strings.
     * Uses region-based allocation for memory safety.
     */
    llvm::Value* concatenateStrings(llvm::Value* left, llvm::Value* right) {
        llvm::Value* region = getCurrentRegion();
        llvm::Value* leftStr = convertToAstraString(left);
        llvm::Value* rightStr = convertToAstraString(right);
        return builder_->CreateCall(stringConcatFunc_, {region, leftStr, rightStr}, "concatstr");
    }
    
    /**
     * Get the C string data from an AstraString for printing.
     */
    llvm::Value* getStringData(llvm::Value* astraStr) {
        return builder_->CreateCall(stringDataFunc_, {astraStr}, "strdata");
    }
    
    /**
     * Convert a value to boolean (i1).
     * Returns the value as-is if already i1, otherwise compares to zero.
     */
    llvm::Value* convertToBool(llvm::Value* value) {
        if (value->getType()->isIntegerTy(1)) {
            return value;
        }
        return builder_->CreateICmpNE(
            value, llvm::ConstantInt::get(value->getType(), 0), "tobool");
    }
    
    /**
     * Convert a value to double for float operations.
     * Handles bool -> i64 -> double conversion.
     */
    llvm::Value* convertToDouble(llvm::Value* value) {
        if (value->getType()->isDoubleTy()) {
            return value;
        }
        llvm::Value* intVal = value;
        if (value->getType()->isIntegerTy(1)) {
            // Bool to i64 first
            intVal = builder_->CreateZExt(value, llvm::Type::getInt64Ty(*context_));
        }
        return builder_->CreateSIToFP(intVal, llvm::Type::getDoubleTy(*context_));
    }

    llvm::Value* convertToInt64(llvm::Value* value, const SourceLocation& location) {
        if (value->getType()->isIntegerTy(64)) {
            return value;
        }
        if (value->getType()->isIntegerTy(1)) {
            return builder_->CreateZExt(value, llvm::Type::getInt64Ty(*context_));
        }
        if (value->getType()->isDoubleTy()) {
            return builder_->CreateFPToSI(value, llvm::Type::getInt64Ty(*context_));
        }

        reportError("Cannot convert value to int for LLVM array/map operations", location);
        return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
    }

    void emitBoundsError(const SourceLocation& location, llvm::Value* index, llvm::Value* length) {
        const std::string file = location.filename.empty() ? "<unknown>" : location.filename;
        llvm::Value* formatStr = builder_->CreateGlobalString(
            "Runtime error: index out of bounds at %s:%lld:%lld (index=%lld, length=%lld)\n");
        llvm::Value* fileStr = builder_->CreateGlobalString(file);
        llvm::Value* lineVal = llvm::ConstantInt::get(
            llvm::Type::getInt64Ty(*context_), static_cast<uint64_t>(location.line));
        llvm::Value* colVal = llvm::ConstantInt::get(
            llvm::Type::getInt64Ty(*context_), static_cast<uint64_t>(location.column));

        builder_->CreateCall(printFunc_, {formatStr, fileStr, lineVal, colVal, index, length});
    }

    void emitFatalBoundsError(const SourceLocation& location, llvm::Value* index, llvm::Value* length) {
        emitBoundsError(location, index, length);
        builder_->CreateCall(abortFunc_, {});
        builder_->CreateUnreachable();
    }

    static uint64_t estimateTypeSizeBytes(llvm::Type* type) {
        if (type->isIntegerTy(1)) return 8;
        if (type->isIntegerTy(64)) return 8;
        if (type->isDoubleTy()) return 8;
        if (type->isPointerTy()) return 8;
        if (type->isStructTy()) {
            uint64_t total = 0;
            auto* structTy = llvm::cast<llvm::StructType>(type);
            for (llvm::Type* elem : structTy->elements()) {
                total += estimateTypeSizeBytes(elem);
            }
            return total > 0 ? total : 8;
        }
        return 8;
    }

    std::string inferObjectType(const Expr& expr) const {
        if (auto* ident = std::get_if<AstPtr<IdentifierExpr>>(&expr)) {
            auto it = variableObjectTypes_.find((*ident)->name);
            if (it != variableObjectTypes_.end()) return it->second;
            return "";
        }
        if (std::get_if<AstPtr<SelfExpr>>(&expr)) {
            return currentSelfType_;
        }
        if (auto* created = std::get_if<AstPtr<NewExpr>>(&expr)) {
            return (*created)->typeName;
        }
        if (auto* call = std::get_if<AstPtr<CallExpr>>(&expr)) {
            if (auto* calleeIdent = std::get_if<AstPtr<IdentifierExpr>>(&(*call)->callee)) {
                if (objectTypes_.find((*calleeIdent)->name) != objectTypes_.end()) {
                    return (*calleeIdent)->name;
                }
            }
        }
        return "";
    }

    llvm::Function* lookupMethodFunction(const std::string& typeName, const std::string& methodName) const {
        if (typeName.empty()) return nullptr;
        return module_->getFunction(typeName + "." + methodName);
    }

    void registerObjectType(const std::string& typeName, const std::vector<FieldDef>& fields) {
        if (objectTypes_.find(typeName) != objectTypes_.end()) {
            return;
        }

        ObjectTypeInfo info;
        info.structType = llvm::StructType::create(*context_, "astra.obj." + typeName);
        info.fieldTypes.reserve(fields.size());
        info.fieldOrder.reserve(fields.size());

        for (size_t i = 0; i < fields.size(); ++i) {
            info.fieldTypes.push_back(getLLVMType(fields[i].type.name));
            info.fieldIndices[fields[i].name] = i;
            info.fieldOrder.push_back(fields[i].name);
        }

        if (!info.fieldTypes.empty()) {
            info.structType->setBody(info.fieldTypes, false);
        } else {
            // LLVM does not allow truly empty struct values in all backends; keep a byte slot.
            info.fieldTypes.push_back(llvm::Type::getInt8Ty(*context_));
            info.structType->setBody(info.fieldTypes, false);
        }

        objectTypes_[typeName] = std::move(info);
    }

    void emitObjectConstructor(const std::string& typeName) {
        auto it = objectTypes_.find(typeName);
        if (it == objectTypes_.end() || !it->second.structType) {
            reportError("Cannot emit constructor for unknown type '" + typeName + "'");
            return;
        }

        ObjectTypeInfo& info = it->second;
        if (module_->getFunction(typeName)) {
            return;
        }

        std::vector<llvm::Type*> ctorParamTypes = info.fieldTypes;
        if (info.fieldOrder.empty()) {
            ctorParamTypes.clear();
        }
        llvm::Type* retType = llvm::PointerType::get(*context_, 0);
        llvm::FunctionType* ctorType = llvm::FunctionType::get(retType, ctorParamTypes, false);
        llvm::Function* ctor = llvm::Function::Create(
            ctorType, llvm::Function::ExternalLinkage, typeName, module_.get());

        llvm::BasicBlock* entry = llvm::BasicBlock::Create(*context_, "entry", ctor);
        auto savedInsertPoint = builder_->saveIP();
        llvm::Function* savedFunction = currentFunction_;
        auto savedNamedValues = namedValues_;
        auto savedObjectTypes = variableObjectTypes_;
        llvm::Value* savedSelf = currentSelf_;
        auto savedSelfType = currentSelfType_;

        builder_->SetInsertPoint(entry);
        currentFunction_ = ctor;
        namedValues_.clear();
        variableObjectTypes_.clear();
        currentSelf_ = nullptr;
        currentSelfType_.clear();

        uint64_t allocSize = 0;
        for (llvm::Type* t : info.fieldTypes) {
            allocSize += estimateTypeSizeBytes(t);
        }
        if (allocSize == 0) allocSize = 8;
        llvm::Value* region = getCurrentRegion();
        llvm::Value* rawMem = builder_->CreateCall(
            regionAllocFunc_,
            {region, llvm::ConstantInt::get(llvm::Type::getInt64Ty(*context_), allocSize)},
            "objmem");
        llvm::Value* instance = builder_->CreateBitCast(rawMem, retType, "obj");

        size_t argIndex = 0;
        for (auto& arg : ctor->args()) {
            llvm::Value* fieldPtr = builder_->CreateStructGEP(info.structType, instance, argIndex, "fieldptr");
            builder_->CreateStore(&arg, fieldPtr);
            ++argIndex;
        }

        builder_->CreateRet(instance);
        llvm::verifyFunction(*ctor);

        currentSelf_ = savedSelf;
        currentSelfType_ = savedSelfType;
        namedValues_ = savedNamedValues;
        variableObjectTypes_ = savedObjectTypes;
        currentFunction_ = savedFunction;
        builder_->restoreIP(savedInsertPoint);
    }

    void emitMethod(const std::string& typeName, const MethodDef& method) {
        auto it = objectTypes_.find(typeName);
        if (it == objectTypes_.end() || !it->second.structType) {
            reportError("Cannot emit method for unknown type '" + typeName + "'", method.location);
            return;
        }
        if (!method.body) {
            return;
        }

        std::string fnName = typeName + "." + method.name;
        if (module_->getFunction(fnName)) {
            return;
        }

        std::vector<llvm::Type*> paramTypes;
        if (!method.isStatic) {
            paramTypes.push_back(llvm::PointerType::get(*context_, 0));
        }
        for (const auto& param : method.parameters) {
            if (!method.isStatic && param.name == "self") continue;
            paramTypes.push_back(getLLVMType(param.type.name));
        }

        llvm::Type* returnType = method.returnType
            ? getLLVMType(method.returnType->name)
            : llvm::Type::getVoidTy(*context_);

        llvm::FunctionType* fnType = llvm::FunctionType::get(returnType, paramTypes, false);
        llvm::Function* fn = llvm::Function::Create(
            fnType, llvm::Function::ExternalLinkage, fnName, module_.get());

        size_t argNameIndex = 0;
        for (auto& arg : fn->args()) {
            if (!method.isStatic && argNameIndex == 0) {
                arg.setName("self");
            } else {
                size_t p = method.isStatic ? argNameIndex : argNameIndex - 1;
                while (!method.isStatic && p < method.parameters.size() && method.parameters[p].name == "self") {
                    ++p;
                }
                if (p < method.parameters.size()) {
                    arg.setName(method.parameters[p].name);
                } else {
                    arg.setName("arg" + std::to_string(argNameIndex));
                }
            }
            ++argNameIndex;
        }

        llvm::BasicBlock* entry = llvm::BasicBlock::Create(*context_, "entry", fn);
        auto savedInsertPoint = builder_->saveIP();
        llvm::Function* savedFunction = currentFunction_;
        auto savedNamedValues = namedValues_;
        auto savedObjectTypes = variableObjectTypes_;
        llvm::Value* savedSelf = currentSelf_;
        auto savedSelfType = currentSelfType_;

        builder_->SetInsertPoint(entry);
        currentFunction_ = fn;
        namedValues_.clear();
        variableObjectTypes_.clear();
        currentSelf_ = nullptr;
        currentSelfType_.clear();

        for (auto& arg : fn->args()) {
            llvm::AllocaInst* alloca = createEntryBlockAlloca(fn, arg.getName().str(), arg.getType());
            builder_->CreateStore(&arg, alloca);
            namedValues_[arg.getName().str()] = alloca;
            if (arg.getName() == "self") {
                currentSelf_ = &arg;
                currentSelfType_ = typeName;
                variableObjectTypes_["self"] = typeName;
            }
        }

        for (const auto& stmt : method.body->statements) {
            emitStatement(stmt);
        }

        if (!builder_->GetInsertBlock()->getTerminator()) {
            if (returnType->isVoidTy()) {
                builder_->CreateRetVoid();
            } else {
                builder_->CreateRet(llvm::Constant::getNullValue(returnType));
            }
        }

        llvm::verifyFunction(*fn);

        currentSelf_ = savedSelf;
        currentSelfType_ = savedSelfType;
        namedValues_ = savedNamedValues;
        variableObjectTypes_ = savedObjectTypes;
        currentFunction_ = savedFunction;
        builder_->restoreIP(savedInsertPoint);
    }
    
    void emitStatement(const Stmt& stmt) {
        std::visit([this](const auto& s) { emitStmt(*s); }, stmt);
    }
    
    void emitStmt(const LetStmt& stmt) {
        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
                  "Emitting let statement: " << stmt.name);
        
        llvm::Value* value = emitExpression(stmt.initializer);
        llvm::AllocaInst* alloca = createEntryBlockAlloca(
            currentFunction_, stmt.name, value->getType());
        builder_->CreateStore(value, alloca);
        namedValues_[stmt.name] = alloca;
        std::string objectType = inferObjectType(stmt.initializer);
        if (!objectType.empty()) {
            variableObjectTypes_[stmt.name] = objectType;
        } else {
            variableObjectTypes_.erase(stmt.name);
        }
    }
    
    void emitStmt(const VarStmt& stmt) {
        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
                  "Emitting var statement: " << stmt.name);
        
        llvm::Value* value = emitExpression(stmt.initializer);
        llvm::AllocaInst* alloca = createEntryBlockAlloca(
            currentFunction_, stmt.name, value->getType());
        builder_->CreateStore(value, alloca);
        namedValues_[stmt.name] = alloca;
        std::string objectType = inferObjectType(stmt.initializer);
        if (!objectType.empty()) {
            variableObjectTypes_[stmt.name] = objectType;
        } else {
            variableObjectTypes_.erase(stmt.name);
        }
    }
    
    void emitStmt(const AssignStmt& stmt) {
        llvm::Value* value = emitExpression(stmt.value);
        auto it = namedValues_.find(stmt.name);
        if (it != namedValues_.end()) {
            builder_->CreateStore(value, it->second);
            std::string objectType = inferObjectType(stmt.value);
            if (!objectType.empty()) {
                variableObjectTypes_[stmt.name] = objectType;
            } else {
                variableObjectTypes_.erase(stmt.name);
            }
        } else {
            reportError("Undefined variable '" + stmt.name + "' in assignment", stmt.location);
        }
    }

    void emitStmt(const IndexAssignStmt& stmt) {
        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen,
                  "Emitting index assignment");

        llvm::Value* container = emitExpression(stmt.array);
        llvm::Value* indexValue = emitExpression(stmt.index);
        llvm::Value* value = emitExpression(stmt.value);

        if (!container->getType()->isPointerTy()) {
            reportError("Index assignment target must be an array or map", stmt.location);
            return;
        }

        llvm::Value* valueAsInt = convertToInt64(value, stmt.location);

        if (indexValue->getType()->isPointerTy()) {
            llvm::Value* keyString = convertToAstraString(indexValue);
            llvm::Value* keyCStr = getStringData(keyString);
            builder_->CreateCall(mapSetFunc_, {container, keyCStr, valueAsInt});
            return;
        }

        llvm::Value* indexAsInt = convertToInt64(indexValue, stmt.location);

#ifdef ASTRA_BOUNDS_CHECKING
        llvm::Function* function = builder_->GetInsertBlock()->getParent();
        llvm::BasicBlock* setBlock = llvm::BasicBlock::Create(*context_, "idx.set", function);
    llvm::BasicBlock* failBlock = llvm::BasicBlock::Create(*context_, "idx.oob", function);
        llvm::BasicBlock* contBlock = llvm::BasicBlock::Create(*context_, "idx.after", function);

        llvm::Value* length = builder_->CreateCall(arrayLenFunc_, {container}, "arrlen");
        llvm::Value* nonNegative = builder_->CreateICmpSGE(
            indexAsInt, llvm::ConstantInt::get(llvm::Type::getInt64Ty(*context_), 0));
        llvm::Value* inRange = builder_->CreateICmpSLT(indexAsInt, length);
        llvm::Value* validIndex = builder_->CreateAnd(nonNegative, inRange, "idxvalid");

        builder_->CreateCondBr(validIndex, setBlock, failBlock);

        builder_->SetInsertPoint(setBlock);
        builder_->CreateCall(arraySetFunc_, {container, indexAsInt, valueAsInt});
        builder_->CreateBr(contBlock);

        builder_->SetInsertPoint(failBlock);
        emitFatalBoundsError(stmt.location, indexAsInt, length);

        builder_->SetInsertPoint(contBlock);
#else
        builder_->CreateCall(arraySetFunc_, {container, indexAsInt, valueAsInt});
#endif
    }

    void emitStmt(const FunctionDef& stmt) {
        emitFunction(stmt);
    }
    
    void emitStmt(const ReturnStmt& stmt) {
        if (stmt.value) {
            llvm::Value* retVal = emitExpression(*stmt.value);
            builder_->CreateRet(retVal);
        } else {
            builder_->CreateRetVoid();
        }
    }
    
    void emitStmt(const PrintStmt& stmt) {
        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
                  "Emitting print statement");
        
        llvm::Value* value = emitExpression(stmt.value);
        
        // Create format string based on type
        const char* format;
        llvm::Value* printValue = value;
        
        if (value->getType()->isIntegerTy(64)) {
            format = "%lld\n";
        } else if (value->getType()->isDoubleTy()) {
            format = "%f\n";
        } else if (value->getType()->isIntegerTy(1)) {
            // Convert bool to int for printing
            printValue = builder_->CreateZExt(value, llvm::Type::getInt32Ty(*context_));
            format = "%d\n";
        } else if (value->getType()->isPointerTy()) {
            // AstraString pointer - get the C string data
            printValue = getStringData(value);
            format = "%s\n";
        } else {
            format = "%s\n";
        }
        
        llvm::Value* formatStr = builder_->CreateGlobalString(format);
        builder_->CreateCall(printFunc_, {formatStr, printValue});
    }
    
    void emitStmt(const ExprStmt& stmt) {
        emitExpression(stmt.expression);
    }
    
    void emitStmt(const BlockStmt& stmt) {
        for (const auto& s : stmt.statements) {
            emitStatement(s);
        }
    }
    
    void emitStmt(const IfStmt& stmt) {
        llvm::Value* condValue = emitExpression(stmt.condition);
        
        // Convert to bool if needed
        if (!condValue->getType()->isIntegerTy(1)) {
            condValue = builder_->CreateICmpNE(
                condValue,
                llvm::ConstantInt::get(condValue->getType(), 0),
                "ifcond"
            );
        }
        
        llvm::Function* function = builder_->GetInsertBlock()->getParent();
        
        llvm::BasicBlock* thenBlock = llvm::BasicBlock::Create(*context_, "then", function);
        llvm::BasicBlock* elseBlock = llvm::BasicBlock::Create(*context_, "else");
        llvm::BasicBlock* mergeBlock = llvm::BasicBlock::Create(*context_, "ifcont");
        
        builder_->CreateCondBr(condValue, thenBlock, elseBlock);
        
        // Emit then block
        builder_->SetInsertPoint(thenBlock);
        emitStmt(*stmt.thenBranch);
        if (!builder_->GetInsertBlock()->getTerminator()) {
            builder_->CreateBr(mergeBlock);
        }
        
        // Emit else block
        function->insert(function->end(), elseBlock);
        builder_->SetInsertPoint(elseBlock);
        if (stmt.elseBranch) {
            std::visit([this](const auto& branch) {
                if constexpr (std::is_same_v<std::decay_t<decltype(branch)>, AstPtr<IfStmt>>) {
                    emitStmt(*branch);
                } else {
                    emitStmt(*branch);
                }
            }, *stmt.elseBranch);
        }
        if (!builder_->GetInsertBlock()->getTerminator()) {
            builder_->CreateBr(mergeBlock);
        }
        
        // Continue from merge block
        function->insert(function->end(), mergeBlock);
        builder_->SetInsertPoint(mergeBlock);
    }
    
    void emitStmt(const WhileStmt& stmt) {
        llvm::Function* function = builder_->GetInsertBlock()->getParent();
        
        llvm::BasicBlock* condBlock = llvm::BasicBlock::Create(*context_, "while.cond", function);
        llvm::BasicBlock* bodyBlock = llvm::BasicBlock::Create(*context_, "while.body");
        llvm::BasicBlock* afterBlock = llvm::BasicBlock::Create(*context_, "while.after");
        
        // Push loop context for break/continue support
        loopStack_.push_back({afterBlock, condBlock});
        
        builder_->CreateBr(condBlock);
        
        // Emit condition
        builder_->SetInsertPoint(condBlock);
        llvm::Value* condValue = emitExpression(stmt.condition);
        if (!condValue->getType()->isIntegerTy(1)) {
            condValue = builder_->CreateICmpNE(
                condValue,
                llvm::ConstantInt::get(condValue->getType(), 0),
                "whilecond"
            );
        }
        builder_->CreateCondBr(condValue, bodyBlock, afterBlock);
        
        // Emit body
        function->insert(function->end(), bodyBlock);
        builder_->SetInsertPoint(bodyBlock);
        emitStmt(*stmt.body);
        if (!builder_->GetInsertBlock()->getTerminator()) {
            builder_->CreateBr(condBlock);
        }
        
        // Pop loop context
        loopStack_.pop_back();
        
        // Continue from after block
        function->insert(function->end(), afterBlock);
        builder_->SetInsertPoint(afterBlock);
    }
    
    void emitStmt(const ForStmt& stmt) {
        // For loops with range syntax: for i in start..end
        // The parser converts start..end to an array [start, end]
        // We need to handle this specially

        llvm::Function* function = builder_->GetInsertBlock()->getParent();

        // Create blocks
        llvm::BasicBlock* condBlock = llvm::BasicBlock::Create(*context_, "for.cond", function);
        llvm::BasicBlock* bodyBlock = llvm::BasicBlock::Create(*context_, "for.body");
        llvm::BasicBlock* incrBlock = llvm::BasicBlock::Create(*context_, "for.incr");
        llvm::BasicBlock* afterBlock = llvm::BasicBlock::Create(*context_, "for.after");

        // Check if the iterable is an ArrayLiteralExpr (range syntax)
        llvm::Value* startVal = nullptr;
        llvm::Value* endVal = nullptr;
        llvm::Value* stepVal = nullptr;
        llvm::Value* stringIterable = nullptr;

        auto ensureI64 = [this](llvm::Value* value) -> llvm::Value* {
            if (value->getType()->isIntegerTy(64)) {
                return value;
            }
            if (value->getType()->isIntegerTy(1)) {
                return builder_->CreateSExt(value, llvm::Type::getInt64Ty(*context_), "i1toi64");
            }
            if (value->getType()->isIntegerTy()) {
                return builder_->CreateSExtOrTrunc(value, llvm::Type::getInt64Ty(*context_), "inttoi64");
            }
            if (value->getType()->isDoubleTy()) {
                return builder_->CreateFPToSI(value, llvm::Type::getInt64Ty(*context_), "fptoi64");
            }
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        };

        if (auto* arrayExpr = std::get_if<AstPtr<ArrayLiteralExpr>>(&stmt.iterable)) {
            // Range syntax: start..end -> [start, end]
            const auto& arr = (*arrayExpr)->elements;
            if (arr.size() >= 2) {
                startVal = ensureI64(emitExpression(arr[0]));
                endVal = ensureI64(emitExpression(arr[1]));
                stepVal = llvm::ConstantInt::get(*context_, llvm::APInt(64, 1));
                if (arr.size() >= 3) {
                    stepVal = ensureI64(emitExpression(arr[2]));
                }
            }
        }

        // Handle for i in range(...)
        if (!startVal || !endVal) {
            if (auto* callExpr = std::get_if<AstPtr<CallExpr>>(&stmt.iterable)) {
                if (auto* calleeId = std::get_if<AstPtr<IdentifierExpr>>(&(*callExpr)->callee)) {
                    if ((*calleeId)->name == "range") {
                        const auto& args = (*callExpr)->arguments;
                        if (args.size() == 1) {
                            startVal = llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
                            endVal = ensureI64(emitExpression(args[0]));
                            stepVal = llvm::ConstantInt::get(*context_, llvm::APInt(64, 1));
                        } else if (args.size() == 2) {
                            startVal = ensureI64(emitExpression(args[0]));
                            endVal = ensureI64(emitExpression(args[1]));
                            stepVal = llvm::ConstantInt::get(*context_, llvm::APInt(64, 1));
                        } else if (args.size() >= 3) {
                            startVal = ensureI64(emitExpression(args[0]));
                            endVal = ensureI64(emitExpression(args[1]));
                            stepVal = ensureI64(emitExpression(args[2]));
                        }
                    }
                }
            }
        }

        // If not a range literal, handle runtime iterable types.
        if (!startVal || !endVal) {
            llvm::Value* iterable = emitExpression(stmt.iterable);
            if (iterable->getType()->isPointerTy()) {
                stringIterable = iterable;
            } else {
                // Numeric iterable fallback: for i in N means 0..N
                startVal = llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
                endVal = ensureI64(iterable);
                stepVal = llvm::ConstantInt::get(*context_, llvm::APInt(64, 1));
            }
        }

        // String iteration path: for c in "Hello" { ... }
        if (stringIterable) {
            llvm::Type* i64Ty = llvm::Type::getInt64Ty(*context_);
            llvm::Type* i8Ty = llvm::Type::getInt8Ty(*context_);
            llvm::Type* i8PtrTy = llvm::PointerType::get(*context_, 0);

            llvm::AllocaInst* indexVar = createEntryBlockAlloca(function, stmt.variable + "_idx", i64Ty);
            builder_->CreateStore(llvm::ConstantInt::get(i64Ty, 0), indexVar);

            llvm::Value* strLen = builder_->CreateCall(stringLenFunc_, {stringIterable}, "strlen");
            llvm::AllocaInst* lenVar = createEntryBlockAlloca(function, stmt.variable + "_len", i64Ty);
            builder_->CreateStore(strLen, lenVar);

            llvm::AllocaInst* loopVar = createEntryBlockAlloca(function, stmt.variable, i8PtrTy);
            namedValues_[stmt.variable] = loopVar;

            llvm::ArrayType* charBufTy = llvm::ArrayType::get(i8Ty, 2);
            llvm::AllocaInst* charBuf = createEntryBlockAlloca(function, stmt.variable + "_charbuf", charBufTy);

            // Push loop context for break/continue support
            loopStack_.push_back({afterBlock, incrBlock});

            builder_->CreateBr(condBlock);

            // Condition block: idx < len
            builder_->SetInsertPoint(condBlock);
            llvm::Value* idx = builder_->CreateLoad(i64Ty, indexVar, "idx");
            llvm::Value* len = builder_->CreateLoad(i64Ty, lenVar, "len");
            llvm::Value* cond = builder_->CreateICmpSLT(idx, len, "forstrcond");
            builder_->CreateCondBr(cond, bodyBlock, afterBlock);

            // Body block: materialize current character as an Astra string
            function->insert(function->end(), bodyBlock);
            builder_->SetInsertPoint(bodyBlock);

            llvm::Value* cstrData = getStringData(stringIterable);
            llvm::Value* charPtr = builder_->CreateInBoundsGEP(i8Ty, cstrData, idx, "charptr");
            llvm::Value* ch = builder_->CreateLoad(i8Ty, charPtr, "ch");

            llvm::Value* zero = llvm::ConstantInt::get(i64Ty, 0);
            llvm::Value* one = llvm::ConstantInt::get(i64Ty, 1);
            llvm::Value* nullByte = llvm::ConstantInt::get(i8Ty, 0);

            llvm::Value* buf0 = builder_->CreateInBoundsGEP(charBufTy, charBuf, {zero, zero}, "buf0");
            llvm::Value* buf1 = builder_->CreateInBoundsGEP(charBufTy, charBuf, {zero, one}, "buf1");
            builder_->CreateStore(ch, buf0);
            builder_->CreateStore(nullByte, buf1);

            llvm::Value* region = getCurrentRegion();
            llvm::Value* charCstr = builder_->CreateInBoundsGEP(charBufTy, charBuf, {zero, zero}, "charcstr");
            llvm::Value* charStr = builder_->CreateCall(stringFromCstrFunc_, {region, charCstr}, "charstr");
            builder_->CreateStore(charStr, loopVar);

            emitStmt(*stmt.body);
            if (!builder_->GetInsertBlock()->getTerminator()) {
                builder_->CreateBr(incrBlock);
            }

            // Increment block: idx = idx + 1
            function->insert(function->end(), incrBlock);
            builder_->SetInsertPoint(incrBlock);
            idx = builder_->CreateLoad(i64Ty, indexVar, "idx");
            llvm::Value* nextIdx = builder_->CreateAdd(idx, llvm::ConstantInt::get(i64Ty, 1), "nextidx");
            builder_->CreateStore(nextIdx, indexVar);
            builder_->CreateBr(condBlock);

            // Pop loop context and continue after loop
            loopStack_.pop_back();

            function->insert(function->end(), afterBlock);
            builder_->SetInsertPoint(afterBlock);
            return;
        }

        // Initialize loop variable to start
        llvm::AllocaInst* loopVar = createEntryBlockAlloca(
            function, stmt.variable, llvm::Type::getInt64Ty(*context_));
        builder_->CreateStore(startVal, loopVar);
        namedValues_[stmt.variable] = loopVar;

        // Store end value
        llvm::AllocaInst* endVarAlloca = createEntryBlockAlloca(
            function, stmt.variable + "_end", llvm::Type::getInt64Ty(*context_));
        builder_->CreateStore(endVal, endVarAlloca);

        // Store step value (default 1)
        if (!stepVal) {
            stepVal = llvm::ConstantInt::get(*context_, llvm::APInt(64, 1));
        }
        llvm::AllocaInst* stepVarAlloca = createEntryBlockAlloca(
            function, stmt.variable + "_step", llvm::Type::getInt64Ty(*context_));
        builder_->CreateStore(stepVal, stepVarAlloca);

        // Push loop context for break/continue support
        loopStack_.push_back({afterBlock, incrBlock});

        // Jump to condition
        builder_->CreateBr(condBlock);

        // Condition block: check if i < end
        builder_->SetInsertPoint(condBlock);
        llvm::Value* currentI = builder_->CreateLoad(llvm::Type::getInt64Ty(*context_), loopVar, "i");
        llvm::Value* endValLoaded = builder_->CreateLoad(llvm::Type::getInt64Ty(*context_), endVarAlloca, "end");
        llvm::Value* stepLoaded = builder_->CreateLoad(llvm::Type::getInt64Ty(*context_), stepVarAlloca, "step");
        llvm::Value* stepNonZero = builder_->CreateICmpNE(
            stepLoaded,
            llvm::ConstantInt::get(*context_, llvm::APInt(64, 0)),
            "step_nonzero"
        );
        llvm::Value* stepPositive = builder_->CreateICmpSGT(
            stepLoaded,
            llvm::ConstantInt::get(*context_, llvm::APInt(64, 0)),
            "step_positive"
        );
        llvm::Value* condPos = builder_->CreateICmpSLT(currentI, endValLoaded, "forcond_pos");
        llvm::Value* condNeg = builder_->CreateICmpSGT(currentI, endValLoaded, "forcond_neg");
        llvm::Value* stepCond = builder_->CreateSelect(stepPositive, condPos, condNeg, "forcond_step");
        llvm::Value* cond = builder_->CreateAnd(stepNonZero, stepCond, "forcond");
        builder_->CreateCondBr(cond, bodyBlock, afterBlock);

        // Body block
        function->insert(function->end(), bodyBlock);
        builder_->SetInsertPoint(bodyBlock);
        emitStmt(*stmt.body);
        if (!builder_->GetInsertBlock()->getTerminator()) {
            builder_->CreateBr(incrBlock);
        }

        // Increment block: i = i + 1
        function->insert(function->end(), incrBlock);
        builder_->SetInsertPoint(incrBlock);
        currentI = builder_->CreateLoad(llvm::Type::getInt64Ty(*context_), loopVar, "i");
        llvm::Value* stepIncr = builder_->CreateLoad(llvm::Type::getInt64Ty(*context_), stepVarAlloca, "step");
        llvm::Value* nextI = builder_->CreateAdd(currentI, stepIncr, "nexti");
        builder_->CreateStore(nextI, loopVar);
        builder_->CreateBr(condBlock);

        // Pop loop context
        loopStack_.pop_back();

        // After block
        function->insert(function->end(), afterBlock);
        builder_->SetInsertPoint(afterBlock);
    }
    
    void emitStmt(const BreakStmt& stmt) {
        if (loopStack_.empty()) {
            reportError("break statement outside of loop", stmt.location);
            return;
        }
        
        // Jump to the loop's exit block
        builder_->CreateBr(loopStack_.back().exitBlock);
        
        // Create unreachable block for any code after break (dead code)
        // This satisfies LLVM's requirement that every block has a terminator
        llvm::Function* function = builder_->GetInsertBlock()->getParent();
        llvm::BasicBlock* unreachableBlock = llvm::BasicBlock::Create(
            *context_, "after.break", function);
        builder_->SetInsertPoint(unreachableBlock);
    }
    
    void emitStmt(const ContinueStmt& stmt) {
        if (loopStack_.empty()) {
            reportError("continue statement outside of loop", stmt.location);
            return;
        }
        
        // Jump to the loop's continue block
        // For while loops: this is the condition check
        // For for loops: this is the increment section
        builder_->CreateBr(loopStack_.back().continueBlock);
        
        // Create unreachable block for any code after continue (dead code)
        // This satisfies LLVM's requirement that every block has a terminator
        llvm::Function* function = builder_->GetInsertBlock()->getParent();
        llvm::BasicBlock* unreachableBlock = llvm::BasicBlock::Create(
            *context_, "after.continue", function);
        builder_->SetInsertPoint(unreachableBlock);
    }
    
    void emitStmt(const RegionStmt& stmt) {
        // Region-based memory management:
        // Create a new region for allocations within this block.
        // All allocations are tracked and automatically freed when the region is destroyed.
        
        // Create a new region
        llvm::Value* newRegion = builder_->CreateCall(regionCreateFunc_, {}, "region");
        
        // Save the previous region and set the new one as current
        llvm::Value* savedRegion = currentRegion_;
        currentRegion_ = newRegion;
        
        // Save current variable scope (for name resolution)
        auto savedNamedValues = namedValues_;
        auto savedObjectTypes = variableObjectTypes_;
        
        // Emit region body
        for (const auto& s : stmt.body->statements) {
            emitStatement(s);
        }
        
        // Destroy the region - this frees all allocations made within it
        builder_->CreateCall(regionDestroyFunc_, {newRegion});
        
        // Restore previous region
        currentRegion_ = savedRegion;
        
        // Restore variable scope (variables defined in region are no longer accessible)
        namedValues_ = savedNamedValues;
        variableObjectTypes_ = savedObjectTypes;
    }
    
    void emitStmt(const ImportStmt& stmt) {
        [[maybe_unused]] const auto& s = stmt;
        // Import statements are resolved at compile time during parsing.
        // No code generation needed - all symbols are already in scope.
    }
    
    void emitStmt(const StructDef& stmt) {
        registerObjectType(stmt.name, stmt.fields);
        emitObjectConstructor(stmt.name);
        for (const auto& method : stmt.methods) {
            emitMethod(stmt.name, method);
        }
    }
    
    void emitStmt(const ClassDef& stmt) {
        (void)stmt.baseClass;
        (void)stmt.implementedTraits;
        registerObjectType(stmt.name, stmt.fields);
        emitObjectConstructor(stmt.name);
        for (const auto& method : stmt.methods) {
            emitMethod(stmt.name, method);
        }
    }
    
    void emitStmt(const TraitDef& stmt) {
        (void)stmt;
        // Trait definitions are compile-time contracts only for now.
    }
    
    void emitStmt(const ImplBlock& stmt) {
        (void)stmt.traitName;
        auto it = objectTypes_.find(stmt.targetType);
        if (it == objectTypes_.end()) {
            reportError("Impl target type '" + stmt.targetType + "' is not available for LLVM codegen", stmt.location);
            return;
        }
        for (const auto& method : stmt.methods) {
            emitMethod(stmt.targetType, method);
        }
    }
    
    llvm::Value* emitExpression(const Expr& expr) {
        return std::visit([this](const auto& e) -> llvm::Value* { 
            return emitExpr(*e); 
        }, expr);
    }
    
    llvm::Value* emitExpr(const IntLiteralExpr& expr) {
        return llvm::ConstantInt::get(*context_, llvm::APInt(64, expr.value, true));
    }
    
    llvm::Value* emitExpr(const FloatLiteralExpr& expr) {
        return llvm::ConstantFP::get(*context_, llvm::APFloat(expr.value));
    }
    
    llvm::Value* emitExpr(const BoolLiteralExpr& expr) {
        return llvm::ConstantInt::get(*context_, llvm::APInt(1, expr.value ? 1 : 0));
    }
    
    llvm::Value* emitExpr(const StringLiteralExpr& expr) {
        // Create an AstraString from the string literal
        llvm::Value* region = getCurrentRegion();
        llvm::Value* cstr = builder_->CreateGlobalString(expr.value);
        return builder_->CreateCall(stringFromCstrFunc_, {region, cstr}, "strlit");
    }
    
    llvm::Value* emitExpr(const NoneLiteralExpr& expr) {
        (void)expr;
        return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
    }
    
    llvm::Value* emitExpr(const IdentifierExpr& expr) {
        if (expr.name == "self" && currentSelf_) {
            return currentSelf_;
        }
        auto it = namedValues_.find(expr.name);
        if (it != namedValues_.end()) {
            return builder_->CreateLoad(it->second->getAllocatedType(), it->second, expr.name);
        }
        // Look for function
        if (llvm::Function* func = module_->getFunction(expr.name)) {
            return func;
        }
        return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
    }
    
    llvm::Value* emitExpr(const BinaryExpr& expr) {
        llvm::Value* left = emitExpression(expr.left);
        llvm::Value* right = emitExpression(expr.right);
        
        bool leftIsString = left->getType()->isPointerTy();
        bool rightIsString = right->getType()->isPointerTy();
        bool isFloat = left->getType()->isDoubleTy() || right->getType()->isDoubleTy();
        
        // Handle string concatenation for Add operation
        if (expr.op == BinaryOp::Add && (leftIsString || rightIsString)) {
            // Use region-based string concatenation
            return concatenateStrings(left, right);
        }
        
        // Promote to float if needed (for numeric operations)
        if (isFloat && !leftIsString && !rightIsString) {
            left = convertToDouble(left);
            right = convertToDouble(right);
        }
        
        switch (expr.op) {
            case BinaryOp::Add:
                return isFloat 
                    ? builder_->CreateFAdd(left, right, "addtmp")
                    : builder_->CreateAdd(left, right, "addtmp");
            case BinaryOp::Sub:
                return isFloat
                    ? builder_->CreateFSub(left, right, "subtmp")
                    : builder_->CreateSub(left, right, "subtmp");
            case BinaryOp::Mul:
                return isFloat
                    ? builder_->CreateFMul(left, right, "multmp")
                    : builder_->CreateMul(left, right, "multmp");
            case BinaryOp::Div:
                return isFloat
                    ? builder_->CreateFDiv(left, right, "divtmp")
                    : builder_->CreateSDiv(left, right, "divtmp");
            case BinaryOp::Mod:
                return builder_->CreateSRem(left, right, "modtmp");
            case BinaryOp::Eq:
                return isFloat
                    ? builder_->CreateFCmpOEQ(left, right, "eqtmp")
                    : builder_->CreateICmpEQ(left, right, "eqtmp");
            case BinaryOp::NotEq:
                return isFloat
                    ? builder_->CreateFCmpONE(left, right, "netmp")
                    : builder_->CreateICmpNE(left, right, "netmp");
            case BinaryOp::Lt:
                return isFloat
                    ? builder_->CreateFCmpOLT(left, right, "lttmp")
                    : builder_->CreateICmpSLT(left, right, "lttmp");
            case BinaryOp::LtEq:
                return isFloat
                    ? builder_->CreateFCmpOLE(left, right, "letmp")
                    : builder_->CreateICmpSLE(left, right, "letmp");
            case BinaryOp::Gt:
                return isFloat
                    ? builder_->CreateFCmpOGT(left, right, "gttmp")
                    : builder_->CreateICmpSGT(left, right, "gttmp");
            case BinaryOp::GtEq:
                return isFloat
                    ? builder_->CreateFCmpOGE(left, right, "getmp")
                    : builder_->CreateICmpSGE(left, right, "getmp");
            case BinaryOp::And:
                return builder_->CreateAnd(convertToBool(left), convertToBool(right), "andtmp");
            case BinaryOp::Or:
                return builder_->CreateOr(convertToBool(left), convertToBool(right), "ortmp");
        }
        return nullptr;
    }
    
    llvm::Value* emitExpr(const UnaryExpr& expr) {
        llvm::Value* operand = emitExpression(expr.operand);
        
        switch (expr.op) {
            case UnaryOp::Neg:
                if (operand->getType()->isDoubleTy()) {
                    return builder_->CreateFNeg(operand, "negtmp");
                }
                return builder_->CreateNeg(operand, "negtmp");
            case UnaryOp::Not:
                return builder_->CreateNot(convertToBool(operand), "nottmp");
        }
        return nullptr;
    }
    
    llvm::Value* emitExpr(const CallExpr& expr) {
        // Object method call lowering: obj.method(args...) -> Type.method(obj, args...)
        if (auto* fieldAccess = std::get_if<AstPtr<FieldAccessExpr>>(&expr.callee)) {
            llvm::Value* objectValue = emitExpression((*fieldAccess)->object);
            std::string objectType = inferObjectType((*fieldAccess)->object);
            if (!objectType.empty()) {
                if (llvm::Function* methodFn = lookupMethodFunction(objectType, (*fieldAccess)->field)) {
                    std::vector<llvm::Value*> args;
                    args.push_back(objectValue);

                    size_t argIdx = 1;
                    for (const auto& arg : expr.arguments) {
                        llvm::Value* argVal = emitExpression(arg);
                        if (argIdx < methodFn->arg_size()) {
                            llvm::Type* expectedType = methodFn->getArg(argIdx)->getType();
                            llvm::Type* actualType = argVal->getType();
                            if (actualType->isIntegerTy(64) && expectedType->isDoubleTy()) {
                                argVal = builder_->CreateSIToFP(argVal, expectedType, "argcoerce");
                            } else if (actualType->isDoubleTy() && expectedType->isIntegerTy(64)) {
                                argVal = builder_->CreateFPToSI(argVal, expectedType, "argcoerce");
                            }
                        }
                        args.push_back(argVal);
                        ++argIdx;
                    }

                    llvm::CallInst* call = builder_->CreateCall(methodFn, args);
                    if (methodFn->getReturnType()->isVoidTy()) {
                        return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
                    }
                    call->setName("methodcalltmp");
                    return call;
                }
            }
        }

        // Check if this is a direct call to a grid builtin
        if (auto* identifier = std::get_if<AstPtr<IdentifierExpr>>(&expr.callee)) {
            const std::string& name = (*identifier)->name;

            // Emit arguments first
            std::vector<llvm::Value*> args;
            for (const auto& arg : expr.arguments) {
                args.push_back(emitExpression(arg));
            }

            // Handle grid_new specially
            if (name == "grid_new" || name == "Grid.new") {
                // grid_new(width, height, default) -> ptr
                llvm::Value* result = builder_->CreateCall(gridNewFunc_, args, "gridtmp");
                return result;
            }
            if (name == "grid_width") {
                // grid_width(grid) -> i64
                llvm::Value* result = builder_->CreateCall(gridWidthFunc_, args, "gridwtmp");
                return result;
            }
            if (name == "grid_height") {
                // grid_height(grid) -> i64
                llvm::Value* result = builder_->CreateCall(gridHeightFunc_, args, "gridhtmp");
                return result;
            }
            if (name == "grid_get") {
                // grid_get(grid, x, y) -> i64
                llvm::Value* result = builder_->CreateCall(gridGetFunc_, args, "gridgettmp");
                return result;
            }
            if (name == "grid_set") {
                // grid_set(grid, x, y, value) -> void (return 0)
                builder_->CreateCall(gridSetFunc_, args);
                return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
            }
            if (name == "grid_count") {
                // grid_count(grid, value) -> i64
                llvm::Value* result = builder_->CreateCall(gridCountFunc_, args, "gridcounttmp");
                return result;
            }
            // Handle to_string for integers
            if (name == "to_string" || name == "str") {
                // to_string(int) -> for LLVM codegen, just return the value
                // The print statement handles integer formatting
                if (!args.empty()) {
                    return args[0];
                }
                return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
            }
        }

        // Get callee
        llvm::Value* callee = emitExpression(expr.callee);
        llvm::Function* func = llvm::dyn_cast<llvm::Function>(callee);

        if (!func) {
            reportError("Attempted to call a non-function value in LLVM codegen", expr.location);
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        }

        // Emit arguments with type coercion to match function signature
        std::vector<llvm::Value*> args;
        size_t argIdx = 0;
        for (const auto& arg : expr.arguments) {
            llvm::Value* argVal = emitExpression(arg);

            // Coerce argument type if needed
            if (argIdx < func->arg_size()) {
                llvm::Type* expectedType = func->getArg(argIdx)->getType();
                llvm::Type* actualType = argVal->getType();

                // int (i64) -> float (double) coercion
                if (actualType->isIntegerTy(64) && expectedType->isDoubleTy()) {
                    argVal = builder_->CreateSIToFP(argVal, expectedType, "argcoerce");
                }
                // float (double) -> int (i64) coercion
                else if (actualType->isDoubleTy() && expectedType->isIntegerTy(64)) {
                    argVal = builder_->CreateFPToSI(argVal, expectedType, "argcoerce");
                }
            }

            args.push_back(argVal);
            argIdx++;
        }

        // Check if function returns void - if so, don't name the call result
        llvm::CallInst* call = builder_->CreateCall(func, args);
        if (func->getReturnType()->isVoidTy()) {
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        }
        call->setName("calltmp");
        return call;
    }
    
    llvm::Value* emitExpr(const GroupExpr& expr) {
        return emitExpression(expr.inner);
    }
    
    llvm::Value* emitExpr(const ArrayLiteralExpr& expr) {
        llvm::Value* arrayValue = builder_->CreateCall(arrayNewFunc_, {}, "arraylit");
        for (const auto& element : expr.elements) {
            llvm::Value* elemValue = emitExpression(element);
            llvm::Value* elemAsInt = convertToInt64(elemValue, expr.location);
            builder_->CreateCall(arrayPushFunc_, {arrayValue, elemAsInt});
        }
        return arrayValue;
    }
    
    llvm::Value* emitExpr(const MapLiteralExpr& expr) {
        llvm::Value* mapValue = builder_->CreateCall(mapNewFunc_, {}, "maplit");
        for (const auto& [keyExpr, valueExpr] : expr.entries) {
            llvm::Value* keyValue = emitExpression(keyExpr);
            llvm::Value* keyString = convertToAstraString(keyValue);
            llvm::Value* keyCStr = getStringData(keyString);

            llvm::Value* mappedValue = emitExpression(valueExpr);
            llvm::Value* mappedAsInt = convertToInt64(mappedValue, expr.location);
            builder_->CreateCall(mapSetFunc_, {mapValue, keyCStr, mappedAsInt});
        }
        return mapValue;
    }
    
    llvm::Value* emitExpr(const IndexExpr& expr) {
        llvm::Value* container = emitExpression(expr.object);
        llvm::Value* indexValue = emitExpression(expr.index);

        if (!container->getType()->isPointerTy()) {
            reportError("Indexed expression must evaluate to an array or map", expr.location);
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        }

        // Map access path: map["key"]
        if (indexValue->getType()->isPointerTy()) {
            llvm::Value* keyString = convertToAstraString(indexValue);
            llvm::Value* keyCStr = getStringData(keyString);
            return builder_->CreateCall(mapGetFunc_, {container, keyCStr}, "mapget");
        }

        // Array access path: arr[index]
        llvm::Value* indexAsInt = convertToInt64(indexValue, expr.location);

    #ifdef ASTRA_BOUNDS_CHECKING
        llvm::Function* function = builder_->GetInsertBlock()->getParent();
        llvm::BasicBlock* getBlock = llvm::BasicBlock::Create(*context_, "idx.get", function);
        llvm::BasicBlock* failBlock = llvm::BasicBlock::Create(*context_, "idx.oob", function);
        llvm::BasicBlock* mergeBlock = llvm::BasicBlock::Create(*context_, "idx.merge", function);

        llvm::Value* length = builder_->CreateCall(arrayLenFunc_, {container}, "arrlen");
        llvm::Value* nonNegative = builder_->CreateICmpSGE(
            indexAsInt, llvm::ConstantInt::get(llvm::Type::getInt64Ty(*context_), 0));
        llvm::Value* inRange = builder_->CreateICmpSLT(indexAsInt, length);
        llvm::Value* validIndex = builder_->CreateAnd(nonNegative, inRange, "idxvalid");

        builder_->CreateCondBr(validIndex, getBlock, failBlock);

        builder_->SetInsertPoint(getBlock);
        llvm::Value* getValue = builder_->CreateCall(arrayGetFunc_, {container, indexAsInt}, "arrget");
        builder_->CreateBr(mergeBlock);

        builder_->SetInsertPoint(failBlock);
        emitFatalBoundsError(expr.location, indexAsInt, length);

        builder_->SetInsertPoint(mergeBlock);
        llvm::PHINode* result = builder_->CreatePHI(llvm::Type::getInt64Ty(*context_), 1, "idxval");
        result->addIncoming(getValue, getBlock);
        return result;
    #else
        return builder_->CreateCall(arrayGetFunc_, {container, indexAsInt}, "arrget");
    #endif
    }
    
    /**
     * NOTE: Match expression code generation requires:
     * - Pattern matching compilation
     * - Control flow for case branches
     * Currently returns a null value. Use interpreter mode for full match support.
     */
    llvm::Value* emitExpr(const MatchExpr& expr) {
        reportError("LLVM codegen does not yet support match expressions; use interpreter mode", expr.location);
        return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
    }
    
    /**
     * NOTE: Await expression requires async runtime integration.
     * Currently returns a null value. Use interpreter mode.
     */
    llvm::Value* emitExpr(const AwaitExpr& expr) {
        reportError("LLVM codegen does not yet support await expressions; use interpreter mode", expr.location);
        return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
    }
    
    /**
     * NOTE: Spawn expression requires async runtime integration.
     * Currently returns a null value. Use interpreter mode.
     */
    llvm::Value* emitExpr(const SpawnExpr& expr) {
        reportError("LLVM codegen does not yet support spawn expressions; use interpreter mode", expr.location);
        return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
    }
    
    /**
     * Field access expression - requires struct/class type support
     */
    llvm::Value* emitExpr(const FieldAccessExpr& expr) {
        llvm::Value* objectValue = emitExpression(expr.object);
        std::string typeName = inferObjectType(expr.object);
        if (typeName.empty()) {
            reportError("Cannot access field '" + expr.field + "' on non-object value", expr.location);
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        }

        auto typeIt = objectTypes_.find(typeName);
        if (typeIt == objectTypes_.end()) {
            reportError("Unknown object type '" + typeName + "' for field access", expr.location);
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        }

        auto fieldIt = typeIt->second.fieldIndices.find(expr.field);
        if (fieldIt == typeIt->second.fieldIndices.end()) {
            reportError("Type '" + typeName + "' has no field '" + expr.field + "'", expr.location);
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        }

        llvm::Value* fieldPtr = builder_->CreateStructGEP(
            typeIt->second.structType,
            objectValue,
            fieldIt->second,
            "fieldptr");
        return builder_->CreateLoad(typeIt->second.fieldTypes[fieldIt->second], fieldPtr, "fieldval");
    }
    
    /**
     * New expression - creates instance of struct/class
     */
    llvm::Value* emitExpr(const NewExpr& expr) {
        llvm::Function* ctor = module_->getFunction(expr.typeName);
        if (!ctor) {
            reportError("Unknown constructor/type '" + expr.typeName + "'", expr.location);
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        }

        std::vector<llvm::Value*> args;
        size_t argIdx = 0;
        for (const auto& arg : expr.arguments) {
            llvm::Value* argVal = emitExpression(arg);
            if (argIdx < ctor->arg_size()) {
                llvm::Type* expectedType = ctor->getArg(argIdx)->getType();
                llvm::Type* actualType = argVal->getType();
                if (actualType->isIntegerTy(64) && expectedType->isDoubleTy()) {
                    argVal = builder_->CreateSIToFP(argVal, expectedType, "argcoerce");
                } else if (actualType->isDoubleTy() && expectedType->isIntegerTy(64)) {
                    argVal = builder_->CreateFPToSI(argVal, expectedType, "argcoerce");
                }
            }
            args.push_back(argVal);
            ++argIdx;
        }

        llvm::CallInst* call = builder_->CreateCall(ctor, args);
        if (ctor->getReturnType()->isVoidTy()) {
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        }
        call->setName("newobj");
        return call;
    }
    
    /**
     * Self expression - reference to current instance in method
     */
    llvm::Value* emitExpr(const SelfExpr& expr) {
        if (!currentSelf_) {
            reportError("'self' used outside of method context", expr.location);
            return llvm::ConstantInt::get(*context_, llvm::APInt(64, 0));
        }
        return currentSelf_;
    }

#else
    // Stub implementation when LLVM is not available
    LLVMEmitter(const std::string& moduleName = "astra_module") {
        moduleName_ = moduleName;
    }

    void emitProgram(const Program& program) {
        ir_ << "; Astra IR (LLVM not available - stub output)\n";
        ir_ << "; Module: " << moduleName_ << "\n\n";

        for (const auto& stmt : program.statements) {
            emitStatement(stmt);
        }
    }

    std::string getIRString() const {
        return ir_.str();
    }

private:
    std::string moduleName_;
    std::ostringstream ir_;

    void emitStatement(const Stmt& stmt) {
        std::visit([this](const auto& s) { emitStmt(*s); }, stmt);
    }

    void emitStmt(const LetStmt& stmt) {
        ir_ << "  ; let " << stmt.name << " = <expr>\n";
    }

    void emitStmt(const VarStmt& stmt) {
        ir_ << "  ; var " << stmt.name << " = <expr>\n";
    }

    void emitStmt(const AssignStmt& stmt) {
        ir_ << "  ; " << stmt.name << " = <expr>\n";
    }

    void emitStmt(const IndexAssignStmt& stmt) {
        ir_ << "  ; <array>[<index>] = <expr>\n";
    }

    void emitStmt(const FunctionDef& stmt) {
        ir_ << "define " << stmt.name << "(";
        bool first = true;
        for (const auto& param : stmt.parameters) {
            if (!first) ir_ << ", ";
            ir_ << param.name << ": " << param.type.name;
            first = false;
        }
        ir_ << ")";
        if (stmt.returnType) {
            ir_ << " -> " << stmt.returnType->name;
        }
        ir_ << " {\n";
        ir_ << "  ; body\n";
        ir_ << "}\n\n";
    }

    void emitStmt(const ReturnStmt& stmt) {
        ir_ << "  ret";
        if (stmt.value) {
            ir_ << " <expr>";
        }
        ir_ << "\n";
    }

    void emitStmt(const PrintStmt& stmt) {
        [[maybe_unused]] const auto& s = stmt;
        ir_ << "  call print(<expr>)\n";
    }

    void emitStmt(const ExprStmt& stmt) {
        [[maybe_unused]] const auto& s = stmt;
        ir_ << "  ; <expr>\n";
    }

    void emitStmt(const BlockStmt& stmt) {
        for (const auto& s : stmt.statements) {
            emitStatement(s);
        }
    }

    void emitStmt(const IfStmt& stmt) {
        [[maybe_unused]] const auto& s = stmt;
        ir_ << "  br.cond <expr>, then, else\n";
    }

    void emitStmt(const WhileStmt& stmt) {
        [[maybe_unused]] const auto& s = stmt;
        ir_ << "  br.while <expr>, body, after\n";
    }

    void emitStmt(const ForStmt& stmt) {
        ir_ << "  for " << stmt.variable << " in <iterable> {\n";
        for (const auto& s : stmt.body->statements) {
            emitStatement(s);
        }
        ir_ << "  }\n";
    }

    void emitStmt(const BreakStmt&) {
        ir_ << "  break\n";
    }

    void emitStmt(const ContinueStmt&) {
        ir_ << "  continue\n";
    }

    void emitStmt(const RegionStmt& stmt) {
        ir_ << "  region.begin\n";
        for (const auto& s : stmt.body->statements) {
            emitStatement(s);
        }
        ir_ << "  region.end\n";
    }

    void emitStmt(const ImportStmt& stmt) {
        ir_ << "  ; import " << stmt.modulePath << "\n";
    }

    void emitStmt(const StructDef& stmt) {
        ir_ << "  ; struct " << stmt.name << "\n";
    }

    void emitStmt(const ClassDef& stmt) {
        ir_ << "  ; class " << stmt.name << "\n";
    }

    void emitStmt(const TraitDef& stmt) {
        ir_ << "  ; trait " << stmt.name << "\n";
    }

    void emitStmt(const ImplBlock& stmt) {
        ir_ << "  ; impl " << stmt.targetType << "\n";
    }

    // Expression stubs for new expression types (no-op in stub mode)
    void emitExprStub(const char* name) {
        ir_ << "  ; " << name << "\n";
    }
#endif
};

#ifdef ASTRA_HAS_LLVM
/**
 * Generate LLVM IR for a program and return the context and module.
 * Used by the JIT compiler.
 */
std::pair<std::unique_ptr<llvm::LLVMContext>, std::unique_ptr<llvm::Module>>
generateIR(const Program& program, const std::string& moduleName) {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "Generating LLVM IR for program...");

    LLVMEmitter emitter(moduleName);
    emitter.emitProgram(program);

    if (emitter.hasErrors()) {
        std::ostringstream errorStream;
        errorStream << "LLVM code generation failed with " << emitter.getErrors().size() << " error(s):\n";
        for (const auto& err : emitter.getErrors()) {
            errorStream << "- " << err.message;
            errorStream << " (line " << err.location.line << ", column " << err.location.column << ")\n";
        }
        throw std::runtime_error(errorStream.str());
    }

    // Verify the module and report any errors verbosely
    std::string errorMsg;
    if (!emitter.verify(errorMsg)) {
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, "Module verification failed: " << errorMsg);
        throw std::runtime_error("LLVM module verification failed: " + errorMsg);
    }

    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "LLVM IR generation completed");
    return {emitter.takeContext(), emitter.takeModule()};
}

/**
 * Generate LLVM IR string for debugging.
 */
std::string generateIRString(const Program& program, const std::string& moduleName) {
    LLVMEmitter emitter(moduleName);
    emitter.emitProgram(program);
    return emitter.getIRString();
}
#else
/**
 * Generate LLVM IR string (stub when LLVM is not available).
 */
std::string generateIRString(const Program& program, const std::string& moduleName) {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "Generating IR (stub mode - LLVM not available)...");

    LLVMEmitter emitter(moduleName);
    emitter.emitProgram(program);

    std::string ir = emitter.getIRString();
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "IR generation completed (stub mode)");
    return ir;
}
#endif

} // namespace astra
