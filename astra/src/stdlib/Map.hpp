/**
 * Map.hpp - Standard library Map module for Astra
 * 
 * Provides dictionary/map operations for key-value storage:
 * - Creation: map, map_from
 * - Access: map_get, map_get_or, map_set
 * - Query: map_has, map_len, map_empty, map_keys, map_values
 * - Modification: map_remove, map_clear, map_merge
 * 
 * Maps use string keys and support any value type.
 */

#ifndef ASTRA_STDLIB_MAP_HPP
#define ASTRA_STDLIB_MAP_HPP

#include "runtime/Value.hpp"
#include <vector>
#include <stdexcept>

namespace astra {
namespace stdlib {

/**
 * KeyError - thrown when a map key is not found.
 */
class KeyError : public std::runtime_error {
public:
    explicit KeyError(const std::string& key)
        : std::runtime_error("Key not found: " + key), key_(key) {}
    
    const std::string& key() const { return key_; }
    
private:
    std::string key_;
};

/**
 * Map module - provides dictionary operations for Astra.
 */
class Map {
public:
    // ========================================================================
    // Map Creation
    // ========================================================================
    
    /**
     * Create an empty map.
     * Usage: map() -> {}
     */
    static Value map(const std::vector<Value>& /*args*/) {
        return Value(ArcPtr<MapObject>(new MapObject()));
    }
    
    /**
     * Create a map from key-value pairs.
     * Usage: map_from(key1, val1, key2, val2, ...) -> {key1: val1, key2: val2}
     */
    static Value map_from(const std::vector<Value>& args) {
        auto mapObj = ArcPtr<MapObject>(new MapObject());
        
        for (size_t i = 0; i + 1 < args.size(); i += 2) {
            std::string key = args[i].toString();
            mapObj->set(key, args[i + 1]);
        }
        
        return Value(mapObj);
    }
    
    // ========================================================================
    // Map Access
    // ========================================================================
    
    /**
     * Get value for key.
     * Usage: map_get(m, key) -> value
     * Throws KeyError if key not found.
     */
    static Value map_get(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isMap()) {
            return Value();
        }
        
        std::string key = args[1].toString();
        const auto mapObj = args[0].mapObject();
        
        if (!mapObj->has(key)) {
            throw KeyError(key);
        }
        
        return mapObj->get(key);
    }
    
    /**
     * Get value for key with default fallback.
     * Usage: map_get_or(m, key, default) -> value or default
     */
    static Value map_get_or(const std::vector<Value>& args) {
        if (args.size() < 3 || !args[0].isMap()) {
            return args.size() >= 3 ? args[2] : Value();
        }
        
        std::string key = args[1].toString();
        const auto mapObj = args[0].mapObject();
        
        if (mapObj->has(key)) {
            return mapObj->get(key);
        }
        return args[2];
    }
    
    /**
     * Set value for key (returns new map - immutable style).
     * Usage: map_set(m, key, value) -> new_map
     */
    static Value map_set(const std::vector<Value>& args) {
        if (args.size() < 3) {
            return args.empty() ? Value(ArcPtr<MapObject>(new MapObject())) : args[0];
        }
        
        auto newMap = ArcPtr<MapObject>(new MapObject());
        
        if (args[0].isMap()) {
            // Copy existing entries
            for (const auto& [key, value] : args[0].mapObject()->entries()) {
                newMap->set(key, value);
            }
        }
        
        // Set new entry
        std::string key = args[1].toString();
        newMap->set(key, args[2]);
        
        return Value(newMap);
    }
    
    // ========================================================================
    // Map Query
    // ========================================================================
    
    /**
     * Check if key exists in map.
     * Usage: map_has(m, key) -> bool
     */
    static Value map_has(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isMap()) {
            return Value(false);
        }
        
        std::string key = args[1].toString();
        return Value(args[0].mapObject()->has(key));
    }
    
    /**
     * Get number of entries in map.
     * Usage: map_len(m) -> int
     */
    static Value map_len(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isMap()) {
            return Value(static_cast<int64_t>(0));
        }
        return Value(static_cast<int64_t>(args[0].mapObject()->size()));
    }
    
    /**
     * Check if map is empty.
     * Usage: map_empty(m) -> bool
     */
    static Value map_empty(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isMap()) {
            return Value(true);
        }
        return Value(args[0].mapObject()->size() == 0);
    }
    
    /**
     * Get all keys as array.
     * Usage: map_keys(m) -> array
     */
    static Value map_keys(const std::vector<Value>& args) {
        std::vector<Value> keys;
        
        if (!args.empty() && args[0].isMap()) {
            for (const auto& key : args[0].mapObject()->keys()) {
                keys.push_back(Value(key));
            }
        }
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(keys)));
    }
    
    /**
     * Get all values as array.
     * Usage: map_values(m) -> array
     */
    static Value map_values(const std::vector<Value>& args) {
        std::vector<Value> values;
        
        if (!args.empty() && args[0].isMap()) {
            values = args[0].mapObject()->values();
        }
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(values)));
    }
    
    /**
     * Get all entries as array of [key, value] arrays.
     * Usage: map_entries(m) -> [[key1, val1], [key2, val2], ...]
     */
    static Value map_entries(const std::vector<Value>& args) {
        std::vector<Value> entries;
        
        if (!args.empty() && args[0].isMap()) {
            for (const auto& [key, value] : args[0].mapObject()->entries()) {
                std::vector<Value> pair = {Value(key), value};
                entries.push_back(Value(ArcPtr<ArrayObject>(new ArrayObject(pair))));
            }
        }
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(entries)));
    }
    
    // ========================================================================
    // Map Modification (Returns New Maps - Immutable Style)
    // ========================================================================
    
    /**
     * Remove key from map.
     * Usage: map_remove(m, key) -> new_map
     */
    static Value map_remove(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isMap()) {
            return args.empty() ? Value(ArcPtr<MapObject>(new MapObject())) : args[0];
        }
        
        auto newMap = ArcPtr<MapObject>(new MapObject());
        std::string keyToRemove = args[1].toString();
        
        for (const auto& [key, value] : args[0].mapObject()->entries()) {
            if (key != keyToRemove) {
                newMap->set(key, value);
            }
        }
        
        return Value(newMap);
    }
    
    /**
     * Clear all entries (returns empty map).
     * Usage: map_clear(m) -> empty_map
     */
    static Value map_clear(const std::vector<Value>& /*args*/) {
        return Value(ArcPtr<MapObject>(new MapObject()));
    }
    
    /**
     * Merge two maps (second map's values override first).
     * Usage: map_merge(m1, m2) -> merged_map
     */
    static Value map_merge(const std::vector<Value>& args) {
        auto newMap = ArcPtr<MapObject>(new MapObject());
        
        // Copy first map
        if (!args.empty() && args[0].isMap()) {
            for (const auto& [key, value] : args[0].mapObject()->entries()) {
                newMap->set(key, value);
            }
        }
        
        // Merge second map (overrides)
        if (args.size() >= 2 && args[1].isMap()) {
            for (const auto& [key, value] : args[1].mapObject()->entries()) {
                newMap->set(key, value);
            }
        }
        
        return Value(newMap);
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_MAP_HPP
