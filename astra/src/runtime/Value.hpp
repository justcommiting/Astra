/**
 * Value.hpp - Runtime value representation for Astra
 *
 * All values go through a runtime-managed representation.
 * Uses ARC (Automatic Reference Counting) for memory management.
 * Supports copy-on-write semantics for shared mutable data.
 */

#ifndef ASTRA_VALUE_HPP
#define ASTRA_VALUE_HPP

#include <variant>
#include <string>
#include <memory>
#include <vector>
#include <cstdint>
#include <functional>
#include <atomic>
#include <unordered_map>
#include <mutex>
#include <algorithm>
#include <iostream>
#include "ARC.hpp"

namespace astra {

// Forward declarations
class ArcObject;
class StringObject;
class ArrayObject;
class MapObject;
class FunctionObject;
class GridObject;

/**
 * Reference-counted object base class.
 * All heap-allocated values inherit from this.
 * Supports cycle detection via mark-and-sweep.
 * Includes debug features for detecting use-after-free and double-free bugs.
 */
class ArcObject {
public:
    ArcObject()
        : refCount_(1)
        , weakCount_(0)
        , marked_(false)
        , candidate_(false)
        , deallocated_(false) {
        // Register for double-free detection
        if (ARCDebugConfig::instance().detectDoubleFree()) {
            ARCDebugLogger::instance().registerObject(this);
        }
        // Log allocation
        ARCDebugLogger::instance().logAllocation(this, typeName());
        // Update stats
        auto& stats = getMemoryStats();
        stats.totalAllocations.fetch_add(1, std::memory_order_relaxed);
        stats.currentObjects.fetch_add(1, std::memory_order_relaxed);
        size_t cur = stats.currentObjects.load(std::memory_order_relaxed);
        size_t peak = stats.peakObjects.load(std::memory_order_relaxed);
        while (cur > peak && !stats.peakObjects.compare_exchange_weak(
                                 peak,
                                 cur,
                                 std::memory_order_relaxed,
                                 std::memory_order_relaxed)) {
        }
    }

    virtual ~ArcObject() {
        // Mark as deallocated before actual destruction
        deallocated_ = true;
        // Unregister for double-free detection
        if (ARCDebugConfig::instance().detectDoubleFree()) {
            ARCDebugLogger::instance().unregisterObject(this);
        }
        // Log deallocation
        ARCDebugLogger::instance().logDeallocation(this, typeName());
        // Update stats
        getMemoryStats().totalDeallocations.fetch_add(1);
        getMemoryStats().currentObjects.fetch_sub(1);
    }

    // Non-copyable, non-movable
    ArcObject(const ArcObject&) = delete;
    ArcObject& operator=(const ArcObject&) = delete;
    ArcObject(ArcObject&&) = delete;
    ArcObject& operator=(ArcObject&&) = delete;

    /**
     * Get type name for debug logging.
     * Override in derived classes for more specific names.
     */
    virtual std::string typeName() const { return "ArcObject"; }

    /**
     * Increment reference count with debug logging.
     */
    void retain() {
        int32_t oldCount = refCount_.load(std::memory_order_relaxed);
        int32_t newCount = refCount_.fetch_add(1, std::memory_order_relaxed) + 1;

        // Check for use-after-free (retaining a deallocated object)
        if (deallocated_) {
            std::cerr << "[ARC] ERROR: Attempting to retain deallocated object at " << this << "\n";
            std::cerr << "       This is a USE-AFTER-FREE bug.\n";
        }

        ARCDebugLogger::instance().logRetain(this, oldCount, newCount);
    }

    /**
     * Decrement reference count with debug logging.
     * Returns true if object should be deallocated.
     */
    bool release() {
        int32_t oldCount = refCount_.load(std::memory_order_relaxed);
        int32_t newCount = refCount_.fetch_sub(1, std::memory_order_acq_rel) - 1;

        ARCDebugLogger::instance().logRelease(this, oldCount, newCount);

        // Check for negative reference count (indicates release without retain)
        if (newCount < 0 && ARCDebugConfig::instance().detectNegativeRefcount()) {
            ARCDebugLogger::instance().logNegativeRefcount(this, newCount);
            getMemoryStats().negativeRefcountDetections.fetch_add(1);
            // Don't delete - this would cause double-free
            return false;
        }

        // Check for double-free (releasing already deallocated object)
        if (deallocated_ && ARCDebugConfig::instance().detectDoubleFree()) {
            ARCDebugLogger::instance().logDoubleFree(this);
            getMemoryStats().doubleFreeDetections.fetch_add(1);
            return false;  // Don't delete again
        }

        if (oldCount == 1) {
            return true;  // Time to deallocate
        }
        return false;
    }

