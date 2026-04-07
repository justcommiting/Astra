/**
 * AOTCompiler.hpp - Ahead-of-Time compiler for Astra
 * 
 * Compiles Astra programs to standalone native executables using LLVM.
 */

#ifndef ASTRA_AOT_COMPILER_HPP
#define ASTRA_AOT_COMPILER_HPP

#include <string>

namespace astra {
struct Program;
}

#ifdef ASTRA_HAS_LLVM

#include "codegen/LLVMSuppress.hpp"
ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN
#include <llvm/IR/Module.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Support/Error.h>
ASTRA_LLVM_SUPPRESS_WARNINGS_END

#include "parser/AST.hpp"
#include <memory>

namespace astra {

/**
 * AOT compiler for generating native executables.
 */
class AOTCompiler {
public:
    /**
     * Compile a program to a native executable.
     * 
     * @param program The parsed AST program
     * @param outputFile Path to output executable
     * @param optimizationLevel 0-3 (0 = no optimization, 3 = max)
     * @return true on success, false on failure
     */
    static bool compile(const Program& program, 
                       const std::string& outputFile,
                       int optimizationLevel = 2);
    
    /**
     * Compile a program to an object file.
     * 
     * @param program The parsed AST program
     * @param outputFile Path to output object file (.o)
     * @param optimizationLevel 0-3
     * @return true on success, false on failure
     */
    static bool compileToObject(const Program& program,
                                const std::string& outputFile,
                                int optimizationLevel = 2);
    
    /**
     * Get the error message from the last failed compilation.
     */
    static std::string getLastError();
    
private:
    /**
     * Initialize LLVM target for the host machine.
     */
    static bool initializeTarget();
    
    /**
     * Create a target machine for the host platform.
     */
    static std::unique_ptr<llvm::TargetMachine> createTargetMachine(int optimizationLevel);
    
    /**
     * Emit object code from an LLVM module.
     */
    static bool emitObjectFile(llvm::Module& module,
                               llvm::TargetMachine& targetMachine,
                               const std::string& outputFile);
    
    /**
     * Link object file to create executable.
     */
    static bool linkExecutable(const std::string& objectFile,
                               const std::string& outputFile);
    
    static std::string lastError_;
};

} // namespace astra

#else // !ASTRA_HAS_LLVM

// Stub implementation when LLVM is not available
namespace astra {

class AOTCompiler {
public:
    static bool compile(const Program&, const std::string&, int = 2) {
        return false;
    }
    
    static bool compileToObject(const Program&, const std::string&, int = 2) {
        return false;
    }
    
    static std::string getLastError();

private:
    static std::string lastError_;
};

} // namespace astra

#endif // ASTRA_HAS_LLVM

#endif // ASTRA_AOT_COMPILER_HPP
