/**
 * FS.hpp - Standard library Filesystem module for Astra
 * 
 * Provides filesystem functions (all static utility methods):
 * - file_exists(path) - Check if file/directory exists
 * - is_file(path) - Check if path is a file
 * - is_dir(path) - Check if path is a directory
 * - file_size(path) - Get file size in bytes
 * - delete_file(path) - Delete a file
 * - create_dir(path) - Create a directory
 * - delete_dir(path) - Delete an empty directory
 * - delete_dir_recursive(path) - Delete directory and contents
 * - list_dir(path) - List directory contents
 * - current_dir() - Get current working directory
 * - change_dir(path) - Change current working directory
 * - join_path(path1, path2, ...) - Join path components
 * - get_filename(path) - Get filename from path
 * - get_extension(path) - Get file extension
 * - get_stem(path) - Get filename without extension
 * - get_parent(path) - Get parent directory
 * - absolute_path(path) - Get absolute path
 * - rename_path(old, new) - Rename/move file or directory
 * - copy_file(src, dst) - Copy a file
 */

#ifndef ASTRA_STDLIB_FS_HPP
#define ASTRA_STDLIB_FS_HPP

#include "runtime/Value.hpp"
#include <string>
#include <filesystem>
#include <vector>

namespace astra {
namespace stdlib {

namespace fs = std::filesystem;

/**
 * FS module - provides filesystem functions for Astra.
 */
class FS {
public:
    /**
     * Check if a file or directory exists.
     */
    static Value file_exists(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(false);
        }
        
        try {
            return Value(fs::exists(args[0].asString()));
        } catch (...) {
            return Value(false);
        }
    }
    
    /**
     * Check if path is a regular file.
     */
    static Value is_file(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(false);
        }
        
        try {
            return Value(fs::is_regular_file(args[0].asString()));
        } catch (...) {
            return Value(false);
        }
    }
    
    /**
     * Check if path is a directory.
     */
    static Value is_dir(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(false);
        }
        
        try {
            return Value(fs::is_directory(args[0].asString()));
        } catch (...) {
            return Value(false);
        }
    }
    
    /**
     * Get file size in bytes.
     * Returns -1 if file doesn't exist or cannot be accessed.
     */
    static Value file_size(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(static_cast<int64_t>(-1));
        }
        
        try {
            if (fs::exists(args[0].asString()) && fs::is_regular_file(args[0].asString())) {
                return Value(static_cast<int64_t>(fs::file_size(args[0].asString())));
            }
        } catch (...) {
        }
        return Value(static_cast<int64_t>(-1));
    }
    
    /**
     * Delete a file.
     * Returns true on success, false on failure.
     */
    static Value delete_file(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(false);
        }
        
        try {
            return Value(fs::remove(args[0].asString()));
        } catch (...) {
            return Value(false);
        }
    }
    
    /**
     * Create a directory.
     * Returns true on success (or if already exists), false on failure.
     */
    static Value create_dir(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(false);
        }
        
        try {
            fs::create_directories(args[0].asString());
            return Value(true);
        } catch (...) {
            return Value(false);
        }
    }
    
    /**
     * Delete a directory (must be empty).
     * Returns true on success, false on failure.
     */
    static Value delete_dir(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(false);
        }
        
        try {
            return Value(fs::remove(args[0].asString()));
        } catch (...) {
            return Value(false);
        }
    }
    
    /**
     * Delete a directory and all its contents recursively.
     * Returns the number of files/directories deleted.
     */
    static Value delete_dir_recursive(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(static_cast<int64_t>(0));
        }
        
        try {
            return Value(static_cast<int64_t>(fs::remove_all(args[0].asString())));
        } catch (...) {
            return Value(static_cast<int64_t>(0));
        }
    }
    
    /**
     * List contents of a directory.
     * Returns an array of filenames.
     */
    static Value list_dir(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }

        try {
            std::vector<Value> entries;
            for (const auto& entry : fs::directory_iterator(args[0].asString())) {
                entries.push_back(Value(entry.path().filename().string()));
            }
            return Value(ArcPtr<ArrayObject>(new ArrayObject(entries)));
        } catch (...) {
            return Value(ArcPtr<ArrayObject>(new ArrayObject()));
        }
    }
    
    /**
     * Get the current working directory.
     */
    static Value current_dir(const std::vector<Value>&) {
        try {
            return Value(fs::current_path().string());
        } catch (...) {
            return Value("");
        }
    }
    
    /**
     * Change the current working directory.
     * Returns true on success, false on failure.
     */
    static Value change_dir(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value(false);
        }
        
        try {
            fs::current_path(args[0].asString());
            return Value(true);
        } catch (...) {
            return Value(false);
        }
    }
    
    /**
     * Join two path components.
     */
    static Value join_path(const std::vector<Value>& args) {
        if (args.empty()) {
            return Value("");
        }
        
        fs::path result;
        for (const auto& arg : args) {
            if (arg.isString()) {
                if (result.empty()) {
                    result = arg.asString();
                } else {
                    result /= arg.asString();
                }
            }
        }
        return Value(result.string());
    }
    
    /**
     * Get the filename from a path.
     */
    static Value get_filename(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value("");
        }
        
        return Value(fs::path(args[0].asString()).filename().string());
    }
    
    /**
     * Get the file extension (including the dot).
     */
    static Value get_extension(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value("");
        }
        
        return Value(fs::path(args[0].asString()).extension().string());
    }
    
    /**
     * Get the stem (filename without extension).
     */
    static Value get_stem(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value("");
        }
        
        return Value(fs::path(args[0].asString()).stem().string());
    }
    
    /**
     * Get the parent directory of a path.
     */
    static Value get_parent(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value("");
        }
        
        return Value(fs::path(args[0].asString()).parent_path().string());
    }
    
    /**
     * Get the absolute path.
     */
    static Value absolute_path(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value("");
        }
        
        try {
            return Value(fs::absolute(args[0].asString()).string());
        } catch (...) {
            return Value(args[0].asString());
        }
    }
    
    /**
     * Rename/move a file or directory.
     * Returns true on success, false on failure.
     */
    static Value rename_path(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString() || !args[1].isString()) {
            return Value(false);
        }
        
        try {
            fs::rename(args[0].asString(), args[1].asString());
            return Value(true);
        } catch (...) {
            return Value(false);
        }
    }
    
    /**
     * Copy a file.
     * Returns true on success, false on failure.
     */
    static Value copy_file(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString() || !args[1].isString()) {
            return Value(false);
        }
        
        try {
            fs::copy_file(args[0].asString(), args[1].asString(), 
                         fs::copy_options::overwrite_existing);
            return Value(true);
        } catch (...) {
            return Value(false);
        }
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_FS_HPP
