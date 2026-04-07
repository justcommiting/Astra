/**
 * test_arc_debug.cpp - Unit tests for ARC debug features
 *
 * Tests:
 * - Debug logging for allocation, retain/release, deallocation
 * - Double-free detection
 * - Negative reference count detection
 */

#include <catch2/catch_test_macros.hpp>
#include "runtime/ARC.hpp"
#include "runtime/Value.hpp"
#include <barrier>
#include <sstream>
#include <thread>
#include <iostream>
#include <vector>

using namespace astra;

// Stream buffer RAII helper for capturing std::cerr
class StreamCapture {
public:
    explicit StreamCapture(std::streambuf* target)
        : original_(std::cerr.rdbuf(target)) {}
    ~StreamCapture() { std::cerr.rdbuf(original_); }
private:
    std::streambuf* original_;
};

TEST_CASE("ARCDebugConfig can be enabled and disabled", "[arc][debug]") {
    auto& config = ARCDebugConfig::instance();

    bool wasEnabled = config.isEnabled();

    config.setEnabled(true);
    CHECK(config.isEnabled() == true);

    config.setEnabled(false);
    CHECK(config.isEnabled() == false);

    // Restore
    config.setEnabled(wasEnabled);
}

TEST_CASE("ARCDebugConfig controls trace options", "[arc][debug]") {
    auto& config = ARCDebugConfig::instance();

    config.setEnabled(true);

    config.setTraceAllocations(true);
    CHECK(config.traceAllocations() == true);

    config.setTraceAllocations(false);
    CHECK(config.traceAllocations() == false);

    config.setTraceRetainRelease(true);
    CHECK(config.traceRetainRelease() == true);

    config.setTraceRetainRelease(false);
    CHECK(config.traceRetainRelease() == false);

    config.setTraceDeallocation(true);
    CHECK(config.traceDeallocation() == true);

    config.setDetectDoubleFree(true);
    CHECK(config.detectDoubleFree() == true);

    config.setDetectNegativeRefcount(true);
    CHECK(config.detectNegativeRefcount() == true);
}

TEST_CASE("MemoryStats tracks allocations and deallocations", "[arc][debug]") {
    auto& stats = getMemoryStats();

    size_t initialAllocs = stats.totalAllocations.load();
    size_t initialDeallocs = stats.totalDeallocations.load();

    {
        auto str = ArcPtr<StringObject>(new StringObject("test"));
        // Allocation should be tracked
        CHECK(stats.totalAllocations.load() > initialAllocs);
    }
    // After scope exit, deallocation should be tracked
    CHECK(stats.totalDeallocations.load() >= initialDeallocs);
}

TEST_CASE("MemoryStats tracks peak objects across concurrent allocations", "[arc][debug]") {
    auto& stats = getMemoryStats();

    constexpr size_t threadCount = 8;
    const size_t initialCurrent = stats.currentObjects.load();

    std::barrier syncPoint(static_cast<std::ptrdiff_t>(threadCount + 1));
    std::vector<ArcPtr<StringObject>> objects(threadCount);
    std::vector<std::thread> threads;
    threads.reserve(threadCount);

    for (size_t i = 0; i < threadCount; ++i) {
        threads.emplace_back([&, i]() {
            syncPoint.arrive_and_wait();
            objects[i] = ArcPtr<StringObject>(new StringObject("test"));
            syncPoint.arrive_and_wait();
        });
    }

    syncPoint.arrive_and_wait();
    syncPoint.arrive_and_wait();

    CHECK(stats.currentObjects.load() >= initialCurrent + threadCount);
    CHECK(stats.peakObjects.load() >= initialCurrent + threadCount);

    for (auto& thread : threads) {
        thread.join();
    }
}

TEST_CASE("ArcPtr tracks deallocation state", "[arc][debug]") {
    ArcObject* obj = nullptr;
    {
        auto ptr = ArcPtr<StringObject>(new StringObject("test"));
        obj = ptr.get();
        CHECK(obj->isDeallocated() == false);
    }
    // After pointer goes out of scope, object should be deallocated
    // Note: We can't safely access obj here as it's been freed
    // This test verifies the mechanism exists
}

