/**
 * PackageManager.hpp - Package manager for Astra
 * 
 * Provides a simple package management system including:
 * - Package manifest (astra.toml) parsing
 * - Dependency resolution
 * - Module path resolution
 * - Package installation (simulation)
 * 
 * Package Structure:
 * my_package/
 *   astra.toml          - Package manifest
 *   src/
 *     lib.astra         - Main library entry point
 *     module.astra      - Additional modules
 *   tests/
 *     test_*.astra      - Test files
 */

#ifndef ASTRA_PACKAGE_MANAGER_HPP
#define ASTRA_PACKAGE_MANAGER_HPP

#include <string>
#include <vector>
#include <map>
#include <optional>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <regex>
#include <curl/curl.h>
#include <thread>
#include <mutex>
#include <iomanip>

namespace astra {

/**
 * Semantic version for package versioning.
 */
struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
    std::string prerelease;  // e.g., "alpha", "beta", "rc1"
    
    Version() = default;
    Version(int maj, int min, int pat) : major(maj), minor(min), patch(pat) {}
    
    static std::optional<Version> parse(const std::string& str) {
        Version v;
        std::regex versionRegex(R"((\d+)\.(\d+)\.(\d+)(?:-(.+))?)");
        std::smatch match;
        
        if (std::regex_match(str, match, versionRegex)) {
            v.major = std::stoi(match[1]);
            v.minor = std::stoi(match[2]);
            v.patch = std::stoi(match[3]);
            if (match[4].matched) {
                v.prerelease = match[4];
            }
            return v;
        }
        return std::nullopt;
    }
    
    std::string toString() const {
        std::string result = std::to_string(major) + "." + 
                            std::to_string(minor) + "." + 
                            std::to_string(patch);
        if (!prerelease.empty()) {
            result += "-" + prerelease;
        }
        return result;
    }
    
    bool operator<(const Version& other) const {
        if (major != other.major) return major < other.major;
        if (minor != other.minor) return minor < other.minor;
        if (patch != other.patch) return patch < other.patch;
        // Prerelease versions are less than release versions
        if (prerelease.empty() && !other.prerelease.empty()) return false;
        if (!prerelease.empty() && other.prerelease.empty()) return true;
        return prerelease < other.prerelease;
    }
    
    bool operator==(const Version& other) const {
        return major == other.major && minor == other.minor && 
               patch == other.patch && prerelease == other.prerelease;
    }
};

/**
 * Version requirement for dependencies.
 */
struct VersionReq {
    enum class Op { Exact, Gte, Lte, Gt, Lt, Caret, Tilde };
    Op op = Op::Caret;
    Version version;
    
    static std::optional<VersionReq> parse(const std::string& str) {
        VersionReq req;
        std::string vstr = str;
        
        if (vstr.empty()) return std::nullopt;
        
        // Parse operator with bounds checking
        if (vstr.length() >= 2) {
            if (vstr.substr(0, 2) == ">=") {
                req.op = Op::Gte;
                vstr = vstr.substr(2);
            } else if (vstr.substr(0, 2) == "<=") {
                req.op = Op::Lte;
                vstr = vstr.substr(2);
            } else if (vstr[0] == '^') {
                req.op = Op::Caret;
                vstr = vstr.substr(1);
            } else if (vstr[0] == '~') {
                req.op = Op::Tilde;
                vstr = vstr.substr(1);
            } else if (vstr[0] == '>') {
                req.op = Op::Gt;
                vstr = vstr.substr(1);
            } else if (vstr[0] == '<') {
                req.op = Op::Lt;
                vstr = vstr.substr(1);
            } else if (vstr[0] == '=') {
                req.op = Op::Exact;
                vstr = vstr.substr(1);
            } else {
                req.op = Op::Caret;  // Default
            }
        } else if (vstr.length() == 1) {
            // Single character - check operators
            if (vstr[0] == '^') {
                req.op = Op::Caret;
                vstr = "";
            } else if (vstr[0] == '~') {
                req.op = Op::Tilde;
                vstr = "";
            } else if (vstr[0] == '>') {
                req.op = Op::Gt;
                vstr = "";
            } else if (vstr[0] == '<') {
                req.op = Op::Lt;
                vstr = "";
            } else if (vstr[0] == '=') {
                req.op = Op::Exact;
                vstr = "";
            } else {
                req.op = Op::Caret;
            }
        }
        
        auto v = Version::parse(vstr);
        if (!v) return std::nullopt;
        req.version = *v;
        return req;
    }
    
