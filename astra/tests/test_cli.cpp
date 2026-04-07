/**
 * test_cli.cpp - Unit tests for CLI module
 *
 * Tests:
 * - Flag parsing (--flag value, --flag, --flag=value)
 * - Short flags (-f, -f value)
 * - Positional arguments
 * - Option access with defaults
 * - Help text generation
 */

#include <catch2/catch_test_macros.hpp>
#include "runtime/Value.hpp"
#include "stdlib/CLI.hpp"

using namespace astra;

TEST_CASE("parse_flags handles --flag=value format", "[cli]") {
    std::vector<Value> args = {Value("--name=Alice")};
    Value result = stdlib::CLI::parse_flags(args);

    REQUIRE(result.isMap());
    const auto& map = result.asMap();

    REQUIRE(map.find("name") != map.end());
    CHECK(map.at("name").isString());
    CHECK(map.at("name").asString() == "Alice");
}

TEST_CASE("parse_flags handles --flag boolean format", "[cli]") {
    std::vector<Value> args = {Value("--verbose")};
    Value result = stdlib::CLI::parse_flags(args);

    REQUIRE(result.isMap());
    const auto& map = result.asMap();

    REQUIRE(map.find("verbose") != map.end());
    CHECK(map.at("verbose").isBool());
    CHECK(map.at("verbose").asBool() == true);
}

TEST_CASE("parse_flags handles --flag=true and --flag=false", "[cli]") {
    std::vector<Value> args = {Value("--verbose=true"), Value("--quiet=false")};
    Value result = stdlib::CLI::parse_flags(args);

    REQUIRE(result.isMap());
    const auto& map = result.asMap();

    REQUIRE(map.find("verbose") != map.end());
    CHECK(map.at("verbose").isBool());
    CHECK(map.at("verbose").asBool() == true);

    REQUIRE(map.find("quiet") != map.end());
    CHECK(map.at("quiet").isBool());
    CHECK(map.at("quiet").asBool() == false);
}

TEST_CASE("parse_flags handles short flags", "[cli]") {
    std::vector<Value> args = {Value("-v")};
    Value result = stdlib::CLI::parse_flags(args);

    REQUIRE(result.isMap());
    const auto& map = result.asMap();

    REQUIRE(map.find("v") != map.end());
    CHECK(map.at("v").isBool());
    CHECK(map.at("v").asBool() == true);
}

TEST_CASE("parse_flags handles short flag with value", "[cli]") {
    std::vector<Value> args = {Value("-n=Alice")};
    Value result = stdlib::CLI::parse_flags(args);

    REQUIRE(result.isMap());
    const auto& map = result.asMap();

    REQUIRE(map.find("n") != map.end());
    CHECK(map.at("n").isString());
    CHECK(map.at("n").asString() == "Alice");
}

TEST_CASE("parse_flags handles positional arguments", "[cli]") {
    std::vector<Value> args = {Value("input.txt"), Value("output.txt")};
    Value result = stdlib::CLI::parse_flags(args);

    REQUIRE(result.isMap());
    const auto& map = result.asMap();

    REQUIRE(map.find("_positional") != map.end());
    CHECK(map.at("_positional").isArray());
    const auto& positional = map.at("_positional").asArray();
    REQUIRE(positional.size() == 2);
    CHECK(positional[0].asString() == "input.txt");
    CHECK(positional[1].asString() == "output.txt");
}

TEST_CASE("parse_flags handles mixed flags and positional", "[cli]") {
    // All standalone flags are boolean; use --flag=value for values
    std::vector<Value> args = {Value("--verbose"), Value("--name=test"), Value("input.txt")};
    Value result = stdlib::CLI::parse_flags(args);

    REQUIRE(result.isMap());
    const auto& map = result.asMap();

    CHECK(map.at("verbose").asBool() == true);
    CHECK(map.at("name").asString() == "test");

    auto posIt = map.find("_positional");
    REQUIRE(posIt != map.end());
    REQUIRE(posIt->second.isArray());
    const auto& positional = posIt->second.asArray();
    REQUIRE(positional.size() == 1);
    CHECK(positional[0].asString() == "input.txt");
}

TEST_CASE("parse_flags handles -- separator", "[cli]") {
    std::vector<Value> args = {Value("--verbose"), Value("--"), Value("--not-a-flag")};
    Value result = stdlib::CLI::parse_flags(args);

    REQUIRE(result.isMap());
    const auto& map = result.asMap();

    CHECK(map.at("verbose").asBool() == true);

    const auto& positional = map.at("_positional").asArray();
    REQUIRE(positional.size() == 1);
    CHECK(positional[0].asString() == "--not-a-flag");
}

TEST_CASE("has_opt returns true for existing flags", "[cli]") {
    auto mapObj = ArcPtr<MapObject>(new MapObject());
    mapObj->set("verbose", Value(true));
    Value opts = Value(mapObj);

    std::vector<Value> args = {opts, Value("verbose")};
    Value result = stdlib::CLI::has_opt(args);

    CHECK(result.asBool() == true);
}

TEST_CASE("has_opt returns false for missing flags", "[cli]") {
    auto mapObj = ArcPtr<MapObject>(new MapObject());
    mapObj->set("name", Value("Alice"));
    Value opts = Value(mapObj);

    std::vector<Value> args = {opts, Value("verbose")};
    Value result = stdlib::CLI::has_opt(args);

    CHECK(result.asBool() == false);
}

