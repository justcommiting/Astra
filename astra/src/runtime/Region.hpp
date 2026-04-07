/**
 * Region.hpp - Region-based memory management for Astra
 * 
 * Implements:
 * - Region: A memory arena that tracks allocations and frees them on destruction
 * - AstraString: A safe string type with region-based lifetime tracking
 * 
 * This provides memory safety without garbage collection by tying
 * allocation lifetimes to lexical regions.
 */

#ifndef ASTRA_REGION_HPP
#define ASTRA_REGION_HPP

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace astra {

// Forward declarations for C linkage (used by JIT-compiled code)
extern "C" {
    struct AstraRegion;
    struct AstraString;
    
    // Region management
    AstraRegion* astra_region_create();
    void astra_region_destroy(AstraRegion* region);
    void* astra_region_alloc(AstraRegion* region, size_t size);
    
    // String operations
    AstraString* astra_string_from_cstr(AstraRegion* region, const char* str);
    AstraString* astra_string_from_int(AstraRegion* region, int64_t value);
    AstraString* astra_string_from_float(AstraRegion* region, double value);
    AstraString* astra_string_from_bool(AstraRegion* region, int value);
    AstraString* astra_string_concat(AstraRegion* region, AstraString* left, AstraString* right);
    const char* astra_string_data(AstraString* str);
    size_t astra_string_len(AstraString* str);
    
    // Global region for top-level code
    AstraRegion* astra_get_global_region();

    // Grid operations
    void* astra_grid_new(int64_t width, int64_t height, int64_t defaultValue);
    void astra_grid_destroy(void* grid);
    int64_t astra_grid_width(void* grid);
    int64_t astra_grid_height(void* grid);
    int64_t astra_grid_get(void* grid, int64_t x, int64_t y);
    void astra_grid_set(void* grid, int64_t x, int64_t y, int64_t value);
    int64_t astra_grid_count(void* grid, int64_t value);

    // Array operations
    void* astra_array_new();
    void* astra_array_of(int64_t value, int64_t count);
    void astra_array_destroy(void* arr);
    int64_t astra_array_len(void* arr);
    int64_t astra_array_get(void* arr, int64_t index);
    void astra_array_set(void* arr, int64_t index, int64_t value);
    void astra_array_push(void* arr, int64_t value);

    // Map operations
    void* astra_map_new();
    void astra_map_destroy(void* map);
    void astra_map_set(void* map, const char* key, int64_t value);
    int64_t astra_map_get(void* map, const char* key);
    int64_t astra_map_has(void* map, const char* key);
    int64_t astra_map_len(void* map);
}

/**
 * AstraString - A memory-safe string type
 * 
 * Structure: { i8* data, i64 len, AstraRegion* owner }
 * 
 * The owner field tracks which region owns this string's memory.
 * If owner is null, the string data is static/global and should not be freed.
 */
struct AstraString {
    char* data;           // Pointer to string data (null-terminated)
    size_t len;           // Length of the string (not including null terminator)
    AstraRegion* owner;   // Region that owns this string's memory (null if static)
    
    AstraString() : data(nullptr), len(0), owner(nullptr) {}
    AstraString(char* d, size_t l, AstraRegion* o) : data(d), len(l), owner(o) {}
};

/**
 * AstraRegion - A memory region that tracks allocations
 * 
 * All memory allocated through a region is automatically freed when
 * the region is destroyed. This provides deterministic, scope-based
 * memory management without garbage collection.
 */
struct AstraRegion {
    std::vector<void*> allocations;
    
    AstraRegion() = default;
    
    ~AstraRegion() {
        // Free all allocations in reverse order
        for (auto it = allocations.rbegin(); it != allocations.rend(); ++it) {
            std::free(*it);
        }
        allocations.clear();
    }
    
    // Non-copyable
    AstraRegion(const AstraRegion&) = delete;
    AstraRegion& operator=(const AstraRegion&) = delete;
    
    /**
     * Allocate memory within this region.
     * The memory will be automatically freed when the region is destroyed.
     */
    void* allocate(size_t size) {
        void* ptr = std::malloc(size);
        if (ptr) {
            allocations.push_back(ptr);
        }
        return ptr;
    }
    
    /**
     * Get the number of allocations in this region.
     */
    size_t allocationCount() const {
        return allocations.size();
    }
};

// Global region singleton for top-level code
inline AstraRegion& getGlobalRegion() {
    static AstraRegion globalRegion;
    return globalRegion;
}

} // namespace astra

#endif // ASTRA_REGION_HPP
