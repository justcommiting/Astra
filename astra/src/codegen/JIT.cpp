/**
 * JIT.cpp - Cross-platform JIT compiler implementation for Astra
 * 
 * Uses LLVM ORC (On-Request Compilation) framework for portable JIT execution.
 * Supports x86, ARM, and other architectures supported by LLVM.
 */

#ifdef ASTRA_HAS_LLVM

#include "codegen/JIT.hpp"
#include "runtime/Region.hpp"
#include "codegen/LLVMSuppress.hpp"
#include "debug/DebugLogger.hpp"
#include <iostream>
ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN
#include <llvm/Config/llvm-config.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/ExecutionEngine/Orc/ThreadSafeModule.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Transforms/InstCombine/InstCombine.h>
#include <llvm/Transforms/Scalar.h>
#include <llvm/Transforms/Scalar/GVN.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/ExecutionEngine/Orc/ExecutionUtils.h>
ASTRA_LLVM_SUPPRESS_WARNINGS_END

namespace astra {

void initializeLLVMTargets() {
    // Initialize the native target and its components
    // This is cross-platform - it will initialize whatever the host platform is
    llvm::InitializeNativeTarget();
    llvm::InitializeNativeTargetAsmPrinter();
    llvm::InitializeNativeTargetAsmParser();
}

llvm::Expected<std::unique_ptr<AstraJIT>> AstraJIT::create() {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "Creating Astra JIT compiler...");

    // Create the LLJIT instance with default configuration
    auto jitBuilder = llvm::orc::LLJITBuilder();

    auto jit = jitBuilder.create();
    if (!jit) {
        auto err = jit.takeError();
        std::string errMsg = llvm::toString(std::move(err));
        std::cerr << "[JIT ERROR] Failed to create LLJIT: " << errMsg << std::endl;
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, "LLJIT creation failed: " << errMsg);
        return llvm::createStringError(llvm::inconvertibleErrorCode(), "%s", errMsg.c_str());
    }

    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "LLJIT created successfully");

    auto astraJit = std::unique_ptr<AstraJIT>(new AstraJIT(std::move(*jit)));

    // Register Astra runtime symbols
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "Registering runtime symbols...");
    if (auto err = astraJit->registerRuntimeSymbols()) {
        std::string errMsg = llvm::toString(std::move(err));
        std::cerr << "[JIT ERROR] Failed to register runtime symbols: " << errMsg << std::endl;
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, "Runtime symbol registration failed: " << errMsg);
        return llvm::createStringError(llvm::inconvertibleErrorCode(), "%s", errMsg.c_str());
    }

    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "Astra JIT compiler initialized successfully");
    return astraJit;
}

