cmake_minimum_required(VERSION 3.20)
project(Astra VERSION 0.1.0 LANGUAGES CXX C)

# Set C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Bounds checking for array access
# Enabled by default in Debug mode, can be explicitly controlled
option(ASTRA_ENABLE_BOUNDS_CHECKING "Enable bounds checking for array access" ON)

if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR CMAKE_BUILD_TYPE STREQUAL "debug")
    set(ASTRA_DEBUG_MODE_DEFAULT ON)
else()
    set(ASTRA_DEBUG_MODE_DEFAULT OFF)
endif()

option(ASTRA_DEBUG_MODE "Enable debug mode features (bounds checking, extra validation)" ${ASTRA_DEBUG_MODE_DEFAULT})

if(ASTRA_ENABLE_BOUNDS_CHECKING OR ASTRA_DEBUG_MODE)
    add_compile_definitions(ASTRA_BOUNDS_CHECKING=1)
endif()

if(ASTRA_DEBUG_MODE)
    add_compile_definitions(ASTRA_DEBUG_MODE=1)
endif()

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        add_compile_options(-Wno-gnu-zero-variadic-macro-arguments)
    endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/W4)
endif()

# Find LLVM
find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")
message(STATUS "LLVM include dir: ${LLVM_INCLUDE_DIRS}")
message(STATUS "LLVM libraries: ${LLVM_AVAILABLE_LIBS}")

# Add LLVM definitions
add_definitions(${LLVM_DEFINITIONS})

# Include directories
include_directories(${LLVM_INCLUDE_DIRS})
include_directories(${CMAKE_SOURCE_DIR}/src)

# Separate system headers to suppress warnings
include_directories(SYSTEM ${LLVM_INCLUDE_DIRS})

# Source files for the Astra compiler
set(ASTRA_SOURCES
    src/main.cpp
    src/lexer/Lexer.cpp
    src/parser/Parser.cpp
    src/interpreter/Interpreter.cpp
    src/runtime/ARC.cpp
    src/runtime/Builtins.cpp
    src/runtime/Region.cpp
    src/codegen/LLVMEmitter.cpp
    src/codegen/JIT.cpp
    src/codegen/AOTCompiler.cpp
    src/semantic/Infer.cpp
)

# Header files
set(ASTRA_HEADERS
    src/lexer/Token.hpp
    src/lexer/Lexer.hpp
    src/parser/AST.hpp
    src/parser/Parser.hpp
    src/interpreter/Interpreter.hpp
    src/runtime/Value.hpp
    src/runtime/ARC.hpp
    src/runtime/Region.hpp
    src/runtime/Builtins.hpp
    src/codegen/LLVMEmitter.hpp
    src/codegen/JIT.hpp
    src/codegen/AOTCompiler.hpp
    src/codegen/LLVMSuppress.hpp
    src/semantic/TypeSystem.hpp
    src/semantic/Infer.hpp
    src/debug/DebugLogger.hpp
    src/error/ErrorReporter.hpp
)

# Create executable
add_executable(astra ${ASTRA_SOURCES} ${ASTRA_HEADERS})

# Add LLVM libraries - include ORC for JIT and AArch64 for macOS ARM64
llvm_map_components_to_libnames(llvm_libs Support Passes Core Analysis IPO BitWriter Target Option InstCombine ScalarOpts ObjCARCOpts TransformUtils IRReader Codegen ExecutionEngine OrcJIT OrcShared OrcTargetProcess RuntimeDyld Interpreter AArch64CodeGen AArch64AsmParser AArch64Desc AArch64Info AArch64Utils)
list(REMOVE_DUPLICATES llvm_libs)
target_link_libraries(astra PRIVATE ${llvm_libs})

# Find and link curl for async HTTP
find_package(CURL QUIET)
if(CURL_FOUND)
    target_link_libraries(astra PRIVATE CURL::libcurl)
    add_compile_definitions(ASTRA_HAS_CURL=1)
endif()

# Platform-specific libraries
if(UNIX)
    target_link_libraries(astra PRIVATE pthread)
    if(APPLE)
        # On macOS, link against system libcurl if not found
        if(NOT CURL_FOUND)
            target_link_libraries(astra PRIVATE "-lcurl")
            add_compile_definitions(ASTRA_HAS_CURL=1)
        endif()
    else()
        target_link_libraries(astra PRIVATE dl)
    endif()
