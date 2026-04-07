/**
 * CLI.hpp - Standard library Command Line Interface module for Astra
 *
 * Provides functions for parsing and handling command-line arguments:
 * - cli_args() - Get raw command-line arguments as array
 * - parse_flags(args) - Parse arguments into a Map of flag names to values
 * - has_opt(map, key) - Check if an option exists
 * - get_opt(map, key, default) - Get option value with default fallback
 * - generate_help(app_name, flags_info) - Generate formatted help text
 *
 * Example usage:
 *   let args = cli_args()
 *   let opts = parse_flags(args)
 *   let name = get_opt(opts, "name", "World")
 *   let verbose = get_opt(opts, "verbose", false)
 *
 *   if has_opt(opts, "help") {
 *       print(generate_help("myapp", [
 *           {flag: "name", desc: "Name to greet", default: "World"},
 *           {flag: "verbose", desc: "Enable verbose output", default: "false"}
 *       ]))
 *       cli_exit(0)
 *   }
 */

#ifndef ASTRA_STDLIB_CLI_HPP
#define ASTRA_STDLIB_CLI_HPP

#include "runtime/Value.hpp"
#include <string>
#include <vector>
#include <sstream>

namespace astra {
namespace stdlib {

/**
 * CLI module - provides command-line argument parsing utilities.
 */
class CLI {
public:
    /**
     * Get raw command-line arguments.
     * Returns an array of strings (excluding program name).
     */
    static Value cli_args(const std::vector<Value>&) {
        // This is handled by the interpreter's args() builtin
        // This function is a placeholder for documentation
        return Value(ArcPtr<ArrayObject>(new ArrayObject()));
    }

    /**
     * Parse command-line flags into a Map.
     *
     * Supported formats:
     * - `--flag value` -> {"flag": "value"}
     * - `--flag` -> {"flag": true}
     * - `--flag=true` -> {"flag": true}
     * - `--flag=false` -> {"flag": false}
     * - `-f` -> {"f": true} (short flags)
     * - `-f value` -> {"f": "value"}
     * - `--` stops parsing, rest are positional arguments
     *
     * Positional arguments are stored under "_positional" key as an array.
     *
     * Example:
     *   parse_flags(["--name", "Alice", "--verbose"])
     *   -> {"name": "Alice", "verbose": true, "_positional": []}
     */
    static Value parse_flags(const std::vector<Value>& args) {
        auto mapObj = ArcPtr<MapObject>(new MapObject());
        std::vector<Value> positional;

        size_t i = 0;
        while (i < args.size()) {
            const auto& arg = args[i];

            if (!arg.isString()) {
                positional.push_back(arg);
                ++i;
                continue;
            }

            const std::string& str = arg.asString();

            // Stop parsing at "--"
            if (str == "--") {
                ++i;
                while (i < args.size()) {
                    positional.push_back(args[i]);
                    ++i;
                }
                break;
            }

            // Must start with dash to be a flag
            if (str.empty() || str[0] != '-') {
                positional.push_back(arg);
                ++i;
                continue;
            }

            // Extract flag name (strip leading dashes)
            std::string flagName = str;
            if (flagName.size() > 2 && flagName[0] == '-' && flagName[1] == '-') {
                flagName = flagName.substr(2);
            } else if (flagName.size() > 1 && flagName[0] == '-') {
                flagName = flagName.substr(1);
            }

            // Check for = in flag (e.g., --flag=value or --flag=true)
            auto eqPos = flagName.find('=');
            if (eqPos != std::string::npos) {
                std::string name = flagName.substr(0, eqPos);
                std::string value = flagName.substr(eqPos + 1);

                // Check for boolean literals
                if (value == "true") {
                    mapObj->set(name, Value(true));
                } else if (value == "false") {
                    mapObj->set(name, Value(false));
                } else {
                    mapObj->set(name, Value(value));
                }
                ++i;
                continue;
            }

            // Common boolean-only flags that never take values
            auto isBooleanFlag = [](const std::string& name) -> bool {
                return name == "verbose" || name == "v" ||
                       name == "quiet" || name == "q" ||
                       name == "help" || name == "h" ||
                       name == "debug" || name == "version";
            };

            // Check if next argument is a value (not a flag)
            // Only consume value if flag is not a known boolean flag
            if (!isBooleanFlag(flagName) && i + 1 < args.size()) {
                const auto& nextArg = args[i + 1];
                if (nextArg.isString()) {
                    const std::string& nextStr = nextArg.asString();
                    // If next arg doesn't start with dash, it's a value
                    if (!nextStr.empty() && nextStr[0] != '-') {
                        mapObj->set(flagName, Value(nextStr));
                        i += 2;
                        continue;
                    }
                }
            }

            // Boolean flag (no value)
            mapObj->set(flagName, Value(true));
            ++i;
        }

        // Store positional arguments
        mapObj->set("_positional", Value(ArcPtr<ArrayObject>(new ArrayObject(positional))));

        return Value(mapObj);
    }

