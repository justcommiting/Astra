/**
 * ARC.hpp - Automatic Reference Counting with debug support for Astra
 *
 * Features:
 * - Reference counting for heap-allocated objects
 * - Debug logging for allocation, retain/release, deallocation
 * - Double-free detection
 * - Negative reference count detection
 * - Memory lifecycle tracing via --debug=arc flag
 */

#ifndef ASTRA_ARC_HPP
#define ASTRA_ARC_HPP

#include <atomic>
#include <cstdint>
#include <cstddef>
#include <iostream>
#include <string>
#include <unordered_set>
#include <mutex>

namespace astra {

// Forward declarations
class ArcObject;

/**
 * ARC Debug configuration.
 */
struct ARCDebugConfig {
    static ARCDebugConfig& instance() {
        static ARCDebugConfig config;
        return config;
    }

    void setEnabled(bool enable) { enabled_ = enable; }
    bool isEnabled() const { return enabled_; }

    void setTraceAllocations(bool trace) { traceAllocations_ = trace; }
    void setTraceRetainRelease(bool trace) { traceRetainRelease_ = trace; }
    void setTraceDeallocation(bool trace) { traceDeallocation_ = trace; }
    void setDetectDoubleFree(bool detect) { detectDoubleFree_ = detect; }
    void setDetectNegativeRefcount(bool detect) { detectNegativeRefcount_ = detect; }

    bool traceAllocations() const { return enabled_ && traceAllocations_; }
    bool traceRetainRelease() const { return enabled_ && traceRetainRelease_; }
    bool traceDeallocation() const { return enabled_ && traceDeallocation_; }
    bool detectDoubleFree() const { return detectDoubleFree_; }
    bool detectNegativeRefcount() const { return detectNegativeRefcount_; }

private:
    ARCDebugConfig()
        : enabled_(false)
        , traceAllocations_(false)
        , traceRetainRelease_(true)
        , traceDeallocation_(true)
        , detectDoubleFree_(true)
        , detectNegativeRefcount_(true) {}

    bool enabled_;
    bool traceAllocations_;
    bool traceRetainRelease_;
    bool traceDeallocation_;
    bool detectDoubleFree_;
    bool detectNegativeRefcount_;
};

/**
 * ARC Debug logger for memory lifecycle tracing.
 */
class ARCDebugLogger {
public:
    static ARCDebugLogger& instance() {
        static ARCDebugLogger logger;
        return logger;
    }

    void logAllocation(const ArcObject* obj, const std::string& typeName) {
        if (!ARCDebugConfig::instance().traceAllocations()) return;

        std::lock_guard<std::mutex> lock(mutex_);
        std::cerr << "[ARC] ALLOC " << obj << " : " << typeName << "\n";
    }

    void logRetain(const ArcObject* obj, int32_t oldCount, int32_t newCount) {
        if (!ARCDebugConfig::instance().traceRetainRelease()) return;

        std::lock_guard<std::mutex> lock(mutex_);
        std::cerr << "[ARC] RETAIN " << obj << " : refCount " << oldCount << " -> " << newCount << "\n";
    }

    void logRelease(const ArcObject* obj, int32_t oldCount, int32_t newCount) {
        if (!ARCDebugConfig::instance().traceRetainRelease()) return;

        std::lock_guard<std::mutex> lock(mutex_);
        std::cerr << "[ARC] RELEASE " << obj << " : refCount " << oldCount << " -> " << newCount << "\n";
    }

    void logDeallocation(const ArcObject* obj, const std::string& typeName) {
        if (!ARCDebugConfig::instance().traceDeallocation()) return;

        std::lock_guard<std::mutex> lock(mutex_);
        std::cerr << "[ARC] FREE " << obj << " : " << typeName << "\n";
    }

    void logDoubleFree(const ArcObject* obj) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::cerr << "[ARC] ERROR: Double-free detected at " << obj << "\n";
        std::cerr << "       This object has already been deallocated.\n";
    }

    void logNegativeRefcount(const ArcObject* obj, int32_t count) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::cerr << "[ARC] ERROR: Negative reference count at " << obj << "\n";
        std::cerr << "       refCount = " << count << "\n";
    }

    void registerObject(const ArcObject* obj) {
        if (!ARCDebugConfig::instance().detectDoubleFree()) return;

        std::lock_guard<std::mutex> lock(mutex_);
        allocatedObjects_.insert(obj);
    }

    void unregisterObject(const ArcObject* obj) {
        if (!ARCDebugConfig::instance().detectDoubleFree()) return;

        std::lock_guard<std::mutex> lock(mutex_);
        auto it = allocatedObjects_.find(obj);
        if (it != allocatedObjects_.end()) {
            allocatedObjects_.erase(it);
        }
    }

    bool isAllocated(const ArcObject* obj) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return allocatedObjects_.find(obj) != allocatedObjects_.end();
    }

private:
    ARCDebugLogger() = default;

    mutable std::mutex mutex_;
    std::unordered_set<const ArcObject*> allocatedObjects_;
};

/**
 * Memory statistics with debug support.
 */
struct MemoryStats {
    std::atomic<size_t> totalAllocations{0};
    std::atomic<size_t> totalDeallocations{0};
    std::atomic<size_t> currentObjects{0};
    std::atomic<size_t> peakObjects{0};
    std::atomic<size_t> totalBytesAllocated{0};
    std::atomic<size_t> doubleFreeDetections{0};
    std::atomic<size_t> negativeRefcountDetections{0};

    void print() const {
        std::cerr << "=== ARC Memory Statistics ===\n"
                  << "  Total allocations:     " << totalAllocations.load() << "\n"
                  << "  Total deallocations:   " << totalDeallocations.load() << "\n"
                  << "  Current objects:       " << currentObjects.load() << "\n"
                  << "  Peak objects:          " << peakObjects.load() << "\n"
                  << "  Total bytes allocated: " << totalBytesAllocated.load() << "\n";
        if (doubleFreeDetections.load() > 0) {
            std::cerr << "  Double-free detected:  " << doubleFreeDetections.load() << " (MEMORY CORRUPTION RISK)\n";
        }
        if (negativeRefcountDetections.load() > 0) {
            std::cerr << "  Negative refcount:     " << negativeRefcountDetections.load() << " (USE-AFTER-FREE RISK)\n";
        }
        std::cerr << "===========================\n";
    }
};

/**
 * Get global memory stats.
 */
MemoryStats& getMemoryStats();

/**
 * Print memory statistics with debug info.
 */
void printARCStats();

/**
 * Print memory statistics (deprecated, use printARCStats).
 */
inline void printStats() { printARCStats(); }

} // namespace astra

#endif // ASTRA_ARC_HPP