endif()

# Define ASTRA_HAS_LLVM when LLVM is available
target_compile_definitions(astra PRIVATE ASTRA_HAS_LLVM=1)

# Install target
install(TARGETS astra DESTINATION bin)

# ============================================================================
# Testing with Catch2
# ============================================================================

option(BUILD_TESTS "Build unit tests" ON)

if(BUILD_TESTS)
    include(FetchContent)

    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.7.0
    )

    FetchContent_MakeAvailable(Catch2)

    # Lightweight runtime tests (no LLVM dependency - minimal memory footprint)
    # Each test file has its own main(), so build them as separate executables

    # Runtime sources needed for tests
    set(RUNTIME_SOURCES
        src/runtime/ARC.cpp
        src/runtime/Region.cpp
        src/runtime/Builtins.cpp
        src/semantic/Infer.cpp
    )

    set(INTERPRETER_TEST_SOURCES
        src/lexer/Lexer.cpp
        src/parser/Parser.cpp
        src/interpreter/Interpreter.cpp
    )

    # ARC cycle detection tests
    add_executable(test_arc_cycle_detection tests/test_arc_cycle_detection.cpp ${RUNTIME_SOURCES})
    target_link_libraries(test_arc_cycle_detection PRIVATE pthread)

    # Environment lifetime regression tests
    add_executable(test_environment_lifetime tests/test_environment_lifetime.cpp ${RUNTIME_SOURCES} ${INTERPRETER_TEST_SOURCES})
    target_link_libraries(test_environment_lifetime PRIVATE pthread)
    if(CURL_FOUND)
        target_link_libraries(test_environment_lifetime PRIVATE CURL::libcurl)
    endif()

    # Integration tests
    add_executable(test_integration tests/test_integration.cpp ${RUNTIME_SOURCES})
    target_link_libraries(test_integration PRIVATE pthread)

    # Full test suite with LLVM (memory-intensive - optional)
    option(BUILD_FULL_TESTS "Build full test suite with LLVM" OFF)

    if(BUILD_FULL_TESTS)
        # Test sources (exclude main.cpp - use Catch2's main instead)
        set(TEST_SOURCES
            tests/test_lexer.cpp
            tests/test_parser.cpp
            tests/test_interpreter_debug.cpp
            tests/test_debug_logger.cpp
            tests/test_stdlib.cpp
            tests/test_arc_debug.cpp
            tests/test_return_types.cpp
            tests/test_cli.cpp
            tests/test_async_http.cpp
            tests/test_examples.cpp
        )

        # Compiler sources for tests (exclude main.cpp)
        set(TEST_COMPILER_SOURCES
            src/lexer/Lexer.cpp
            src/parser/Parser.cpp
            src/interpreter/Interpreter.cpp
            src/runtime/ARC.cpp
            src/runtime/Builtins.cpp
            src/runtime/Region.cpp
            src/codegen/LLVMEmitter.cpp
            src/codegen/JIT.cpp
            src/codegen/AOTCompiler.cpp
            src/semantic/Infer.cpp
        )

        add_executable(astra_tests ${TEST_SOURCES} ${TEST_COMPILER_SOURCES})

        target_link_libraries(astra_tests PRIVATE
            Catch2::Catch2WithMain
            ${llvm_libs}
        )

        # Link curl for async HTTP tests
        if(CURL_FOUND)
            target_link_libraries(astra_tests PRIVATE CURL::libcurl)
        endif()

        if(UNIX)
            target_link_libraries(astra_tests PRIVATE pthread dl)
        endif()

        target_compile_definitions(astra_tests PRIVATE ASTRA_HAS_LLVM=1)

        # Enable testing
        enable_testing()
        add_test(NAME astra_tests COMMAND astra_tests)
    endif()

    # Always enable runtime tests (lightweight, no LLVM)
    enable_testing()
    add_test(NAME test_arc_cycle_detection COMMAND test_arc_cycle_detection)
    add_test(NAME test_environment_lifetime COMMAND test_environment_lifetime)
    add_test(NAME test_integration COMMAND test_integration)
endif()

# ============================================================================
# Examples
# ============================================================================

# Add a helper to run examples
# Examples can be run with: ./astra examples/<name>.astra
