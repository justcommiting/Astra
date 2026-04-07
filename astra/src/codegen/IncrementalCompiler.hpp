/**
 * IncrementalCompiler.hpp - Incremental compilation support for Astra
 * 
 * Provides:
 * - Dependency tracking between modules
 * - Change detection for source files
 * - Incremental recompilation of only changed modules
 * - Build cache management
 */

#ifndef ASTRA_INCREMENTAL_COMPILER_HPP
#define ASTRA_INCREMENTAL_COMPILER_HPP

#include "parser/AST.hpp"
#include <string>
#include <map>
#include <set>
#include <vector>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <chrono>
#include <functional>

namespace astra {

/**
 * File dependency information.
 */
struct FileDependency {
    std::string path;
    std::filesystem::file_time_type lastModified;
    std::set<std::string> dependencies;  // Files this file depends on
    std::set<std::string> dependents;    // Files that depend on this file
    std::string hash;                    // Content hash for change detection
    
    bool isStale() const {
        if (!std::filesystem::exists(path)) return true;
        auto currentModified = std::filesystem::last_write_time(path);
        return currentModified > lastModified;
    }
};

/**
 * Build cache for incremental compilation.
 */
class BuildCache {
public:
    BuildCache(const std::string& cacheDir = ".astra/cache") 
        : cacheDir_(cacheDir) {
        std::filesystem::create_directories(cacheDir_);
        loadCache();
    }
    
    /**
     * Get dependency info for a file.
     */
    std::optional<FileDependency> getDependency(const std::string& path) {
        auto it = dependencies_.find(path);
        if (it != dependencies_.end()) {
            return it->second;
        }
        return std::nullopt;
    }
    
    /**
     * Update dependency info for a file.
     */
    void updateDependency(const std::string& path, 
                         const std::set<std::string>& deps,
                         const std::string& hash) {
        FileDependency dep;
        dep.path = path;
        dep.lastModified = std::filesystem::exists(path) ? 
                          std::filesystem::last_write_time(path) : 
                          std::filesystem::file_time_type::min();
        dep.dependencies = deps;
        dep.hash = hash;
        
        dependencies_[path] = dep;
        
        // Update reverse dependencies
        for (const auto& depPath : deps) {
            dependencies_[depPath].dependents.insert(path);
        }
    }
    
    /**
     * Get all files that need recompilation.
     */
    std::set<std::string> getStaleFiles(const std::vector<std::string>& sourceFiles) {
        std::set<std::string> stale;
        
        for (const auto& file : sourceFiles) {
            if (isStale(file)) {
                stale.insert(file);
                // Also mark dependents as stale
                markDependentsStale(file, stale);
            }
        }
        
        return stale;
    }
    
    /**
     * Check if a file is stale.
     */
    bool isStale(const std::string& path) {
        auto dep = getDependency(path);
        if (!dep) return true;
        
        // Check if file was modified
        if (dep->isStale()) return true;
        
        // Check if any dependency is stale
        for (const auto& depPath : dep->dependencies) {
            if (isStale(depPath)) return true;
        }
        
        // Check content hash
        std::string currentHash = computeHash(path);
        if (currentHash != dep->hash) return true;
        
        return false;
    }
    
    /**
     * Save cache to disk.
     */
    void saveCache() {
        std::string cacheFile = cacheDir_ + "/dependencies.cache";
        std::ofstream out(cacheFile);
        
        for (const auto& [path, dep] : dependencies_) {
            out << path << "\n";
            out << dep.hash << "\n";
            out << dep.dependencies.size() << "\n";
            for (const auto& d : dep.dependencies) {
                out << d << "\n";
            }
        }
    }
    
