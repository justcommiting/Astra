/**
 * AOTCompiler.cpp - Ahead-of-Time compiler implementation for Astra
 * 
 * Uses LLVM to compile Astra programs to native executables.
 */

#include "codegen/AOTCompiler.hpp"
#include "codegen/LLVMEmitter.hpp"
#include "debug/DebugLogger.hpp"

#ifdef ASTRA_HAS_LLVM

#include "codegen/LLVMSuppress.hpp"
ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Verifier.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/TargetParser/Triple.h>
ASTRA_LLVM_SUPPRESS_WARNINGS_END

#include <cstdlib>
#include <iostream>
#include <fstream>
#include <tuple>

namespace astra {

std::string AOTCompiler::lastError_;

bool AOTCompiler::initializeTarget() {
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
              "Initializing native target for AOT compilation");
    
    // Initialize native target
    llvm::InitializeNativeTarget();
    llvm::InitializeNativeTargetAsmPrinter();
    llvm::InitializeNativeTargetAsmParser();
    
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
              "Native target initialization complete");
    
    return true;
}

std::unique_ptr<llvm::TargetMachine> AOTCompiler::createTargetMachine(int optimizationLevel) {
    // Get the target triple for the host machine
    auto targetTripleStr = llvm::sys::getDefaultTargetTriple();
    llvm::Triple targetTriple(targetTripleStr);

    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen,
              "Creating target machine for triple: " << targetTripleStr);
    DEBUG_LOG(DebugLevel::Trace, DebugCategory::Codegen,
              "Optimization level: " << optimizationLevel);

    // Find the target
    std::string error;
    auto target = llvm::TargetRegistry::lookupTarget(targetTriple, error);

    if (!target) {
        lastError_ = "Failed to look up target: " + error;
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen,
                  "Failed to look up target: " << error);
        return nullptr;
    }

    // Create the target machine
    auto cpu = "generic";
    auto features = "";

    llvm::TargetOptions options;

    llvm::CodeGenOptLevel optLevel;
    switch (optimizationLevel) {
        case 0: optLevel = llvm::CodeGenOptLevel::None; break;
        case 1: optLevel = llvm::CodeGenOptLevel::Less; break;
        case 2: optLevel = llvm::CodeGenOptLevel::Default; break;
        default: optLevel = llvm::CodeGenOptLevel::Aggressive; break;
    }

    auto targetMachine = target->createTargetMachine(
        targetTriple, cpu, features, options, llvm::Reloc::PIC_, {}, optLevel);

    if (!targetMachine) {
        lastError_ = "Failed to create target machine";
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen,
                  "Failed to create target machine");
        return nullptr;
    }

    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen,
              "Target machine created successfully");

    return std::unique_ptr<llvm::TargetMachine>(targetMachine);
}

bool AOTCompiler::emitObjectFile(llvm::Module& module,
                                  llvm::TargetMachine& targetMachine,
                                  const std::string& outputFile) {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen,
              "Emitting object file: " << outputFile);

    // Set up the target triple and data layout
    module.setTargetTriple(targetMachine.getTargetTriple());
    module.setDataLayout(targetMachine.createDataLayout());
    
    DEBUG_LOG(DebugLevel::Trace, DebugCategory::Codegen, 
              "Target triple: " << targetMachine.getTargetTriple().str());
    
    // Open the output file
    std::error_code errorCode;
    llvm::raw_fd_ostream dest(outputFile, errorCode, llvm::sys::fs::OF_None);
    
    if (errorCode) {
        lastError_ = "Could not open output file: " + errorCode.message();
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, 
                  "Could not open output file: " << errorCode.message());
        return false;
    }
    
    // Set up the pass manager
    llvm::legacy::PassManager passManager;
    
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
              "Running optimization and code generation passes");
    
    // Add passes for object code emission
    if (targetMachine.addPassesToEmitFile(passManager, dest, nullptr,
                                           llvm::CodeGenFileType::ObjectFile)) {
        lastError_ = "Target machine cannot emit object file";
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, 
                  "Target machine cannot emit object file");
        return false;
    }
    
    // Run the passes
    passManager.run(module);
    dest.flush();
    
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, 
              "Object file emitted successfully");
    
    return true;
}

bool AOTCompiler::linkExecutable(const std::string& objectFile,
                                  const std::string& outputFile) {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, 
              "Linking executable: " << outputFile);
    
    // Use the system linker (gcc or clang) to link the object file
    // with the runtime library to create an executable
    
    // Detect available linker based on platform
    std::string linker;
#ifdef _WIN32
    // On Windows, try clang or gcc (from MinGW)
    // Note: cc is not available on Windows by default
    // Security: These are hardcoded allowlisted values, not user input
    if (std::system("where clang >nul 2>&1") == 0) {
        linker = "clang";
    } else if (std::system("where gcc >nul 2>&1") == 0) {
        linker = "gcc";
    } else {
        lastError_ = "No suitable linker found. Please install clang or gcc (MinGW).";
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, 
                  "No suitable linker found on Windows");
        return false;
    }
#else
    // On Unix/Mac, use cc (usually symlink to gcc or clang)
    linker = "cc";
