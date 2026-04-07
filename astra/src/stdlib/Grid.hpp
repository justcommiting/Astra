/**
 * Grid.hpp - Standard library 2D Grid module for Astra
 *
 * Provides a 2D grid abstraction using a flat array internally:
 * - Grid.new(width, height, default_value) - Create a grid
 * - grid_get(grid, x, y) - Get value at position
 * - grid_set(grid, x, y, value) - Set value at position
 * - grid_width(grid) - Get grid width
 * - grid_height(grid) - Get grid height
 * - grid_fill(grid, value) - Fill grid with value
 * - grid_copy(grid) - Create a copy of the grid
 *
 * Example usage:
 *   let grid = Grid.new(10, 10, 0)
 *   grid_set(grid, 5, 5, 1)
 *   let val = grid_get(grid, 5, 5)
 *
 * This is ideal for Game of Life, cellular automata, and 2D games.
 */

#ifndef ASTRA_STDLIB_GRID_HPP
#define ASTRA_STDLIB_GRID_HPP

#include "runtime/Value.hpp"
#include <vector>

namespace astra {
namespace stdlib {

/**
 * Grid module - 2D grid operations for Astra.
 * GridObject is defined in runtime/Value.hpp
 */
class Grid {
public:
    // ========================================================================
    // Grid Creation
    // ========================================================================

    /**
     * Create a new grid with given dimensions and default value.
     * Usage: Grid.new(width, height, default_value)
     *
     * Example:
     *   let grid = Grid.new(10, 10, 0)
     */
    static Value grid_new(const std::vector<Value>& args) {
        if (args.size() < 3) {
            return Value();  // Need width, height, default
        }

        int64_t width = args[0].isInt() ? args[0].asInt() : static_cast<int64_t>(args[0].toNumber());
        int64_t height = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        const Value& defaultValue = args[2];

        if (width <= 0 || height <= 0) {
            return Value();  // Invalid dimensions
        }

        auto gridObj = ArcPtr<GridObject>(new GridObject(width, height, defaultValue));
        return Value(gridObj);
    }

    /**
     * Create a grid from a 2D array.
     * Usage: Grid.from_array(array_of_arrays)
     */
    static Value grid_from_array(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            return Value();
        }

        const auto& outer = args[0].asArray();
        if (outer.empty()) {
            return Value(ArcPtr<GridObject>(new GridObject(0, 0, Value())));
        }

        int64_t height = static_cast<int64_t>(outer.size());
        int64_t width = 0;
        if (!outer[0].isArray()) {
            return Value();
        }
        width = static_cast<int64_t>(outer[0].asArray().size());

        auto gridObj = ArcPtr<GridObject>(new GridObject(width, height, Value()));

        for (int64_t y = 0; y < height; ++y) {
            if (!outer[y].isArray()) continue;
            const auto& row = outer[y].asArray();
            for (int64_t x = 0; x < width && x < static_cast<int64_t>(row.size()); ++x) {
                gridObj->set(x, y, row[static_cast<size_t>(x)]);
            }
        }

        return Value(gridObj);
    }

    // ========================================================================
    // Grid Access
    // ========================================================================

    /**
     * Get value at grid position.
     * Usage: grid_get(grid, x, y) -> value
     *
     * Returns none if out of bounds.
     */
    static Value grid_get(const std::vector<Value>& args) {
        if (args.size() < 3) {
            return Value();
        }

        if (!args[0].isGrid()) {
            return Value();
        }

        auto gridObj = args[0].gridObject().get();
        int64_t x = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        int64_t y = args[2].isInt() ? args[2].asInt() : static_cast<int64_t>(args[2].toNumber());

        return gridObj->get(x, y);
    }

    /**
     * Set value at grid position.
     * Usage: grid_set(grid, x, y, value)
     *
     * Does nothing if out of bounds.
     */
    static Value grid_set(const std::vector<Value>& args) {
        if (args.size() < 4) {
            return Value();
        }

        if (!args[0].isGrid()) {
            return Value();
        }

        auto gridObj = args[0].gridObject().get();
        int64_t x = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());
        int64_t y = args[2].isInt() ? args[2].asInt() : static_cast<int64_t>(args[2].toNumber());
        const Value& value = args[3];

        gridObj->set(x, y, value);
        return Value();  // Return none
    }

    // ========================================================================
    // Grid Properties
    // ========================================================================

    /**
     * Get grid width.
     * Usage: grid_width(grid) -> int
     */
    static Value grid_width(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isGrid()) {
            return Value(static_cast<int64_t>(0));
        }