    /**
     * Clear the cache.
     */
    void clear() {
        dependencies_.clear();
        std::filesystem::remove_all(cacheDir_);
        std::filesystem::create_directories(cacheDir_);
    }
    
private:
    void loadCache() {
        std::string cacheFile = cacheDir_ + "/dependencies.cache";
        if (!std::filesystem::exists(cacheFile)) return;
        
        std::ifstream in(cacheFile);
        std::string line;
        
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            
            FileDependency dep;
            dep.path = line;
            
            if (!std::getline(in, dep.hash)) break;
            
            size_t depCount;
            if (!(in >> depCount)) break;
            in.ignore();  // Skip newline
            
            for (size_t i = 0; i < depCount; ++i) {
                std::string depPath;
                if (!std::getline(in, depPath)) break;
                dep.dependencies.insert(depPath);
            }
            
            if (std::filesystem::exists(dep.path)) {
                dep.lastModified = std::filesystem::last_write_time(dep.path);
            }
            
            dependencies_[dep.path] = dep;
        }
    }
    
    void markDependentsStale(const std::string& path, std::set<std::string>& stale) {
        auto dep = getDependency(path);
        if (!dep) return;
        
        for (const auto& dependent : dep->dependents) {
            if (stale.insert(dependent).second) {
                markDependentsStale(dependent, stale);
            }
        }
    }
    
    std::string computeHash(const std::string& path) {
        if (!std::filesystem::exists(path)) return "";
        
        std::ifstream file(path, std::ios::binary);
        if (!file) return "";
        
        // Simple hash (in production, use proper hash like SHA256)
        std::hash<std::string> hasher;
        std::string content((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
        return std::to_string(hasher(content));
    }
    
    std::string cacheDir_;
    std::map<std::string, FileDependency> dependencies_;
};

/**
 * Incremental compiler that tracks dependencies and only recompiles changed files.
 */
class IncrementalCompiler {
public:
    IncrementalCompiler(const std::string& cacheDir = ".astra/cache")
        : cache_(cacheDir) {}
    
    /**
     * Compile a set of source files incrementally.
     */
    template<typename CompileFunc>
    bool compileIncremental(const std::vector<std::string>& sourceFiles,
                           CompileFunc compileFunc) {
        // Get stale files
        auto staleFiles = cache_.getStaleFiles(sourceFiles);
        
        if (staleFiles.empty()) {
            return true;  // Nothing to compile
        }
        
        // Compile stale files
        for (const auto& file : staleFiles) {
            // Extract dependencies from AST (simplified)
            std::set<std::string> deps = extractDependencies(file);
            
            // Compile
            if (!compileFunc(file)) {
                return false;
            }
            
            // Update cache
            std::string hash = computeFileHash(file);
            cache_.updateDependency(file, deps, hash);
        }
        
        cache_.saveCache();
        return true;
    }
    
    /**
     * Clear the build cache.
     */
    void clearCache() {
        cache_.clear();
    }
    
private:
    std::set<std::string> extractDependencies(const std::string& file) {
        std::set<std::string> deps;
        
        // Read file and extract import statements
        std::ifstream in(file);
        std::string line;
        std::regex importRegex(R"((?:import|from)\s+([\w.]+))");
        
        while (std::getline(in, line)) {
            std::smatch match;
            if (std::regex_search(line, match, importRegex)) {
                std::string module = match[1];
                // Resolve module to file path (simplified)
                std::string depPath = resolveModule(module);
                if (!depPath.empty()) {
                    deps.insert(depPath);
                }
            }
        }
        
        return deps;
    }
    
    std::string resolveModule(const std::string& module) {
        // Simplified module resolution
        // In production, use PackageManager
        std::string path = module;
        std::replace(path.begin(), path.end(), '.', '/');
        path += ".astra";
        
        if (std::filesystem::exists(path)) {
            return std::filesystem::canonical(path).string();
        }
        
        return "";
    }
    
    std::string computeFileHash(const std::string& path) {
        if (!std::filesystem::exists(path)) return "";
        
        std::ifstream file(path, std::ios::binary);
        if (!file) return "";
        
        std::hash<std::string> hasher;
        std::string content((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
        return std::to_string(hasher(content));
    }
    
    BuildCache cache_;
};

} // namespace astra

#endif // ASTRA_INCREMENTAL_COMPILER_HPP

