    /**
 * LLVMSuppress.hpp - LLVM header warning suppression for cross-platform builds
 * 
 * This header provides macros to suppress warnings that originate from LLVM headers.
 * LLVM headers generate various warnings on different compilers (especially MSVC)
 * that are not our responsibility to fix. This wrapper ensures clean compilation.
 * 
 * Usage:
 *   ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN
 *   #include <llvm/IR/...>
 *   ASTRA_LLVM_SUPPRESS_WARNINGS_END
 */

#ifndef ASTRA_LLVM_SUPPRESS_HPP
#define ASTRA_LLVM_SUPPRESS_HPP

#ifdef _MSC_VER
// MSVC warnings from LLVM headers
// C4624: destructor was implicitly defined as deleted (from Operator.h)
// C4244: conversion from '_Ty' to '_Ty2', possible loss of data
// C4267: conversion from 'size_t' to '_Ty', possible loss of data
// C4146: unary minus operator applied to unsigned type, result still unsigned
// C4141: 'inline' used more than once

#define ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN \
    __pragma(warning(push)) \
    __pragma(warning(disable: 4624)) \
    __pragma(warning(disable: 4244)) \
    __pragma(warning(disable: 4267)) \
    __pragma(warning(disable: 4146)) \
    __pragma(warning(disable: 4141))

#define ASTRA_LLVM_SUPPRESS_WARNINGS_END \
    __pragma(warning(pop))

#elif defined(__clang__)
// Clang warnings from LLVM headers
#define ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic ignored \"-Wunused-parameter\"")

#define ASTRA_LLVM_SUPPRESS_WARNINGS_END \
    _Pragma("clang diagnostic pop")

#elif defined(__GNUC__)
// GCC warnings from LLVM headers
#define ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN \
    _Pragma("GCC diagnostic push") \
    _Pragma("GCC diagnostic ignored \"-Wunused-parameter\"")

#define ASTRA_LLVM_SUPPRESS_WARNINGS_END \
    _Pragma("GCC diagnostic pop")

#else
// Unknown compiler - no suppression
#define ASTRA_LLVM_SUPPRESS_WARNINGS_BEGIN
#define ASTRA_LLVM_SUPPRESS_WARNINGS_END

#endif

#endif // ASTRA_LLVM_SUPPRESS_HPP