    /**
     * Get current reference count.
     */
    int32_t getRefCount() const {
        return refCount_.load(std::memory_order_relaxed);
    }

    /**
     * Check if this object is uniquely owned (can be modified in-place).
     */
    bool isUnique() const {
        return refCount_.load(std::memory_order_relaxed) == 1;
    }

    /**
     * Check if this object has been deallocated (for debugging).
     */
    bool isDeallocated() const {
        return deallocated_;
    }

    /**
     * Increment weak reference count.
     */
    void retainWeak() {
        weakCount_.fetch_add(1, std::memory_order_relaxed);
    }

    /**
     * Decrement weak reference count.
     */
    void releaseWeak() {
        weakCount_.fetch_sub(1, std::memory_order_relaxed);
    }

    /**
     * Clone this object (for copy-on-write).
     * Derived classes must override this.
     */
    virtual ArcObject* clone() const = 0;

    /**
     * Get all child objects referenced by this object.
     * Override in derived classes to enable cycle detection.
     */
    virtual std::vector<ArcObject*> getChildren() const {
        return {};  // Default: no children
    }

    // Cycle detection support
    bool isMarked() const { return marked_; }
    void setMarked(bool marked) { marked_ = marked; }
    bool isCandidate() const { return candidate_; }
    void setCandidate(bool candidate) { candidate_ = candidate; }

protected:
    // Helper for derived classes to log their type names
    static std::string makeTypeName(const std::string& name) { return name; }

private:
    std::atomic<int32_t> refCount_;
    std::atomic<int32_t> weakCount_;
    mutable bool marked_;      // For cycle detection marking
    mutable bool candidate_;   // Cycle candidate flag
    bool deallocated_;         // Track if object has been deallocated
};

/**
 * Smart pointer for ARC-managed objects.
 */
template<typename T>
class ArcPtr {
public:
    ArcPtr() : ptr_(nullptr) {}

    explicit ArcPtr(T* ptr) : ptr_(ptr) {}

    ArcPtr(const ArcPtr& other) : ptr_(other.ptr_) {
        if (ptr_) ptr_->retain();
    }

