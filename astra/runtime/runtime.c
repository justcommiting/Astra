/**
 * runtime.c - Astra minimal runtime library
 * 
 * This provides the basic runtime functions needed for AOT compiled Astra programs.
 * Compile with: cc -c runtime.c -o runtime.o
 * Link with: cc program.o runtime.o -o program
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* Memory region for simple allocation */
typedef struct {
    char* data;
    size_t size;
    size_t capacity;
} AstraRegion;

/* Global region for top-level allocations */
static AstraRegion global_region = {NULL, 0, 0};

/* String structure */
typedef struct {
    char* data;
    size_t length;
} AstraString;

/* Get the global memory region */
AstraRegion* astra_get_global_region(void) {
    if (global_region.data == NULL) {
        global_region.capacity = 1024 * 1024; /* 1MB initial */
        global_region.data = (char*)malloc(global_region.capacity);
        global_region.size = 0;
    }
    return &global_region;
}

/* Create a new memory region */
AstraRegion* astra_region_create(void) {
    AstraRegion* region = (AstraRegion*)malloc(sizeof(AstraRegion));
    region->capacity = 4096;
    region->data = (char*)malloc(region->capacity);
    region->size = 0;
    return region;
}

/* Destroy a memory region */
void astra_region_destroy(AstraRegion* region) {
    if (region && region != &global_region) {
        free(region->data);
        free(region);
    }
}

/* Allocate from a region */
void* astra_region_alloc(AstraRegion* region, size_t size) {
    /* Align to 8 bytes */
    size = (size + 7) & ~7;
    
    if (region->size + size > region->capacity) {
        /* Grow the region */
        while (region->capacity < region->size + size) {
            region->capacity *= 2;
        }
        region->data = (char*)realloc(region->data, region->capacity);
    }
    
    void* ptr = region->data + region->size;
    region->size += size;
    return ptr;
}

/* Create string from C string literal */
AstraString* astra_string_from_cstr(AstraRegion* region, const char* cstr) {
    AstraString* str = (AstraString*)astra_region_alloc(region, sizeof(AstraString));
    str->length = strlen(cstr);
    str->data = (char*)astra_region_alloc(region, str->length + 1);
    memcpy(str->data, cstr, str->length + 1);
    return str;
}

/* Concatenate two strings */
AstraString* astra_string_concat(AstraRegion* region, AstraString* a, AstraString* b) {
    AstraString* result = (AstraString*)astra_region_alloc(region, sizeof(AstraString));
    result->length = a->length + b->length;
    result->data = (char*)astra_region_alloc(region, result->length + 1);
    memcpy(result->data, a->data, a->length);
    memcpy(result->data + a->length, b->data, b->length + 1);
    return result;
}

/* Get string data pointer */
const char* astra_string_data(AstraString* str) {
    return str->data;
}

/* Get string length */
int64_t astra_string_length(AstraString* str) {
    return (int64_t)str->length;
}

/* Compare two strings */
int astra_string_compare(AstraString* a, AstraString* b) {
    return strcmp(a->data, b->data);
}

/* Print string to stdout */
void astra_print_string(AstraString* str) {
    printf("%s", str->data);
}

/* Print integer to stdout */
void astra_print_int(int64_t value) {
    printf("%ld", (long)value);
}

/* Print float to stdout */
void astra_print_float(double value) {
    printf("%f", value);
}

/* Print newline */
void astra_print_newline(void) {
    printf("\n");
}

/* Convert int to string */
AstraString* astra_int_to_string(AstraRegion* region, int64_t value) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%ld", (long)value);
    return astra_string_from_cstr(region, buffer);
}

/* Compatibility alias used by LLVM emitter */
AstraString* astra_string_from_int(AstraRegion* region, int64_t value) {
    return astra_int_to_string(region, value);
}

/* Convert float to string */
AstraString* astra_float_to_string(AstraRegion* region, double value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%f", value);
    return astra_string_from_cstr(region, buffer);
}

/* Compatibility alias used by LLVM emitter */
AstraString* astra_string_from_float(AstraRegion* region, double value) {
    return astra_float_to_string(region, value);
}

/* Compatibility constructor for bool string conversion */
AstraString* astra_string_from_bool(AstraRegion* region, int value) {
    return astra_string_from_cstr(region, value ? "true" : "false");
}

/* Compatibility alias used by LLVM emitter */
int64_t astra_string_len(AstraString* str) {
    return astra_string_length(str);
}

/* Cleanup function to free global region */
__attribute__((destructor))
static void astra_cleanup(void) {
    if (global_region.data) {
        free(global_region.data);
        global_region.data = NULL;
    }
}