#endif
    
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
              "Using linker: " << linker);
    
    // Try to find the runtime library
    // Look in common locations relative to the executable or build directory
    std::vector<std::string> runtimePaths = {
        "astra/runtime/runtime.c",
        "../astra/runtime/runtime.c",
        "runtime.c"
    };
    
    std::string runtimePath;
    for (const auto& path : runtimePaths) {
        std::ifstream test(path);
        if (test.is_open()) {
            runtimePath = path;
            break;
        }
    }
    
    // Validate file paths to prevent command injection
    // Only allow alphanumeric characters, dots, slashes, underscores, hyphens, and backslashes (for Windows paths)
    auto isValidPath = [](const std::string& path) {
        for (char c : path) {
            if (!std::isalnum(c) && c != '.' && c != '/' && c != '_' && c != '-' && c != ':' && c != '\\') {
                return false;
            }
        }
        return !path.empty();
    };
    
    if (!isValidPath(outputFile) || !isValidPath(objectFile)) {
        lastError_ = "Invalid characters in file path";
        return false;
    }
    
    // Build link command
    std::string command;
    if (!runtimePath.empty()) {
        // Compile runtime and link together
        command = linker + " -o " + outputFile + " " + objectFile + " " + runtimePath;
        DEBUG_LOG(DebugLevel::Trace, DebugCategory::Codegen, 
                  "Runtime library found at: " << runtimePath);
    } else {
        // Try to link without runtime (will fail for programs that need it)
        command = linker + " -o " + outputFile + " " + objectFile;
        DEBUG_LOG(DebugLevel::Warning, DebugCategory::Codegen, 
                  "Runtime library not found, linking without it");
    }
    
    DEBUG_LOG(DebugLevel::Trace, DebugCategory::Codegen, 
              "Link command: " << command);
    
    // Execute the linker
    int result = std::system(command.c_str());
    
    if (result != 0) {
        if (runtimePath.empty()) {
            lastError_ = "Linker failed with exit code " + std::to_string(result) + 
                        ". Note: Runtime library not found. Place runtime.c in the build directory.";
        } else {
            lastError_ = "Linker failed with exit code " + std::to_string(result);
        }
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, 
                  "Linker failed with exit code " << result);
        return false;
    }
    
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, 
              "Linking completed successfully");
    
    // Remove the temporary object file
    std::remove(objectFile.c_str());
    
    DEBUG_LOG(DebugLevel::Trace, DebugCategory::Codegen, 
              "Cleaned up temporary object file: " << objectFile);
    
    return true;
}

bool AOTCompiler::compile(const Program& program, 
                          const std::string& outputFile,
                          int optimizationLevel) {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, 
              "Starting AOT compilation to: " << outputFile);
    
    // Initialize the target
    if (!initializeTarget()) {
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, 
                  "Failed to initialize target");
        return false;
    }
    
    // Create target machine
    auto targetMachine = createTargetMachine(optimizationLevel);
    if (!targetMachine) {
        return false;
    }
    
    // Generate LLVM IR
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
              "Generating LLVM IR for AOT compilation");
    std::unique_ptr<llvm::LLVMContext> context;
    std::unique_ptr<llvm::Module> module;
    try {
        std::tie(context, module) = generateIR(program, "astra_program");
    } catch (const std::exception& e) {
        lastError_ = std::string("LLVM IR generation failed: ") + e.what();
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen,
                  "LLVM IR generation failed: " << e.what());
        return false;
    }
    
    // Verify the module
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
              "Verifying LLVM module");
    std::string verifyError;
    llvm::raw_string_ostream verifyStream(verifyError);
    if (llvm::verifyModule(*module, &verifyStream)) {
        lastError_ = "Module verification failed: " + verifyError;
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, 
                  "Module verification failed: " << verifyError);
        return false;
    }
    
    // Create temporary object file name
    std::string objectFile = outputFile + ".o";
    
    // Emit object file
    if (!emitObjectFile(*module, *targetMachine, objectFile)) {
        return false;
    }
    
    // Link to create executable
    if (!linkExecutable(objectFile, outputFile)) {
        // Clean up object file on link failure
        std::remove(objectFile.c_str());
        return false;
    }
    
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, 
              "AOT compilation completed successfully");
    
    return true;
}

bool AOTCompiler::compileToObject(const Program& program,
                                  const std::string& outputFile,
                                  int optimizationLevel) {
    DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, 
              "Compiling to object file: " << outputFile);
    
    // Initialize the target
    if (!initializeTarget()) {
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, 
                  "Failed to initialize target");
        return false;
    }
    
    // Create target machine
    auto targetMachine = createTargetMachine(optimizationLevel);
    if (!targetMachine) {
        return false;
    }
    
    // Generate LLVM IR
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
              "Generating LLVM IR for object compilation");
    std::unique_ptr<llvm::LLVMContext> context;
    std::unique_ptr<llvm::Module> module;
    try {
        std::tie(context, module) = generateIR(program, "astra_program");
    } catch (const std::exception& e) {
        lastError_ = std::string("LLVM IR generation failed: ") + e.what();
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen,
                  "LLVM IR generation failed: " << e.what());
        return false;
    }
    
    // Verify the module
    DEBUG_LOG(DebugLevel::Verbose, DebugCategory::Codegen, 
              "Verifying LLVM module");
    std::string verifyError;
    llvm::raw_string_ostream verifyStream(verifyError);
    if (llvm::verifyModule(*module, &verifyStream)) {
        lastError_ = "Module verification failed: " + verifyError;
        DEBUG_LOG(DebugLevel::Error, DebugCategory::Codegen, 
                  "Module verification failed: " << verifyError);
        return false;
    }
    
    // Emit object file
    bool result = emitObjectFile(*module, *targetMachine, outputFile);
    
    if (result) {
        DEBUG_LOG(DebugLevel::Info, DebugCategory::Codegen, 
                  "Object file compilation completed successfully");
    }
    
    return result;
}

std::string AOTCompiler::getLastError() {
    return lastError_;
}

} // namespace astra

#else // !ASTRA_HAS_LLVM

namespace astra {
// Stub implementations when LLVM is not available
std::string AOTCompiler::lastError_;
std::string AOTCompiler::getLastError() { return "AOT compilation requires LLVM support"; }
}

#endif // ASTRA_HAS_LLVM