    bool matches(const Version& v) const {
        switch (op) {
            case Op::Exact:
                return v == version;
            case Op::Gte:
                return !(v < version);
            case Op::Lte:
                return !(version < v);
            case Op::Gt:
                return version < v;
            case Op::Lt:
                return v < version;
            case Op::Caret:
                // ^1.2.3 means >=1.2.3 and <2.0.0 (if major > 0)
                if (v < version) return false;
                if (version.major > 0) {
                    return v.major == version.major;
                }
                return v.minor == version.minor;
            case Op::Tilde:
                // ~1.2.3 means >=1.2.3 and <1.3.0
                if (v < version) return false;
                return v.major == version.major && v.minor == version.minor;
        }
        return false;
    }
};

/**
 * Dependency specification.
 */
struct Dependency {
    std::string name;
    VersionReq versionReq;
    std::string path;        // For local path dependencies
    std::string git;         // For git dependencies
    std::string branch;      // Git branch
    bool optional = false;
    
    Dependency() = default;
    Dependency(const std::string& n, const std::string& ver)
        : name(n) {
        auto req = VersionReq::parse(ver);
        if (req) versionReq = *req;
    }
};

/**
 * Package manifest (astra.toml content).
 */
struct PackageManifest {
    std::string name;
    Version version;
    std::string description;
    std::vector<std::string> authors;
    std::string license;
    std::string repository;
    std::string homepage;
    std::string documentation;
    std::vector<std::string> keywords;
    std::vector<std::string> categories;
    
    std::map<std::string, Dependency> dependencies;
    std::map<std::string, Dependency> devDependencies;
    
    std::string entryPoint = "src/lib.astra";  // Main module
    
    /**
     * Parse a TOML-like manifest file.
     * (Simplified parser - real implementation would use a TOML library)
     */
    static std::optional<PackageManifest> parse(const std::string& content) {
        PackageManifest manifest;
        std::istringstream stream(content);
        std::string line;
        std::string currentSection;
        
        while (std::getline(stream, line)) {
            // Trim whitespace
            size_t start = line.find_first_not_of(" \t");
            if (start == std::string::npos) continue;
            line = line.substr(start);
            
            // Skip comments
            if (line[0] == '#') continue;
            
            // Check for section header
            if (line[0] == '[') {
                size_t end = line.find(']');
                if (end != std::string::npos) {
                    currentSection = line.substr(1, end - 1);
                }
                continue;
            }
            
            // Parse key = value
            size_t eqPos = line.find('=');
            if (eqPos == std::string::npos) continue;
            
            std::string key = line.substr(0, eqPos);
            std::string value = line.substr(eqPos + 1);
            
            // Trim
            while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
            while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) value = value.substr(1);
            
            // Remove quotes
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                value = value.substr(1, value.size() - 2);
            }
            
            // Assign to manifest
            if (currentSection.empty() || currentSection == "package") {
                if (key == "name") manifest.name = value;
                else if (key == "version") {
                    auto v = Version::parse(value);
                    if (v) manifest.version = *v;
                }
                else if (key == "description") manifest.description = value;
                else if (key == "license") manifest.license = value;
                else if (key == "repository") manifest.repository = value;
            } else if (currentSection == "dependencies") {
                manifest.dependencies[key] = Dependency(key, value);
            } else if (currentSection == "dev-dependencies") {
                manifest.devDependencies[key] = Dependency(key, value);
            }
        }
        
        if (manifest.name.empty()) return std::nullopt;
        return manifest;
    }
    
    /**
     * Serialize manifest to TOML format.
     */
    std::string toTOML() const {
        std::ostringstream out;
        
        out << "[package]\n";
        out << "name = \"" << name << "\"\n";
        out << "version = \"" << version.toString() << "\"\n";
        if (!description.empty()) out << "description = \"" << description << "\"\n";
        if (!license.empty()) out << "license = \"" << license << "\"\n";
        if (!repository.empty()) out << "repository = \"" << repository << "\"\n";
        
        if (!dependencies.empty()) {
            out << "\n[dependencies]\n";
            for (const auto& [name, dep] : dependencies) {
                out << name << " = \"" << dep.versionReq.version.toString() << "\"\n";
            }
        }
        
        if (!devDependencies.empty()) {
            out << "\n[dev-dependencies]\n";
            for (const auto& [name, dep] : devDependencies) {
                out << name << " = \"" << dep.versionReq.version.toString() << "\"\n";
            }
        }
        
        return out.str();
    }
};

/**
 * Resolved package with all information needed.
 */
struct ResolvedPackage {
    std::string name;
    Version version;
    std::string path;        // Filesystem path to package
    PackageManifest manifest;
};

