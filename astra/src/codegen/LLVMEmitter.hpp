/**
 * LLVMEmitter.hpp - LLVM IR code generation header for Astra
 * 
 * Provides the interface for generating LLVM IR from the AST.
 */

#ifndef ASTRA_LLVM_EMITTER_HPP
#define ASTRA_LLVM_EMITTER_HPP

#include "parser/AST.hpp"
#include <string>
#include <memory>
#include <utility>

#ifdef ASTRA_HAS_LLVM
#include "codegen/LLVMSuppress.hpp"
ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
ASTRA_LLVM_SUPPRESS_WARNINGS_END
#endif

namespace astra {

#ifdef ASTRA_HAS_LLVM
/**
 * Generate LLVM IR for a program and return the context and module.
 * Used by the JIT compiler.
 * 
 * @param program The AST program to compile
 * @param moduleName Name for the LLVM module
 * @return Pair of (context, module) ownership
 */
std::pair<std::unique_ptr<llvm::LLVMContext>, std::unique_ptr<llvm::Module>>
generateIR(const Program& program, const std::string& moduleName = "astra_module");
#endif

/**
 * Generate LLVM IR string for debugging.
 * Works with or without LLVM support.
 * 
 * @param program The AST program to compile
 * @param moduleName Name for the module
 * @return IR string representation
 */
std::string generateIRString(const Program& program, const std::string& moduleName = "astra_module");

} // namespace astra

#endif // ASTRA_LLVM_EMITTER_HPP