TEST_CASE("has_opt returns false for explicitly false flags", "[cli]") {
    auto mapObj = ArcPtr<MapObject>(new MapObject());
    mapObj->set("quiet", Value(false));
    Value opts = Value(mapObj);

    std::vector<Value> args = {opts, Value("quiet")};
    Value result = stdlib::CLI::has_opt(args);

    CHECK(result.asBool() == false);
}

TEST_CASE("get_opt returns value for existing flag", "[cli]") {
    auto mapObj = ArcPtr<MapObject>(new MapObject());
    mapObj->set("name", Value("Alice"));
    Value opts = Value(mapObj);

    std::vector<Value> args = {opts, Value("name"), Value("Default")};
    Value result = stdlib::CLI::get_opt(args);

    CHECK(result.isString());
    CHECK(result.asString() == "Alice");
}

TEST_CASE("get_opt returns default for missing flag", "[cli]") {
    auto mapObj = ArcPtr<MapObject>(new MapObject());
    mapObj->set("other", Value("value"));
    Value opts = Value(mapObj);

    std::vector<Value> args = {opts, Value("name"), Value("Default")};
    Value result = stdlib::CLI::get_opt(args);

    CHECK(result.isString());
    CHECK(result.asString() == "Default");
}

TEST_CASE("get_opt returns default value of any type", "[cli]") {
    auto mapObj = ArcPtr<MapObject>(new MapObject());
    Value opts = Value(mapObj);

    // Test with integer default
    std::vector<Value> args1 = {opts, Value("count"), Value(static_cast<int64_t>(42))};
    Value result1 = stdlib::CLI::get_opt(args1);
    CHECK(result1.isInt());
    CHECK(result1.asInt() == 42);

    // Test with boolean default
    std::vector<Value> args2 = {opts, Value("verbose"), Value(false)};
    Value result2 = stdlib::CLI::get_opt(args2);
    CHECK(result2.isBool());
    CHECK(result2.asBool() == false);
}

TEST_CASE("generate_help produces formatted output", "[cli]") {
    // Create flags info array
    std::vector<Value> flagsInfo;

    auto flag1 = ArcPtr<MapObject>(new MapObject());
    flag1->set("flag", Value("name"));
    flag1->set("desc", Value("Name to greet"));
    flag1->set("default", Value("World"));
    flagsInfo.push_back(Value(flag1));

    auto flag2 = ArcPtr<MapObject>(new MapObject());
    flag2->set("flag", Value("verbose"));
    flag2->set("desc", Value("Enable verbose output"));
    flag2->set("default", Value("false"));
    flagsInfo.push_back(Value(flag2));

    std::vector<Value> args = {Value("myapp"), Value(ArcPtr<ArrayObject>(new ArrayObject(flagsInfo)))};
    Value result = stdlib::CLI::generate_help(args);

    REQUIRE(result.isString());
    std::string help = result.asString();

    CHECK(help.find("Usage: myapp [OPTIONS]") != std::string::npos);
    CHECK(help.find("--name VALUE") != std::string::npos);
    CHECK(help.find("Name to greet") != std::string::npos);
    CHECK(help.find("(default: World)") != std::string::npos);
    CHECK(help.find("--verbose") != std::string::npos);
    CHECK(help.find("Enable verbose output") != std::string::npos);
    CHECK(help.find("--help") != std::string::npos);
}

TEST_CASE("generate_help handles empty flags", "[cli]") {
    std::vector<Value> args = {Value("simpleapp"), Value(ArcPtr<ArrayObject>(new ArrayObject()))};
    Value result = stdlib::CLI::generate_help(args);

    REQUIRE(result.isString());
    std::string help = result.asString();

    CHECK(help.find("Usage: simpleapp [OPTIONS]") != std::string::npos);
    CHECK(help.find("--help") != std::string::npos);
}

TEST_CASE("cli_flags integration test - typical usage", "[cli]") {
    // Simulate: myapp --name Alice --verbose input.txt
    std::vector<Value> args = {
        Value("--name"),
        Value("Alice"),
        Value("--verbose"),
        Value("input.txt")
    };

    Value opts = stdlib::CLI::parse_flags(args);
    REQUIRE(opts.isMap());
    const auto& map = opts.asMap();

    // Check parsed values
    CHECK(map.at("name").asString() == "Alice");
    CHECK(map.at("verbose").asBool() == true);

    // Check positional
    const auto& positional = map.at("_positional").asArray();
    REQUIRE(positional.size() == 1);
    CHECK(positional[0].asString() == "input.txt");

    // Test has_opt
    std::vector<Value> hasArgs1 = {opts, Value("name")};
    CHECK(stdlib::CLI::has_opt(hasArgs1).asBool() == true);

    std::vector<Value> hasArgs2 = {opts, Value("missing")};
    CHECK(stdlib::CLI::has_opt(hasArgs2).asBool() == false);

    // Test get_opt with default
    std::vector<Value> getArgs1 = {opts, Value("name"), Value("Default")};
    CHECK(stdlib::CLI::get_opt(getArgs1).asString() == "Alice");

    std::vector<Value> getArgs2 = {opts, Value("missing"), Value("Default")};
    CHECK(stdlib::CLI::get_opt(getArgs2).asString() == "Default");
}