        auto gridObj = args[0].gridObject().get();
        return Value(gridObj->width());
    }

    /**
     * Get grid height.
     * Usage: grid_height(grid) -> int
     */
    static Value grid_height(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isGrid()) {
            return Value(static_cast<int64_t>(0));
        }

        auto gridObj = args[0].gridObject().get();
        return Value(gridObj->height());
    }

    /**
     * Get grid dimensions as [width, height].
     * Usage: grid_size(grid) -> [width, height]
     */
    static Value grid_size(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isGrid()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject({Value(static_cast<int64_t>(0)), Value(static_cast<int64_t>(0))})));
        }

        auto gridObj = args[0].gridObject().get();
        return Value(ArcPtr<ArrayObject>(new ArrayObject({
            Value(gridObj->width()),
            Value(gridObj->height())
        })));
    }

    // ========================================================================
    // Grid Operations
    // ========================================================================

    /**
     * Fill grid with a value.
     * Usage: grid_fill(grid, value)
     */
    static Value grid_fill(const std::vector<Value>& args) {
        if (args.size() < 2) {
            return Value();
        }

        if (!args[0].isGrid()) {
            return Value();
        }

        auto gridObj = args[0].gridObject().get();
        const Value& value = args[1];

        gridObj->fillAll(value);

        return Value();
    }

    /**
     * Create a copy of a grid.
     * Usage: grid_copy(grid) -> new grid
     */
    static Value grid_copy(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isGrid()) {
            return Value();
        }

        auto gridObj = args[0].gridObject().get();
        auto newGrid = ArcPtr<GridObject>(gridObj->clone());

        return Value(newGrid);
    }

    /**
     * Get a row from the grid as an array.
     * Usage: grid_row(grid, y) -> array
     */
    static Value grid_row(const std::vector<Value>& args) {
        if (args.size() < 2) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }

        if (!args[0].isGrid()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }

        auto gridObj = args[0].gridObject().get();
        int64_t y = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());

        if (y < 0 || y >= gridObj->height()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }

        std::vector<Value> row;
        row.reserve(static_cast<size_t>(gridObj->width()));
        for (int64_t x = 0; x < gridObj->width(); ++x) {
            row.push_back(gridObj->get(x, y));
        }

        return Value(ArcPtr<ArrayObject>(new ArrayObject(row)));
    }

    /**
     * Get a column from the grid as an array.
     * Usage: grid_col(grid, x) -> array
     */
    static Value grid_col(const std::vector<Value>& args) {
        if (args.size() < 2) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }

        if (!args[0].isGrid()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }

        auto gridObj = args[0].gridObject().get();
        int64_t x = args[1].isInt() ? args[1].asInt() : static_cast<int64_t>(args[1].toNumber());

        if (x < 0 || x >= gridObj->width()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }

        std::vector<Value> col;
        col.reserve(static_cast<size_t>(gridObj->height()));
        for (int64_t y = 0; y < gridObj->height(); ++y) {
            col.push_back(gridObj->get(x, y));
        }

        return Value(ArcPtr<ArrayObject>(new ArrayObject(col)));
    }

    /**
     * Convert grid to 2D array.
     * Usage: grid_to_array(grid) -> array of arrays
     */
    static Value grid_to_array(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isGrid()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }

        auto gridObj = args[0].gridObject().get();
        std::vector<Value> rows;

        for (int64_t y = 0; y < gridObj->height(); ++y) {
            std::vector<Value> row;
            for (int64_t x = 0; x < gridObj->width(); ++x) {
                row.push_back(gridObj->get(x, y));
            }
            rows.push_back(Value(ArcPtr<ArrayObject>(new ArrayObject(row))));
        }

        return Value(ArcPtr<ArrayObject>(new ArrayObject(rows)));
    }

    /**
     * Check if grid is empty (0x0).
     * Usage: grid_empty(grid) -> bool
     */
    static Value grid_empty(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isGrid()) {
            return Value(true);
        }

        auto gridObj = args[0].gridObject().get();
        return Value(gridObj->width() == 0 || gridObj->height() == 0);
    }

    /**
     * Count cells matching a value.
     * Usage: grid_count(grid, value) -> int
     */
    static Value grid_count(const std::vector<Value>& args) {
        if (args.size() < 2) {
            return Value(static_cast<int64_t>(0));
        }

        if (!args[0].isGrid()) {
            return Value(static_cast<int64_t>(0));
        }

        auto gridObj = args[0].gridObject().get();
        const Value& target = args[1];

        int64_t count = 0;
        for (const auto& cell : gridObj->cells()) {
            // Compare values by their string representation
            if (cell.toString() == target.toString()) {
                count++;
            }
        }

        return Value(count);
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_GRID_HPP