    /**
     * Check if an option exists in the parsed flags map.
     * Returns true if the key exists and is not false/none.
     */
    static Value has_opt(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isMap()) {
            return Value(false);
        }

        const auto& map = args[0].asMap();
        if (!args[1].isString()) {
            return Value(false);
        }

        const std::string& key = args[1].asString();
        auto it = map.find(key);
        if (it == map.end()) {
            return Value(false);
        }

        // Consider false and none as "not set"
        const Value& val = it->second;
        if (val.isBool() && !val.asBool()) {
            return Value(false);
        }
        if (val.isNone()) {
            return Value(false);
        }

        return Value(true);
    }

    /**
     * Get an option value with a default fallback.
     * Returns the value if it exists, otherwise returns the default.
     */
    static Value get_opt(const std::vector<Value>& args) {
        if (args.size() < 3 || !args[0].isMap()) {
            if (args.size() >= 3) {
                return args[2];  // Return default if map is invalid
            }
            return Value();
        }

        const auto& map = args[0].asMap();
        if (!args[1].isString()) {
            return args.size() >= 3 ? args[2] : Value();
        }

        const std::string& key = args[1].asString();
        auto it = map.find(key);
        if (it == map.end()) {
            return args[2];  // Return default
        }

        return it->second;
    }

    /**
     * Generate formatted help text.
     *
     * Args:
     *   app_name: string - Name of the application
     *   flags_info: array of {flag: string, desc: string, default: string}
     *
     * Returns formatted help string.
     */
    static Value generate_help(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value("");
        }

        const std::string& appName = args[0].asString();

        std::ostringstream out;
        out << "Usage: " << appName << " [OPTIONS]\n";
        out << "\nOptions:\n";

        if (args.size() > 1 && args[1].isArray()) {
            const auto& arr = args[1].asArray();

            for (const auto& item : arr) {
                if (!item.isMap()) continue;

                const auto& m = item.asMap();

                std::string flag, desc, defaultVal;

                auto fit = m.find("flag");
                if (fit != m.end() && fit->second.isString()) {
                    flag = fit->second.asString();
                }

                auto dit = m.find("desc");
                if (dit != m.end() && dit->second.isString()) {
                    desc = dit->second.asString();
                }

                auto defit = m.find("default");
                if (defit != m.end() && defit->second.isString()) {
                    defaultVal = defit->second.asString();
                }

                if (flag.empty()) continue;

                // Format: --flag VALUE      Description (default: X)
                out << "  --" << flag;

                // Determine if flag takes a value based on default
                bool takesValue = !defaultVal.empty() &&
                                  defaultVal != "true" &&
                                  defaultVal != "false" &&
                                  defaultVal != "on" &&
                                  defaultVal != "off";

                if (takesValue) {
                    out << " VALUE";
                }

                // Pad to align descriptions
                size_t currentLen = 4 + flag.length() + (takesValue ? 6 : 0);
                size_t padding = currentLen >= 24 ? 1 : (24 - currentLen);
                for (size_t i = 0; i < padding; ++i) {
                    out << " ";
                }

                out << desc;

                if (!defaultVal.empty()) {
                    out << " (default: " << defaultVal << ")";
                }

                out << "\n";
            }
        }

        // Always include help flag
        out << "  -h, --help        Show this help message\n";

        return Value(out.str());
    }

    /**
     * Exit the program with a status code.
     */
    static Value cli_exit(const std::vector<Value>& args) {
        int64_t code = 0;
        if (!args.empty() && args[0].isInt()) {
            code = args[0].asInt();
        }
        std::exit(static_cast<int>(code));
        return Value();  // Never reached
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_CLI_HPP