/**
 * Package manager for Astra.
 * 
 * Provides package management functionality including:
 * - Reading and writing package manifests
 * - Resolving module paths
 * - Managing dependencies (simulation)
 */
class PackageManager {
public:
    PackageManager() {
        initDefaultPaths();
    }
    
    /**
     * Initialize a new package in the current directory.
     */
    bool init(const std::string& name, const std::string& path = ".") {
        PackageManifest manifest;
        manifest.name = name;
        manifest.version = Version(0, 1, 0);
        manifest.description = "An Astra package";
        manifest.license = "MIT";
        
        // Create directory structure
        std::filesystem::create_directories(path + "/src");
        std::filesystem::create_directories(path + "/tests");
        
        // Write manifest
        std::ofstream manifestFile(path + "/astra.toml");
        if (!manifestFile) return false;
        manifestFile << manifest.toTOML();
        
        // Create main library file
        std::ofstream libFile(path + "/src/lib.astra");
        if (!libFile) return false;
        libFile << "# " << name << " - Main library\n";
        libFile << "# Add your code here\n\n";
        libFile << "fn greet(name: string) -> string {\n";
        libFile << "    return \"Hello, \" + name + \"!\"\n";
        libFile << "}\n";
        
        return true;
    }
    
    /**
     * Load package manifest from directory.
     */
    std::optional<PackageManifest> loadManifest(const std::string& path) {
        std::string manifestPath = path + "/astra.toml";
        std::ifstream file(manifestPath);
        if (!file) return std::nullopt;
        
        std::stringstream buffer;
        buffer << file.rdbuf();
        return PackageManifest::parse(buffer.str());
    }
    
    /**
     * Resolve a module path to a file path.
     * 
     * Examples:
     * - "std.io" -> "<stdlib>/io.astra"
     * - "my_dep.utils" -> "<packages>/my_dep/src/utils.astra"
     * - "local.module" -> "./src/local/module.astra"
     */
    std::optional<std::string> resolveModule(const std::string& modulePath) {
        // Split module path
        std::vector<std::string> parts;
        std::string part;
        std::istringstream stream(modulePath);
        while (std::getline(stream, part, '.')) {
            parts.push_back(part);
        }
        
        if (parts.empty()) return std::nullopt;
        
        // Check standard library
        if (parts[0] == "std") {
            std::string path = stdlibPath_;
            for (size_t i = 1; i < parts.size(); ++i) {
                path += "/" + parts[i];
            }
            path += ".astra";
            if (std::filesystem::exists(path)) return path;
        }
        
        // Check installed packages
        auto it = installedPackages_.find(parts[0]);
        if (it != installedPackages_.end()) {
            std::string path = it->second.path + "/src";
            for (size_t i = 1; i < parts.size(); ++i) {
                path += "/" + parts[i];
            }
            path += ".astra";
            if (std::filesystem::exists(path)) return path;
        }
        
        // Check local paths
        for (const auto& searchPath : modulePaths_) {
            std::string path = searchPath;
            for (const auto& p : parts) {
                path += "/" + p;
            }
            path += ".astra";
            if (std::filesystem::exists(path)) return path;
        }
        
        return std::nullopt;
    }
    
    /**
     * Add a module search path.
     */
    void addModulePath(const std::string& path) {
        modulePaths_.push_back(path);
    }
    
    /**
     * Set the standard library path.
     */
    void setStdlibPath(const std::string& path) {
        stdlibPath_ = path;
    }
    
    /**
     * Set the registry URL for package downloads.
     */
    void setRegistryUrl(const std::string& url) {
        registryUrl_ = url;
    }
    
