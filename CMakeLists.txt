cmake_minimum_required(VERSION 3.20)
project(Astra LANGUAGES C CXX VERSION 0.1.0)

# =======================
# Compiler Settings
# =======================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ASTRA_ENABLE_BOUNDS_CHECKING "Enable bounds checking for array and string indexing" ON)


# Ensure debug symbols
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

if (ASTRA_ENABLE_BOUNDS_CHECKING AND CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_definitions(ASTRA_BOUNDS_CHECKING=1)
endif()

# =======================
# LLVM Detection
# =======================

find_package(LLVM CONFIG)

if (LLVM_FOUND)
    message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
    message(STATUS "LLVM Config at ${LLVM_DIR}")

    include_directories(${LLVM_INCLUDE_DIRS})
    separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND ${LLVM_DEFINITIONS})
    add_definitions(${LLVM_DEFINITIONS_LIST})

    # LLVM components for JIT compilation (crossplatform)
    llvm_map_components_to_libnames(LLVM_LIBS
            support
            core
            irreader
            asmparser
            bitreader
            orcjit
            native
            target
            executionengine
            runtimedyld
            mc
            mcjit
            passes
            transformutils
            scalaropts
            instcombine
            analysis
    )
else()
    message(WARNING "LLVM not found – building WITHOUT JIT support.")
endif()


# =======================
# Library Targets
# =======================

# MSVC compatibility fix for Debug mode
if (MSVC AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(STATUS "⚠ Forcing MSVC Debug to be LLVM-compatible (/MD + no iterator debugging)")

    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")

    # Override flags MSVC adds by default
    set(CMAKE_CXX_FLAGS_DEBUG "/MD /Zi /Ob0 /Od /D_ITERATOR_DEBUG_LEVEL=0 /DNDEBUG")
    set(CMAKE_C_FLAGS_DEBUG "/MD /Zi /Ob0 /Od /D_ITERATOR_DEBUG_LEVEL=0 /DNDEBUG")

    # Fix link flags too
    set(CMAKE_EXE_LINKER_FLAGS_DEBUG "/DEBUG /INCREMENTAL:NO")
endif()

# astra_runtime: C runtime library
add_library(astra_runtime STATIC
        astra/runtime/runtime.c
)

target_include_directories(astra_runtime PUBLIC
        ${CMAKE_SOURCE_DIR}/astra/runtime
)

# astra_stdlib: Standard library (header-only, interface library)
add_library(astra_stdlib INTERFACE)

target_include_directories(astra_stdlib INTERFACE
        ${CMAKE_SOURCE_DIR}/astra/src/stdlib
)

# astra_lib: Core C++ library
add_library(astra_lib STATIC
        astra/src/lexer/Lexer.cpp
        astra/src/parser/Parser.cpp
        astra/src/semantic/Infer.cpp
        astra/src/codegen/LLVMEmitter.cpp
        astra/src/codegen/JIT.cpp
        astra/src/codegen/AOTCompiler.cpp
        astra/src/runtime/ARC.cpp
        astra/src/runtime/Builtins.cpp
        astra/src/runtime/Region.cpp
        astra/src/interpreter/Interpreter.cpp
)

target_include_directories(astra_lib PUBLIC
        ${CMAKE_SOURCE_DIR}/astra/src
)

target_link_libraries(astra_lib PUBLIC astra_stdlib)

if (LLVM_FOUND)
    target_link_libraries(astra_lib PUBLIC ${LLVM_LIBS})
    target_compile_definitions(astra_lib PUBLIC ASTRA_HAS_LLVM=1)
endif()

# =======================
# Build Executable
# =======================

add_executable(astra
        astra/src/main.cpp
)

target_link_libraries(astra PRIVATE
        astra_lib
)

# =======================
# Testing Support
# =======================

enable_testing()

include(FetchContent)
FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.4.0
)
FetchContent_MakeAvailable(Catch2)

add_executable(astra_tests
        astra/tests/test_lexer.cpp
        astra/tests/test_stdlib.cpp
        astra/tests/test_parser.cpp
        astra/tests/test_debug_logger.cpp
        astra/tests/test_interpreter_debug.cpp
)

target_link_libraries(astra_tests PRIVATE
        astra_lib
        Catch2::Catch2WithMain
)

include(Catch)
catch_discover_tests(astra_tests)

# =======================
# LSP Server Binary
# =======================

add_executable(astra_lsp
        astra/src/lsp/LanguageServerMain.cpp
)

target_link_libraries(astra_lsp PRIVATE
        astra_lib
)

# =======================
# Optional Dependencies
# =======================

# libcurl for networking and package registry
find_package(CURL)
if(CURL_FOUND)
    message(STATUS "Found libcurl - networking support enabled")
        if(TARGET CURL::libcurl)
                target_link_libraries(astra_lib PUBLIC CURL::libcurl)
        else()
                target_link_libraries(astra_lib PUBLIC ${CURL_LIBRARIES})
                target_include_directories(astra_lib PUBLIC ${CURL_INCLUDE_DIRS})
        endif()
        target_compile_definitions(astra_lib PUBLIC ASTRA_HAS_CURL=1)
else()
    message(WARNING "libcurl not found - networking support disabled")
endif()

# =======================
# Installation (Optional)
# =======================

install(TARGETS astra astra_lsp
        RUNTIME DESTINATION bin
)

message(STATUS "Astra build configured successfully.")