    ArcPtr(ArcPtr&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    ~ArcPtr() {
        if (ptr_) {
            // Check for use-after-free (dereferencing a dangling pointer)
            if (ptr_->isDeallocated() && ARCDebugConfig::instance().detectDoubleFree()) {
                std::cerr << "[ARC] ERROR: ArcPtr destructor accessing deallocated object at "
                          << ptr_ << "\n";
                std::cerr << "       This is a USE-AFTER-FREE bug.\n";
            }
            if (ptr_->release()) {
                delete ptr_;
            }
        }
    }

    ArcPtr& operator=(const ArcPtr& other) {
        if (this != &other) {
            if (ptr_ && ptr_->release()) {
                delete ptr_;
            }
            ptr_ = other.ptr_;
            if (ptr_) ptr_->retain();
        }
        return *this;
    }

    ArcPtr& operator=(ArcPtr&& other) noexcept {
        if (this != &other) {
            if (ptr_ && ptr_->release()) {
                delete ptr_;
            }
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    T* get() const { return ptr_; }
    T* operator->() const { return ptr_; }
    T& operator*() const { return *ptr_; }
    explicit operator bool() const { return ptr_ != nullptr; }

    /**
     * Create a copy for modification (copy-on-write).
     * If the object is uniquely owned, returns this.
     * Otherwise, creates a copy and returns the new pointer.
     */
    template<typename U>
    ArcPtr<U> copyOnWrite() const {
        if (!ptr_) {
            return ArcPtr<U>();
        }
        if (ptr_->isUnique()) {
            // Returning a second ArcPtr owner to the same object requires retain().
            ptr_->retain();
            return ArcPtr<U>(static_cast<U*>(ptr_));
        }
        // Create a copy
        return ArcPtr<U>(static_cast<U*>(ptr_->clone()));
    }

private:
    T* ptr_;
};

/**
 * String object with ARC management.
 */
class StringObject : public ArcObject {
public:
    explicit StringObject(const std::string& value) : value_(value) {}
    explicit StringObject(std::string&& value) : value_(std::move(value)) {}

    const std::string& value() const { return value_; }
    std::string& mutableValue() { return value_; }

    StringObject* clone() const override {
        return new StringObject(value_);
    }

    std::vector<ArcObject*> getChildren() const override {
        return {};  // Strings have no child ArcObjects
    }

    std::string typeName() const override {
        return "StringObject";
    }

private:
    std::string value_;
};

// Forward declaration for FunctionObject
class FunctionObject;

/**
 * Runtime value type - the main value representation.
 *
 * Values are either:
 * - Immediate values (stored inline): int, float, bool, none
 * - Heap-allocated objects (ARC managed): string, array, map, function
 *
 * Defined early so other classes can use std::vector<Value>.
 * Note: Methods that access ArrayObject/MapObject are defined inline
 * after all class definitions are complete.
 */
class Value {
public:
    enum class Type {
        None,
        Int,
        Float,
        Bool,
        String,
        Array,
        Map,
        Function,
        Grid
    };

    // Constructors
    Value() : type_(Type::None), intValue_(0), objectValue_(std::monostate{}) {}

    explicit Value(int64_t v) : type_(Type::Int), intValue_(v), objectValue_(std::monostate{}) {}
    explicit Value(double v) : type_(Type::Float), floatValue_(v), objectValue_(std::monostate{}) {}
    explicit Value(bool v) : type_(Type::Bool), boolValue_(v), objectValue_(std::monostate{}) {}

    // Handle C-string literals explicitly to avoid bool conversion
    explicit Value(const char* v)
        : type_(Type::String), intValue_(0), objectValue_(ArcPtr<StringObject>(new StringObject(std::string(v)))) {}

    explicit Value(const std::string& v)
        : type_(Type::String), intValue_(0), objectValue_(ArcPtr<StringObject>(new StringObject(v))) {}

    explicit Value(ArcPtr<StringObject> str)
        : type_(Type::String), intValue_(0), objectValue_(std::move(str)) {}

    explicit Value(ArcPtr<ArrayObject> arr)
        : type_(Type::Array), intValue_(0), objectValue_(std::move(arr)) {}

    explicit Value(ArcPtr<FunctionObject> fn)
        : type_(Type::Function), intValue_(0), objectValue_(std::move(fn)) {}

    // Constructor for Map (defined inline after MapObject is complete)
    explicit Value(ArcPtr<MapObject> map);
    explicit Value(ArcPtr<GridObject> grid);

    // Type checking
    Type type() const { return type_; }
    bool isNone() const { return type_ == Type::None; }
    bool isInt() const { return type_ == Type::Int; }
    bool isFloat() const { return type_ == Type::Float; }
    bool isBool() const { return type_ == Type::Bool; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isMap() const { return type_ == Type::Map; }
    bool isFunction() const { return type_ == Type::Function; }
    bool isGrid() const { return type_ == Type::Grid; }
    bool isNumeric() const { return isInt() || isFloat(); }

    // Value getters
    int64_t asInt() const { return intValue_; }
    double asFloat() const { return floatValue_; }
    bool asBool() const { return boolValue_; }

    const std::string& asString() const {
        auto str = std::get_if<ArcPtr<StringObject>>(&objectValue_);
        if (!str || !(*str)) {
            static const std::string empty = "";
            return empty;
        }
        return (*str)->value();
    }

    const std::vector<Value>& asArray() const;
    const std::unordered_map<std::string, Value>& asMap() const;

    ArcPtr<StringObject> stringObject() const {
        if (auto ptr = std::get_if<ArcPtr<StringObject>>(&objectValue_)) return *ptr;
        return ArcPtr<StringObject>();
    }
    ArcPtr<ArrayObject> arrayObject() const {
        if (auto ptr = std::get_if<ArcPtr<ArrayObject>>(&objectValue_)) return *ptr;
        return ArcPtr<ArrayObject>();
    }
    ArcPtr<MapObject> mapObject() const {
        if (auto ptr = std::get_if<ArcPtr<MapObject>>(&objectValue_)) return *ptr;
        return ArcPtr<MapObject>();
    }
    ArcPtr<FunctionObject> functionObject() const {
        if (auto ptr = std::get_if<ArcPtr<FunctionObject>>(&objectValue_)) return *ptr;
        return ArcPtr<FunctionObject>();
    }
    ArcPtr<GridObject> gridObject() const {
        if (auto ptr = std::get_if<ArcPtr<GridObject>>(&objectValue_)) return *ptr;
        return ArcPtr<GridObject>();
    }

    // Convert to number (coercion)
    double toNumber() const {
        switch (type_) {
            case Type::Int: return static_cast<double>(intValue_);
            case Type::Float: return floatValue_;
            case Type::Bool: return boolValue_ ? 1.0 : 0.0;
            default: return 0.0;
        }
    }

    // Convert to boolean (truthiness)
    bool toBool() const;

    // Convert to string representation
    std::string toString() const;

    // Static factory methods
    static Value none() { return Value(); }
    static Value fromInt(int64_t v) { return Value(v); }
    static Value fromFloat(double v) { return Value(v); }
    static Value fromBool(bool v) { return Value(v); }
    static Value fromString(const std::string& v) { return Value(v); }

private:
    Type type_;

    // Union-like storage for immediate values
    union {
        int64_t intValue_;
        double floatValue_;
        bool boolValue_;
    };

    // Only the active heap object is stored, avoiding pointer overhead on immediate values.
    std::variant<
        std::monostate,
        ArcPtr<StringObject>,
        ArcPtr<ArrayObject>,
        ArcPtr<MapObject>,
        ArcPtr<FunctionObject>,
        ArcPtr<GridObject>
    > objectValue_;
};

/**
 * Array/List object with ARC management.
 * Now that Value is defined, we can use std::vector<Value>.
 */
class ArrayObject : public ArcObject {
public:
    ArrayObject() = default;
    explicit ArrayObject(const std::vector<Value>& elements) : elements_(elements) {}

    const std::vector<Value>& elements() const { return elements_; }
    std::vector<Value>& mutableElements() { return elements_; }

    size_t size() const { return elements_.size(); }

    ArrayObject* clone() const override {
        return new ArrayObject(elements_);
    }

    std::vector<ArcObject*> getChildren() const override;

    std::string typeName() const override {
        return "ArrayObject";
    }

private:
    std::vector<Value> elements_;
};

/**
 * Map/Dictionary object with ARC management.
 * Uses string keys for simplicity.
 */
class MapObject : public ArcObject {
public:
    MapObject() = default;

    // Get value for key
    Value get(const std::string& key) const {
        auto it = entries_.find(key);
        if (it != entries_.end()) {
            return it->second;
        }
        return Value(); // Return none for missing key
    }

    // Set value for key
    void set(const std::string& key, const Value& value) {
        entries_[key] = value;
    }

    // Check if key exists
    bool has(const std::string& key) const {
        return entries_.find(key) != entries_.end();
    }

    // Remove key
    void remove(const std::string& key) {
        entries_.erase(key);
    }

    // Get all keys
    std::vector<std::string> keys() const {
        std::vector<std::string> result;
        for (const auto& [key, value] : entries_) {
            result.push_back(key);
        }
        return result;
    }

    // Get all values
    std::vector<Value> values() const {
        std::vector<Value> result;
        for (const auto& [key, value] : entries_) {
            result.push_back(value);
        }
        return result;
    }

    // Get size
    size_t size() const { return entries_.size(); }

    // Get all entries
    const std::unordered_map<std::string, Value>& entries() const { return entries_; }
    std::unordered_map<std::string, Value>& mutableEntries() { return entries_; }

    MapObject* clone() const override {
        auto* copy = new MapObject();
        copy->entries_ = entries_;
        return copy;
    }

    std::vector<ArcObject*> getChildren() const override;

    std::string typeName() const override {
        return "MapObject";
    }

private:
    std::unordered_map<std::string, Value> entries_;
};

/**
 * Function object with ARC management.
 */
class FunctionObject : public ArcObject {
public:
    using NativeFunction = std::function<Value(const std::vector<Value>&)>;

    // For Astra functions, we'd store the AST node or compiled code
    // For now, just support native functions
    explicit FunctionObject(NativeFunction fn, const std::string& name = "", bool async = false)
        : function_(fn), name_(name), isAsync_(async) {}

    // Call the function
    Value call(const std::vector<Value>& args) const {
        return function_(args);
    }

    const std::string& name() const { return name_; }
    bool isAsync() const { return isAsync_; }

    FunctionObject* clone() const override {
        return new FunctionObject(function_, name_, isAsync_);
    }

    std::vector<ArcObject*> getChildren() const override {
        return {};  // Native functions don't contain ArcObjects
    }

    std::string typeName() const override {
        return "FunctionObject";
    }

private:
    NativeFunction function_;
    std::string name_;
    bool isAsync_;
};

/**
 * Grid object for 2D array abstraction.
 * Defined here to avoid circular dependency with Grid.hpp
 */
class GridObject : public ArcObject {
public:
    GridObject(int64_t w, int64_t h, const Value& defaultValue)
        : width_(w), height_(h) {
        data_.resize(static_cast<size_t>(w * h), defaultValue);
    }

    GridObject* clone() const override {
        auto* copy = new GridObject(width_, height_, Value());
        copy->data_ = data_;
        return copy;
    }

    int64_t width()  const { return width_; }
    int64_t height() const { return height_; }

    /** Read-only view of every cell, for iteration (e.g. grid_count). */
    const std::vector<Value>& cells() const { return data_; }

    /** Fill every cell with the given value. */
    void fillAll(const Value& v) {
        std::fill(data_.begin(), data_.end(), v);
    }

    bool inBounds(int64_t x, int64_t y) const {
        return x >= 0 && x < width_ && y >= 0 && y < height_;
    }

    Value get(int64_t x, int64_t y) const {
        if (!inBounds(x, y)) {
            return Value();
        }
        return data_[index(x, y)];
    }

    void set(int64_t x, int64_t y, const Value& value) {
        if (inBounds(x, y)) {
            data_[index(x, y)] = value;
        }
    }

private:
    int64_t width_;
    int64_t height_;
    std::vector<Value> data_;

    size_t index(int64_t x, int64_t y) const {
        return static_cast<size_t>(y * width_ + x);
    }

    std::vector<ArcObject*> getChildren() const override {
        std::vector<ArcObject*> children;
        for (const auto& v : data_) {
            if (v.type() == Value::Type::String) {
                if (auto strPtr = v.stringObject()) {
                    children.push_back(static_cast<ArcObject*>(strPtr.get()));
                }
            } else if (v.type() == Value::Type::Array) {
                if (auto arrPtr = v.arrayObject()) {
                    children.push_back(static_cast<ArcObject*>(arrPtr.get()));
                }
            } else if (v.type() == Value::Type::Map) {
                if (auto mapPtr = v.mapObject()) {
                    children.push_back(static_cast<ArcObject*>(mapPtr.get()));
                }
            } else if (v.type() == Value::Type::Function) {
                if (auto fnPtr = v.functionObject()) {
                    children.push_back(static_cast<ArcObject*>(fnPtr.get()));
                }
            } else if (v.type() == Value::Type::Grid) {
                if (auto gridPtr = v.gridObject()) {
                    children.push_back(static_cast<ArcObject*>(gridPtr.get()));
                }
            }
        }
        return children;
    }

    std::string typeName() const override {
        return "GridObject";
    }
};

// ============================================================================
// Inline implementations that depend on complete class definitions
// ============================================================================

// Value Map constructor
inline Value::Value(ArcPtr<MapObject> map)
    : type_(Type::Map), intValue_(0), objectValue_(std::move(map)) {}

// Value Grid constructor
inline Value::Value(ArcPtr<GridObject> grid)
    : type_(Type::Grid), intValue_(0), objectValue_(std::move(grid)) {}

// Value::asArray implementation
inline const std::vector<Value>& Value::asArray() const {
    static const std::vector<Value> empty;
    auto arr = std::get_if<ArcPtr<ArrayObject>>(&objectValue_);
    return (arr && *arr) ? (*arr)->elements() : empty;
}

// Value::asMap implementation
inline const std::unordered_map<std::string, Value>& Value::asMap() const {
    static const std::unordered_map<std::string, Value> empty;
    auto map = std::get_if<ArcPtr<MapObject>>(&objectValue_);
    return (map && *map) ? (*map)->entries() : empty;
}

// Value::toBool implementation
inline bool Value::toBool() const {
    switch (type_) {
        case Type::None: return false;
        case Type::Int: return intValue_ != 0;
        case Type::Float: return floatValue_ != 0.0;
        case Type::Bool: return boolValue_;
        case Type::String: {
            auto str = std::get_if<ArcPtr<StringObject>>(&objectValue_);
            return str && *str && !(*str)->value().empty();
        }
        case Type::Array: {
            auto arr = std::get_if<ArcPtr<ArrayObject>>(&objectValue_);
            return arr && *arr && (*arr)->size() > 0;
        }
        case Type::Map: {
            auto map = std::get_if<ArcPtr<MapObject>>(&objectValue_);
            return map && *map && (*map)->size() > 0;
        }
        case Type::Function: return true;
        case Type::Grid: return true;
    }
    return false;
}

// ArrayObject::getChildren implementation
inline std::vector<ArcObject*> ArrayObject::getChildren() const {
    std::vector<ArcObject*> children;
    for (const auto& elem : elements_) {
        if (elem.type() == Value::Type::String) {
            if (auto strPtr = elem.stringObject()) {
                children.push_back(static_cast<ArcObject*>(strPtr.get()));
            }
        } else if (elem.type() == Value::Type::Array) {
            if (auto arrPtr = elem.arrayObject()) {
                children.push_back(static_cast<ArcObject*>(arrPtr.get()));
            }
        } else if (elem.type() == Value::Type::Map) {
            if (auto mapPtr = elem.mapObject()) {
                children.push_back(static_cast<ArcObject*>(mapPtr.get()));
            }
        } else if (elem.type() == Value::Type::Function) {
            if (auto fnPtr = elem.functionObject()) {
                children.push_back(static_cast<ArcObject*>(fnPtr.get()));
            }
        } else if (elem.type() == Value::Type::Grid) {
            if (auto gridPtr = elem.gridObject()) {
                children.push_back(static_cast<ArcObject*>(gridPtr.get()));
            }
        }
    }
    return children;
}

// MapObject::getChildren implementation
inline std::vector<ArcObject*> MapObject::getChildren() const {
    std::vector<ArcObject*> children;
    for (const auto& [key, value] : entries_) {
        if (value.type() == Value::Type::String) {
            if (auto strPtr = value.stringObject()) {
                children.push_back(static_cast<ArcObject*>(strPtr.get()));
            }
        } else if (value.type() == Value::Type::Array) {
            if (auto arrPtr = value.arrayObject()) {
                children.push_back(static_cast<ArcObject*>(arrPtr.get()));
            }
        } else if (value.type() == Value::Type::Map) {
            if (auto mapPtr = value.mapObject()) {
                children.push_back(static_cast<ArcObject*>(mapPtr.get()));
            }
        } else if (value.type() == Value::Type::Function) {
            if (auto fnPtr = value.functionObject()) {
                children.push_back(static_cast<ArcObject*>(fnPtr.get()));
            }
        } else if (value.type() == Value::Type::Grid) {
            if (auto gridPtr = value.gridObject()) {
                children.push_back(static_cast<ArcObject*>(gridPtr.get()));
            }
        }
    }
    return children;
}

// Value::toString implementation
inline std::string Value::toString() const {
    switch (type_) {
        case Type::None: return "none";
        case Type::Int: return std::to_string(intValue_);
        case Type::Float: return std::to_string(floatValue_);
        case Type::Bool: return boolValue_ ? "true" : "false";
        case Type::String: {
            auto str = std::get_if<ArcPtr<StringObject>>(&objectValue_);
            return (str && *str) ? (*str)->value() : "";
        }
        case Type::Array: {
            auto arr = std::get_if<ArcPtr<ArrayObject>>(&objectValue_);
            if (!arr || !(*arr)) return "[]";
            std::string result = "[";
            bool first = true;
            for (const auto& elem : (*arr)->elements()) {
                if (!first) result += ", ";
                result += elem.toString();
                first = false;
            }
            result += "]";
            return result;
        }
        case Type::Map: {
            auto map = std::get_if<ArcPtr<MapObject>>(&objectValue_);
            if (!map || !(*map)) return "{}";
            std::string result = "{";
            bool first = true;
            for (const auto& [key, value] : (*map)->entries()) {
                if (!first) result += ", ";
                result += "\"" + key + "\": " + value.toString();
                first = false;
            }
            result += "}";
            return result;
        }
        case Type::Function: {
            auto fn = std::get_if<ArcPtr<FunctionObject>>(&objectValue_);
            return (fn && *fn) ? ("<function " + (*fn)->name() + ">") : "<function>";
        }
        case Type::Grid: {
            auto grid = std::get_if<ArcPtr<GridObject>>(&objectValue_);
            if (!grid || !(*grid)) return "<grid>";
            auto gridPtr = (*grid).get();
            return "<grid " + std::to_string(gridPtr->width()) + "x" + std::to_string(gridPtr->height()) + ">";
        }
    }
    return "unknown";
}

/**
 * CycleDetector - Detects and breaks reference cycles in ARC objects.
 * Uses mark-and-sweep approach.
 */
class CycleDetector {
public:
    static CycleDetector& instance() {
        // Use a function-local static for proper initialization and cleanup.
        // C++11 guarantees thread-safe initialization of function-local statics.
        // The CycleDetector must outlive all ArcObjects that may reference it,
        // so we rely on the destruction order (last constructed = first destroyed).
        static CycleDetector detector;
        return detector;
    }

    void track(ArcObject* obj) {
        std::lock_guard<std::mutex> lock(mutex_);
        objects_.push_back(obj);
    }

    void untrack(ArcObject* obj) {
        std::lock_guard<std::mutex> lock(mutex_);
        objects_.erase(
            std::remove(objects_.begin(), objects_.end(), obj),
            objects_.end()
        );
    }

    size_t collect() {
        std::lock_guard<std::mutex> lock(mutex_);

        if (objects_.empty()) {
            return 0;
        }

        // Phase 1: Mark all as candidates and unmarked
        for (auto* obj : objects_) {
            obj->setCandidate(true);
            obj->setMarked(false);
        }

        // Phase 2: Mark all reachable objects from roots
        for (auto* obj : objects_) {
            if (!obj->isMarked() && isRoot(obj)) {
                markReachable(obj);
            }
        }

        // Phase 3: Collect unmarked objects (cycles)
        size_t collected = 0;
        std::vector<ArcObject*> toDelete;

        for (auto* obj : objects_) {
            if (obj->isCandidate() && !obj->isMarked()) {
                toDelete.push_back(obj);
                collected++;
            }
        }

        // Delete collected objects
        for (auto* obj : toDelete) {
            delete obj;
            objects_.erase(
                std::remove(objects_.begin(), objects_.end(), obj),
                objects_.end()
            );
        }

        return collected;
    }

    void setAutoCollect(bool enable) { autoCollect_ = enable; }
    bool isAutoCollect() const { return autoCollect_; }
    size_t trackedCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return objects_.size();
    }

private:
    CycleDetector() : autoCollect_(false) {}

    ~CycleDetector() {
        // Clean up all tracked objects on destruction
        // This prevents memory leaks when objects registered with CycleDetector
        // are never garbage collected through normal cycle detection
        for (auto* obj : objects_) {
            if (obj && obj->getRefCount() > 0) {
                delete obj;
            }
        }
        objects_.clear();
    }

    std::vector<ArcObject*> objects_;
    mutable std::mutex mutex_;
    bool autoCollect_;

    bool isRoot(ArcObject* obj) const {
        return obj->getRefCount() > 1;
    }

    void markReachable(ArcObject* obj) {
        if (obj->isMarked()) {
            return;
        }

        obj->setMarked(true);

        auto children = obj->getChildren();
        for (auto* child : children) {
            if (child && child->isCandidate()) {
                markReachable(child);
            }
        }
    }
};

/**
 * RAII helper for registering objects with the cycle detector.
 */
class CycleRegistration {
public:
    explicit CycleRegistration(ArcObject* obj) : obj_(obj) {
        CycleDetector::instance().track(obj_);
    }

    ~CycleRegistration() {
        if (obj_) {
            CycleDetector::instance().untrack(obj_);
        }
    }

    CycleRegistration(const CycleRegistration&) = delete;
    CycleRegistration& operator=(const CycleRegistration&) = delete;

private:
    ArcObject* obj_;
};

// Helper to create an ArcPtr from constructor arguments
template<typename T, typename... Args>
ArcPtr<T> makeArc(Args&&... args) {
    return ArcPtr<T>(new T(std::forward<Args>(args)...));
}

} // namespace astra

#endif // ASTRA_VALUE_HPP