    /**
     * Search for packages in the registry.
     */
    std::vector<std::string> search(const std::string& query) {
        if (registryUrl_.empty()) {
            return {};
        }
        
        std::string url = registryUrl_ + "/search?q=" + urlEncode(query);
        std::string response = httpGet(url);
        
        // Parse JSON response (simplified)
        std::vector<std::string> results;
        std::regex nameRegex(R"("name"\s*:\s*"([^"]+)")");
        std::sregex_iterator iter(response.begin(), response.end(), nameRegex);
        std::sregex_iterator end;
        
        for (; iter != end; ++iter) {
            results.push_back((*iter)[1]);
        }
        
        return results;
    }
    
    /**
     * Get package information from registry.
     */
    std::optional<PackageManifest> fetchPackageInfo(const std::string& name, const std::string& version = "latest") {
        if (registryUrl_.empty()) {
            return std::nullopt;
        }
        
        std::string url = registryUrl_ + "/packages/" + urlEncode(name);
        if (version != "latest") {
            url += "/" + urlEncode(version);
        }
        
        std::string response = httpGet(url);
        if (response.empty()) {
            return std::nullopt;
        }
        
        // Parse package manifest from JSON response
        return parsePackageManifestFromJson(response);
    }
    
    /**
     * Install a package from the registry.
     */
    bool install(const std::string& name, const std::string& version = "latest") {
        // Check if already installed
        if (isInstalled(name)) {
            return true;
        }
        
        // Fetch package info
        auto manifest = fetchPackageInfo(name, version);
        if (!manifest) {
            // Fallback to local installation
            ResolvedPackage pkg;
            pkg.name = name;
            pkg.version = Version::parse(version).value_or(Version(1, 0, 0));
            pkg.path = packagesPath_ + "/" + name;
            installedPackages_[name] = pkg;
            return true;
        }
        
        // Download package
        std::string downloadUrl = registryUrl_ + "/packages/" + urlEncode(name) + 
                                 "/" + urlEncode(manifest->version.toString()) + "/download";
        std::string packageData = httpGet(downloadUrl);
        
        if (packageData.empty()) {
            return false;
        }
        
        // Extract package (simplified - would need tar/zip extraction)
        std::string packageDir = packagesPath_ + "/" + name;
        std::filesystem::create_directories(packageDir);
        
        // Save manifest
        std::ofstream manifestFile(packageDir + "/astra.toml");
        manifestFile << manifest->toTOML();
        
        // Create resolved package
        ResolvedPackage pkg;
        pkg.name = name;
        pkg.version = manifest->version;
        pkg.path = packageDir;
        pkg.manifest = *manifest;
        
        installedPackages_[name] = pkg;
        
        // Install dependencies recursively
        for (const auto& [depName, dep] : manifest->dependencies) {
            install(depName, dep.versionReq.version.toString());
        }
        
        return true;
    }
    
    /**
     * Check if a package is installed.
     */
    bool isInstalled(const std::string& name) const {
        return installedPackages_.find(name) != installedPackages_.end();
    }
    
    /**
     * Get list of installed packages.
     */
    std::vector<std::string> listInstalled() const {
        std::vector<std::string> result;
        for (const auto& [name, _] : installedPackages_) {
            result.push_back(name);
        }
        return result;
    }
    
private:
    void initDefaultPaths() {
        // Set default paths
        stdlibPath_ = "astra/stdlib";
        packagesPath_ = ".astra/packages";
        modulePaths_ = {".", "./src", "./modules"};
        registryUrl_ = "https://registry.astra-lang.org";  // Default registry
    }
    
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }
    
    std::string httpGet(const std::string& url) {
        static std::mutex curlMutex;
        std::lock_guard<std::mutex> lock(curlMutex);
        
        CURL* curl = curl_easy_init();
        if (!curl) {
            return "";
        }
        
        std::string response;
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
        
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        
        if (res != CURLE_OK) {
            return "";
        }
        
        return response;
    }
    
    std::string urlEncode(const std::string& str) {
        std::ostringstream encoded;
        encoded.fill('0');
        encoded << std::hex;
        
        for (char c : str) {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                encoded << c;
            } else {
                encoded << '%' << std::setw(2) << static_cast<int>(static_cast<unsigned char>(c));
            }
        }
        
        return encoded.str();
    }
    
    std::optional<PackageManifest> parsePackageManifestFromJson(const std::string& json) {
        // Simplified JSON parsing for package manifest
        PackageManifest manifest;
        
        // Extract name
        std::regex nameRegex(R"("name"\s*:\s*"([^"]+)")");
        std::smatch match;
        if (std::regex_search(json, match, nameRegex)) {
            manifest.name = match[1];
        }
        
        // Extract version
        std::regex versionRegex(R"("version"\s*:\s*"([^"]+)")");
        if (std::regex_search(json, match, versionRegex)) {
            auto v = Version::parse(match[1]);
            if (v) manifest.version = *v;
        }
        
        // Extract description
        std::regex descRegex(R"("description"\s*:\s*"([^"]+)")");
        if (std::regex_search(json, match, descRegex)) {
            manifest.description = match[1];
        }
        
        if (manifest.name.empty()) {
            return std::nullopt;
        }
        
        return manifest;
    }
    
    std::string stdlibPath_;
    std::string packagesPath_;
    std::vector<std::string> modulePaths_;
    std::map<std::string, ResolvedPackage> installedPackages_;
    std::string registryUrl_;
};

} // namespace astra

#endif // ASTRA_PACKAGE_MANAGER_HPP