llvm::Error AstraJIT::registerRuntimeSymbols() {
    // Create symbol map for Astra runtime functions
    llvm::orc::SymbolMap symbols;
    auto& es = jit_->getExecutionSession();
    const auto exportedCallable =
        llvm::JITSymbolFlags::Exported | llvm::JITSymbolFlags::Callable;

#if LLVM_VERSION_MAJOR >= 17
    auto makeSymbol = [&](auto* fn) -> llvm::orc::SymbolMap::mapped_type {
        return llvm::orc::SymbolMap::mapped_type(
            llvm::orc::ExecutorAddr::fromPtr(fn),
            exportedCallable
        );
    };
#else
    auto makeSymbol = [&](auto* fn) -> llvm::orc::SymbolMap::mapped_type {
        return llvm::JITEvaluatedSymbol::fromPointer(fn, exportedCallable);
    };
#endif
    
    // Register region management functions
    symbols[es.intern("astra_region_create")] = makeSymbol(&astra_region_create);
    symbols[es.intern("astra_region_destroy")] = makeSymbol(&astra_region_destroy);
    symbols[es.intern("astra_get_global_region")] = makeSymbol(&astra_get_global_region);
    
    // Register string functions
    symbols[es.intern("astra_string_from_cstr")] = makeSymbol(&astra_string_from_cstr);
    symbols[es.intern("astra_string_from_int")] = makeSymbol(&astra_string_from_int);
    symbols[es.intern("astra_string_from_float")] = makeSymbol(&astra_string_from_float);
    symbols[es.intern("astra_string_from_bool")] = makeSymbol(&astra_string_from_bool);
    symbols[es.intern("astra_string_concat")] = makeSymbol(&astra_string_concat);
    symbols[es.intern("astra_string_data")] = makeSymbol(&astra_string_data);
    symbols[es.intern("astra_string_len")] = makeSymbol(&astra_string_len);

    // Register grid functions
    symbols[es.intern("astra_grid_new")] = makeSymbol(&astra_grid_new);
    symbols[es.intern("astra_grid_destroy")] = makeSymbol(&astra_grid_destroy);
    symbols[es.intern("astra_grid_width")] = makeSymbol(&astra_grid_width);
    symbols[es.intern("astra_grid_height")] = makeSymbol(&astra_grid_height);
    symbols[es.intern("astra_grid_get")] = makeSymbol(&astra_grid_get);
    symbols[es.intern("astra_grid_set")] = makeSymbol(&astra_grid_set);
    symbols[es.intern("astra_grid_count")] = makeSymbol(&astra_grid_count);
    
    // Register array functions
    symbols[es.intern("astra_array_new")] = makeSymbol(&astra_array_new);
    symbols[es.intern("astra_array_of")] = makeSymbol(&astra_array_of);
    symbols[es.intern("astra_array_destroy")] = makeSymbol(&astra_array_destroy);
    symbols[es.intern("astra_array_len")] = makeSymbol(&astra_array_len);
    symbols[es.intern("astra_array_get")] = makeSymbol(&astra_array_get);
    symbols[es.intern("astra_array_set")] = makeSymbol(&astra_array_set);
    symbols[es.intern("astra_array_push")] = makeSymbol(&astra_array_push);

    // Register map functions
    symbols[es.intern("astra_map_new")] = makeSymbol(&astra_map_new);
    symbols[es.intern("astra_map_destroy")] = makeSymbol(&astra_map_destroy);
    symbols[es.intern("astra_map_set")] = makeSymbol(&astra_map_set);
    symbols[es.intern("astra_map_get")] = makeSymbol(&astra_map_get);
    symbols[es.intern("astra_map_has")] = makeSymbol(&astra_map_has);
    symbols[es.intern("astra_map_len")] = makeSymbol(&astra_map_len);

    // Define symbols in the main JIT dylib
    return jit_->getMainJITDylib().define(
        llvm::orc::absoluteSymbols(std::move(symbols))
    );
}

llvm::Error AstraJIT::addModule(std::unique_ptr<llvm::LLVMContext> context,
                                 std::unique_ptr<llvm::Module> module) {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "Adding module to JIT: " << module->getModuleIdentifier());

    // Verify the module before adding
    std::string errorMsg;
    llvm::raw_string_ostream errorStream(errorMsg);
    if (llvm::verifyModule(*module, &errorStream)) {
        std::cerr << "[JIT ERROR] Module verification failed for module '" << module->getModuleIdentifier() << "':" << std::endl;
        std::cerr << errorStream.str() << std::endl;
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, "Module verification failed: " << errorMsg);

        // Dump the module IR for debugging
        std::string moduleIR;
        llvm::raw_string_ostream irStream(moduleIR);
        module->print(irStream, nullptr);
        DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, "Module IR:\n" << moduleIR);

        return llvm::createStringError(llvm::inconvertibleErrorCode(),
                                       "Module verification failed: %s", errorMsg.c_str());
    }

    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, "Module verification passed");

    // Create a thread-safe module wrapper
    auto tsm = llvm::orc::ThreadSafeModule(std::move(module), std::move(context));

    // Add the module to the main JIT dylib
    auto err = jit_->addIRModule(std::move(tsm));
    if (err) {
        std::string errMsg = llvm::toString(std::move(err));
        std::cerr << "[JIT ERROR] Failed to add module to JIT: " << errMsg << std::endl;
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, "addIRModule failed: " << errMsg);
        return llvm::createStringError(llvm::inconvertibleErrorCode(), "%s", errMsg.c_str());
    }
    return llvm::Error::success();
}

llvm::Expected<llvm::orc::ExecutorAddr> AstraJIT::lookup(llvm::StringRef name) {
    return jit_->lookup(name);
}

int AstraJIT::runMain() {
    // Look up the main function
    auto mainSym = lookup("main");
    if (!mainSym) {
        auto err = mainSym.takeError();
        std::string errMsg = llvm::toString(std::move(err));
        std::cerr << "[JIT ERROR] Error looking up main: " << errMsg << std::endl;
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, "lookup(main) failed: " << errMsg);
        return -1;
    }

    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "main function found, executing...");

    // Cast to function pointer and call
    using MainFnType = int(*)();
    auto mainFn = mainSym->toPtr<MainFnType>();

    int result = mainFn();
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, "main returned " << result);
    return result;
}

} // namespace astra

#endif // ASTRA_HAS_LLVM
