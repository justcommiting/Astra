/**
 * Region.cpp - Region-based memory management implementation for Astra
 *
 * Provides the runtime functions for region-based memory management
 * that are called from JIT-compiled code.
 */

#include "runtime/Region.hpp"
#include "runtime/Value.hpp"
#include "stdlib/Array.hpp"
#include "stdlib/Map.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace astra {

// C linkage implementations for JIT-compiled code to call

extern "C" {

/**
 * Create a new memory region.
 */
AstraRegion* astra_region_create() {
    return new AstraRegion();
}

/**
 * Destroy a region and free all its allocations.
 */
void astra_region_destroy(AstraRegion* region) {
    if (region) {
        delete region;
    }
}

/**
 * Allocate memory within a region.
 */
void* astra_region_alloc(AstraRegion* region, size_t size) {
    if (!region) {
        // Fall back to global region if no region specified
        return getGlobalRegion().allocate(size);
    }
    return region->allocate(size);
}

/**
 * Get the global region for top-level allocations.
 */
AstraRegion* astra_get_global_region() {
    return &getGlobalRegion();
}

/**
 * Create an AstraString from a C string.
 */
AstraString* astra_string_from_cstr(AstraRegion* region, const char* str) {
    if (!region) {
        region = &getGlobalRegion();
    }
    
    size_t len = str ? std::strlen(str) : 0;
    
    // Allocate the AstraString struct
    AstraString* result = static_cast<AstraString*>(region->allocate(sizeof(AstraString)));
    if (!result) return nullptr;
    
    // Allocate and copy the string data
    char* data = static_cast<char*>(region->allocate(len + 1));
    if (!data) return nullptr;
    
    if (str) {
        std::memcpy(data, str, len);
    }
    data[len] = '\0';
    
    result->data = data;
    result->len = len;
    result->owner = region;
    
    return result;
}

/**
 * Create an AstraString from an integer.
 */
AstraString* astra_string_from_int(AstraRegion* region, int64_t value) {
    if (!region) {
        region = &getGlobalRegion();
    }
    
    // Buffer for converting int to string (enough for int64 + sign + null)
    char buffer[32];
    int len = std::snprintf(buffer, sizeof(buffer), "%lld", static_cast<long long>(value));
    if (len < 0) len = 0;
    
    // Allocate the AstraString struct
    AstraString* result = static_cast<AstraString*>(region->allocate(sizeof(AstraString)));
    if (!result) return nullptr;
    
    // Allocate and copy the string data
    char* data = static_cast<char*>(region->allocate(len + 1));
    if (!data) return nullptr;
    
    std::memcpy(data, buffer, len);
    data[len] = '\0';
    
    result->data = data;
    result->len = static_cast<size_t>(len);
    result->owner = region;
    
    return result;
}

/**
 * Create an AstraString from a float/double.
 */
AstraString* astra_string_from_float(AstraRegion* region, double value) {
    if (!region) {
        region = &getGlobalRegion();
    }
    
    // Buffer for converting double to string
    char buffer[64];
    int len = std::snprintf(buffer, sizeof(buffer), "%g", value);
    if (len < 0) len = 0;
    
    // Allocate the AstraString struct
    AstraString* result = static_cast<AstraString*>(region->allocate(sizeof(AstraString)));
    if (!result) return nullptr;
    
    // Allocate and copy the string data
    char* data = static_cast<char*>(region->allocate(len + 1));
    if (!data) return nullptr;
    
    std::memcpy(data, buffer, len);
    data[len] = '\0';
    
    result->data = data;
    result->len = static_cast<size_t>(len);
    result->owner = region;
    
    return result;
}

/**
 * Create an AstraString from a boolean.
 */
AstraString* astra_string_from_bool(AstraRegion* region, int value) {
    if (!region) {
        region = &getGlobalRegion();
    }
    
    const char* str = value ? "true" : "false";
    size_t len = value ? 4 : 5;
    
    // Allocate the AstraString struct
    AstraString* result = static_cast<AstraString*>(region->allocate(sizeof(AstraString)));
    if (!result) return nullptr;
    
    // Allocate and copy the string data
    char* data = static_cast<char*>(region->allocate(len + 1));
    if (!data) return nullptr;
    
    std::memcpy(data, str, len);
    data[len] = '\0';
    
    result->data = data;
    result->len = len;
    result->owner = region;
    
    return result;
}

/**
 * Concatenate two AstraStrings.
 */
AstraString* astra_string_concat(AstraRegion* region, AstraString* left, AstraString* right) {
    if (!region) {
        region = &getGlobalRegion();
    }
    
    size_t leftLen = left ? left->len : 0;
    size_t rightLen = right ? right->len : 0;
    size_t totalLen = leftLen + rightLen;
    
    // Allocate the AstraString struct
    AstraString* result = static_cast<AstraString*>(region->allocate(sizeof(AstraString)));
    if (!result) return nullptr;
    
    // Allocate the combined string data
    char* data = static_cast<char*>(region->allocate(totalLen + 1));
    if (!data) return nullptr;
    
    // Copy both strings
    if (left && left->data) {
        std::memcpy(data, left->data, leftLen);
    }
    if (right && right->data) {
        std::memcpy(data + leftLen, right->data, rightLen);
    }
    data[totalLen] = '\0';
    
    result->data = data;
    result->len = totalLen;
    result->owner = region;
    
    return result;
}

/**
 * Get the C string data from an AstraString.
 */
const char* astra_string_data(AstraString* str) {
    if (!str || !str->data) {
        return "";
    }
    return str->data;
}

/**
 * Get the length of an AstraString.
 */
size_t astra_string_len(AstraString* str) {
    if (!str) {
        return 0;
    }
    return str->len;
}

// ============================================================================
// Grid functions for JIT support
// Note: These use the interpreter's GridObject and stdlib::Grid for simplicity
// Full JIT integration would require native LLVM IR generation for Grid ops
// ============================================================================

// Forward declarations for Grid runtime support
void* astra_grid_new(int64_t width, int64_t height, int64_t defaultValue) {
    auto* grid = new GridObject(width, height, Value(defaultValue));
    std::fprintf(stderr, "[GRID_NEW] Created grid at %p, width=%ld, height=%ld\n",
                 (void*)grid, (long)grid->width(), (long)grid->height());
    return grid;
}

void astra_grid_destroy(void* grid) {
    std::fprintf(stderr, "[GRID_DESTROY] Destroying grid at %p\n", grid);
    delete static_cast<GridObject*>(grid);
}

int64_t astra_grid_width(void* grid) {
    std::fprintf(stderr, "[GRID_WIDTH] Called with grid ptr %p\n", grid);
    if (!grid) {
        std::fprintf(stderr, "[GRID_WIDTH] Grid is null, returning 0\n");
        return 0;
    }
    auto* gridObj = static_cast<GridObject*>(grid);
    std::fprintf(stderr, "[GRID_WIDTH] gridObj->width = %ld, gridObj->height = %ld\n",
                 (long)gridObj->width(), (long)gridObj->height());
    return gridObj->width();
}

int64_t astra_grid_height(void* grid) {
    if (!grid) return 0;
    return static_cast<GridObject*>(grid)->height();
}

int64_t astra_grid_get(void* grid, int64_t x, int64_t y) {
    if (!grid) return 0;
    auto val = static_cast<GridObject*>(grid)->get(x, y);
    return val.isInt() ? val.asInt() : 0;
}

void astra_grid_set(void* grid, int64_t x, int64_t y, int64_t value) {
    if (!grid) return;
    static_cast<GridObject*>(grid)->set(x, y, Value(value));
}

int64_t astra_grid_count(void* grid, int64_t value) {
    if (!grid) return 0;

    const auto* gridObj = static_cast<const GridObject*>(grid);
    int64_t count = 0;
    for (const auto& cell : gridObj->cells()) {
        if (cell.isInt() && cell.asInt() == value) {
            ++count;
        }
    }
    return count;
}

// ============================================================================
// Array functions for JIT support
// These wrap stdlib::Array functions with C linkage for JIT calling
// ============================================================================

// Array creation
void* astra_array_new() {
    auto arr = stdlib::Array::array({});
    return new ArcPtr<ArrayObject>(arr.arrayObject());
}

void* astra_array_of(int64_t value, int64_t count) {
    auto arr = stdlib::Array::array_of({Value(value), Value(count)});
    return new ArcPtr<ArrayObject>(arr.arrayObject());
}

void astra_array_destroy(void* arr) {
    if (arr) {
        delete static_cast<ArcPtr<ArrayObject>*>(arr);
    }
}

int64_t astra_array_len(void* arr) {
    if (!arr) return 0;
    auto arrayPtr = *static_cast<ArcPtr<ArrayObject>*>(arr);
    if (!arrayPtr) return 0;
    return static_cast<int64_t>(arrayPtr->elements().size());
}

int64_t astra_array_get(void* arr, int64_t index) {
    if (!arr) return 0;
    auto arrayPtr = *static_cast<ArcPtr<ArrayObject>*>(arr);
    if (!arrayPtr) return 0;

    const auto& elements = arrayPtr->elements();
    // Handle negative indices
    if (index < 0) {
        index = static_cast<int64_t>(elements.size()) + index;
    }
    if (index < 0 || static_cast<size_t>(index) >= elements.size()) {
        return 0;
    }
    Value val = elements[static_cast<size_t>(index)];
    return val.isInt() ? val.asInt() : 0;
}

void astra_array_set(void* arr, int64_t index, int64_t value) {
    if (!arr) return;
    auto arrayPtr = *static_cast<ArcPtr<ArrayObject>*>(arr);
    if (!arrayPtr) return;

    auto& elements = arrayPtr->mutableElements();
    // Handle negative indices
    if (index < 0) {
        index = static_cast<int64_t>(elements.size()) + index;
    }
    if (index < 0 || static_cast<size_t>(index) >= elements.size()) {
        return;
    }
    elements[static_cast<size_t>(index)] = Value(value);
}

void astra_array_push(void* arr, int64_t value) {
    if (!arr) return;
    auto arrayPtr = *static_cast<ArcPtr<ArrayObject>*>(arr);
    if (!arrayPtr) return;

    auto& elements = arrayPtr->mutableElements();
    elements.push_back(Value(value));
}

// ============================================================================
// Map functions for JIT support
// These wrap stdlib::Map functions with C linkage for JIT calling
// ============================================================================

void* astra_map_new() {
    auto map = stdlib::Map::map({});
    return new ArcPtr<MapObject>(map.mapObject());
}

void astra_map_destroy(void* map) {
    if (map) {
        delete static_cast<ArcPtr<MapObject>*>(map);
    }
}

void astra_map_set(void* map, const char* key, int64_t value) {
    if (!map || !key) return;
    auto mapPtr = *static_cast<ArcPtr<MapObject>*>(map);
    if (!mapPtr) return;

    mapPtr->set(std::string(key), Value(value));
}

int64_t astra_map_get(void* map, const char* key) {
    if (!map || !key) return 0;
    auto mapPtr = *static_cast<ArcPtr<MapObject>*>(map);
    if (!mapPtr) return 0;

    Value val = mapPtr->get(std::string(key));
    return val.isInt() ? val.asInt() : 0;
}

int64_t astra_map_has(void* map, const char* key) {
    if (!map || !key) return 0;
    auto mapPtr = *static_cast<ArcPtr<MapObject>*>(map);
    if (!mapPtr) return 0;

    return mapPtr->has(std::string(key)) ? 1 : 0;
}

int64_t astra_map_len(void* map) {
    if (!map) return 0;
    auto mapPtr = *static_cast<ArcPtr<MapObject>*>(map);
    if (!mapPtr) return 0;

    return static_cast<int64_t>(mapPtr->size());
}

} // extern "C"

} // namespace astra