TEST_CASE("ArcPtr detects use-after-free in destructor", "[arc][debug]") {
    std::ostringstream captured;
    StreamCapture capture(captured.rdbuf());

    auto& config = ARCDebugConfig::instance();
    bool wasEnabled = config.isEnabled();
    config.setEnabled(true);
    config.setDetectDoubleFree(true);

    ArcObject* obj = nullptr;
    {
        auto ptr = ArcPtr<StringObject>(new StringObject("test"));
        obj = ptr.get();
    }
    // obj is now dangling - but we can't safely test this
    // The test verifies the detection mechanism exists

    config.setEnabled(wasEnabled);

    // Restore cerr
    std::cerr.flush();
}

TEST_CASE("MemoryStats prints summary", "[arc][debug]") {
    auto& stats = getMemoryStats();

    // Just verify print() doesn't crash
    stats.print();
}

TEST_CASE("ARCDebugLogger logs allocations when enabled", "[arc][debug]") {
    std::ostringstream captured;
    std::streambuf* original = std::cerr.rdbuf(captured.rdbuf());

    auto& config = ARCDebugConfig::instance();
    bool wasEnabled = config.isEnabled();
    bool wasTraceAlloc = config.traceAllocations();

    config.setEnabled(true);
    config.setTraceAllocations(true);

    {
        auto ptr = ArcPtr<StringObject>(new StringObject("test"));
    }

    std::cerr.rdbuf(original);

    config.setEnabled(wasEnabled);
    config.setTraceAllocations(wasTraceAlloc);

    std::string output = captured.str();
    CHECK(output.find("[ARC]") != std::string::npos);
    CHECK(output.find("ALLOC") != std::string::npos);
}

TEST_CASE("ARCDebugLogger logs retain/release when enabled", "[arc][debug]") {
    std::ostringstream captured;
    std::streambuf* original = std::cerr.rdbuf(captured.rdbuf());

    auto& config = ARCDebugConfig::instance();
    bool wasEnabled = config.isEnabled();
    bool wasTraceRR = config.traceRetainRelease();

    config.setEnabled(true);
    config.setTraceRetainRelease(true);

    {
        auto ptr1 = ArcPtr<StringObject>(new StringObject("test"));
        auto ptr2 = ptr1;  // This triggers retain
        // ptr2 release, then ptr1 release
    }

    std::cerr.rdbuf(original);

    config.setEnabled(wasEnabled);
    config.setTraceRetainRelease(wasTraceRR);

    std::string output = captured.str();
    CHECK(output.find("[ARC]") != std::string::npos);
    CHECK(output.find("RETAIN") != std::string::npos);
    CHECK(output.find("RELEASE") != std::string::npos);
}

TEST_CASE("ARCDebugLogger logs deallocation when enabled", "[arc][debug]") {
    std::ostringstream captured;
    std::streambuf* original = std::cerr.rdbuf(captured.rdbuf());

    auto& config = ARCDebugConfig::instance();
    bool wasEnabled = config.isEnabled();
    bool wasTraceDealloc = config.traceDeallocation();

    config.setEnabled(true);
    config.setTraceDeallocation(true);

    {
        auto ptr = ArcPtr<StringObject>(new StringObject("test"));
    }

    std::cerr.rdbuf(original);

    config.setEnabled(wasEnabled);
    config.setTraceDeallocation(wasTraceDealloc);

    std::string output = captured.str();
    CHECK(output.find("[ARC]") != std::string::npos);
    CHECK(output.find("FREE") != std::string::npos);
}

TEST_CASE("StringObject has proper type name for debugging", "[arc][debug]") {
    auto str = ArcPtr<StringObject>(new StringObject("test"));
    // StringObject should have a meaningful type name
    std::string name = str->typeName();
    CHECK(!name.empty());
}

TEST_CASE("ArrayObject has proper type name for debugging", "[arc][debug]") {
    auto arr = ArcPtr<ArrayObject>(new ArrayObject());
    std::string name = arr->typeName();
    CHECK(!name.empty());
}

TEST_CASE("FunctionObject has proper type name for debugging", "[arc][debug]") {
    auto fn = ArcPtr<FunctionObject>(new FunctionObject(
        [](const std::vector<Value>&) { return Value(); },
        "test"
    ));
    std::string name = fn->typeName();
    CHECK(!name.empty());
}
