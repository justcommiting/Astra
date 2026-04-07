/**
 * JIT.hpp - Cross-platform JIT compiler for Astra using LLVM ORC
 * 
 * Provides JIT compilation capabilities using LLVM's ORC (On-Request Compilation)
 * framework for cross-platform support.
 */

#ifndef ASTRA_JIT_HPP
#define ASTRA_JIT_HPP

#ifdef ASTRA_HAS_LLVM

#include "codegen/LLVMSuppress.hpp"
ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN
#include <llvm/IR/Module.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/ExecutionEngine/Orc/ThreadSafeModule.h>
#include <llvm/Support/Error.h>
#include <llvm/Support/TargetSelect.h>
ASTRA_LLVM_SUPPRESS_WARNINGS_END
#include <memory>
#include <string>

namespace astra {

/**
 * Cross-platform JIT compiler using LLVM ORC.
 * 
 * The ORC JIT framework provides:
 * - Lazy compilation
 * - Cross-platform support (x86, ARM, etc.)
 * - Module optimization
 * - Symbol resolution
 */
class AstraJIT {
public:
    /**
     * Create a new JIT instance.
     * @return JIT instance or error
     */
    static llvm::Expected<std::unique_ptr<AstraJIT>> create();
    
    /**
     * Add an LLVM module to the JIT.
     * The module will be compiled when symbols are looked up.
     * 
     * @param context The LLVM context (ownership transferred)
     * @param module The module to add (ownership transferred)
     * @return Error if failed
     */
    llvm::Error addModule(std::unique_ptr<llvm::LLVMContext> context,
                          std::unique_ptr<llvm::Module> module);
    
    /**
     * Look up a symbol by name.
     * @param name Symbol name to look up
     * @return Symbol address or error
     */
    llvm::Expected<llvm::orc::ExecutorAddr> lookup(llvm::StringRef name);
    
    /**
     * Run the main function in the JIT-compiled code.
     * @return Exit code from main
     */
    int runMain();
    
    /**
     * Get the target triple for this JIT.
     */
    const llvm::DataLayout& getDataLayout() const {
        return jit_->getDataLayout();
    }
    
private:
    std::unique_ptr<llvm::orc::LLJIT> jit_;
    
    AstraJIT(std::unique_ptr<llvm::orc::LLJIT> jit) : jit_(std::move(jit)) {}
    
    /**
     * Register Astra runtime symbols with the JIT.
     * This makes runtime functions available for JIT-compiled code.
     */
    llvm::Error registerRuntimeSymbols();
};

/**
 * Initialize LLVM targets for the current platform.
 * Must be called before creating a JIT instance.
 */
void initializeLLVMTargets();

} // namespace astra

#endif // ASTRA_HAS_LLVM

#endif // ASTRA_JIT_HPP
