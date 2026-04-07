/**
 * ARC.cpp - Automatic Reference Counting implementation for Astra
 *
 * Implements:
 * - Reference counting for heap-allocated objects
 * - Cycle detection via CycleDetector (in Value.hpp)
 * - Copy-on-write semantics for shared mutable data
 * - Debug features for detecting use-after-free and double-free
 */

#include "ARC.hpp"
#include <iostream>

namespace astra {

/**
 * Get global memory stats.
 */
MemoryStats& getMemoryStats() {
    static MemoryStats stats;
    return stats;
}

/**
 * Print memory statistics with debug info.
 */
void printARCStats() {
    const auto& stats = getMemoryStats();
    std::cerr << "=== ARC Memory Statistics ===\n"
              << "  Total allocations:     " << stats.totalAllocations.load() << "\n"
              << "  Total deallocations:   " << stats.totalDeallocations.load() << "\n"
              << "  Current objects:       " << stats.currentObjects.load() << "\n"
              << "  Peak objects:          " << stats.peakObjects.load() << "\n"
              << "  Total bytes allocated: " << stats.totalBytesAllocated.load() << "\n";
    if (stats.doubleFreeDetections.load() > 0) {
        std::cerr << "  Double-free detected:  " << stats.doubleFreeDetections.load() << " (MEMORY CORRUPTION RISK)\n";
    }
    if (stats.negativeRefcountDetections.load() > 0) {
        std::cerr << "  Negative refcount:     " << stats.negativeRefcountDetections.load() << " (USE-AFTER-FREE RISK)\n";
    }
    std::cerr << "===========================\n";
}

} // namespace astra
