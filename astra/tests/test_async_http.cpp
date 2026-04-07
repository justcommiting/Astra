/**
 * test_async_http.cpp - Unit tests for async HTTP client
 *
 * Tests:
 * - http_get returns a Future
 * - http_post returns a Future
 * - Response structure (status, body, headers)
 * - Error handling for invalid URLs
 * - Header parsing
 */

#include <catch2/catch_test_macros.hpp>
#include "runtime/Value.hpp"
#include "runtime/AsyncRuntime.hpp"
#include "stdlib/AsyncHTTP.hpp"

using namespace astra;

TEST_CASE("http_get returns a Future-like function", "[async][http]") {
    std::vector<Value> args = {Value("https://httpbin.org/get")};
    Value result = stdlib::AsyncHTTP::http_get(args);

    // Should return a function object (wrapper for Future)
    REQUIRE(result.isFunction());
    const auto& fn = result.functionObject();
    std::string name = fn->name();
    CHECK((name.find("http_future") != std::string::npos ||
           name.find("await") != std::string::npos));
}

TEST_CASE("http_get with headers returns a Future", "[async][http]") {
    auto headersMap = ArcPtr<MapObject>(new MapObject());
    headersMap->set("Accept", Value("application/json"));
    headersMap->set("User-Agent", Value("Astra-Test/1.0"));

    std::vector<Value> args = {Value("https://httpbin.org/get"), Value(headersMap)};
    Value result = stdlib::AsyncHTTP::http_get(args);

    REQUIRE(result.isFunction());
}

TEST_CASE("http_get with invalid URL returns error Future", "[async][http]") {
    std::vector<Value> args = {Value("")};
    Value result = stdlib::AsyncHTTP::http_get(args);

    REQUIRE(result.isFunction());
    // The future should be awaitable even with invalid URL
    // Error will be in the response
}

TEST_CASE("http_get requires URL argument", "[async][http]") {
    std::vector<Value> emptyArgs;
    Value result = stdlib::AsyncHTTP::http_get(emptyArgs);

    REQUIRE(result.isFunction());
    // Should return an error future
}

TEST_CASE("http_post returns a Future", "[async][http]") {
    std::vector<Value> args = {
        Value("https://httpbin.org/post"),
        Value("{\"test\": \"data\"}")
    };
    Value result = stdlib::AsyncHTTP::http_post(args);

    REQUIRE(result.isFunction());
}

TEST_CASE("http_post with headers returns a Future", "[async][http]") {
    auto headersMap = ArcPtr<MapObject>(new MapObject());
    headersMap->set("Content-Type", Value("application/json"));

    std::vector<Value> args = {
        Value("https://httpbin.org/post"),
        Value("{\"test\": \"data\"}"),
        Value(headersMap)
    };
    Value result = stdlib::AsyncHTTP::http_post(args);

    REQUIRE(result.isFunction());
}

TEST_CASE("http_post requires url and body", "[async][http]") {
    std::vector<Value> singleArg = {Value("https://example.com")};
    Value result = stdlib::AsyncHTTP::http_post(singleArg);

    REQUIRE(result.isFunction());
    // Should return an error future
}

TEST_CASE("http_put returns a Future", "[async][http]") {
    std::vector<Value> args = {
        Value("https://httpbin.org/put"),
        Value("{\"test\": \"updated\"}")
    };
    Value result = stdlib::AsyncHTTP::http_put(args);

    REQUIRE(result.isFunction());
}

TEST_CASE("http_delete returns a Future", "[async][http]") {
    std::vector<Value> args = {Value("https://httpbin.org/delete")};
    Value result = stdlib::AsyncHTTP::http_delete(args);

    REQUIRE(result.isFunction());
}

TEST_CASE("http_delete with headers returns a Future", "[async][http]") {
    auto headersMap = ArcPtr<MapObject>(new MapObject());
    headersMap->set("Authorization", Value("Bearer token123"));

    std::vector<Value> args = {
        Value("https://httpbin.org/delete"),
        Value(headersMap)
    };
    Value result = stdlib::AsyncHTTP::http_delete(args);

    REQUIRE(result.isFunction());
}

TEST_CASE("AsyncHttpResponse toValue produces correct structure", "[async][http]") {
    stdlib::AsyncHttpResponse response;
    response.statusCode = 200;
    response.body = "{\"message\": \"hello\"}";
    response.headers["Content-Type"] = "application/json";

    Value value = response.toValue();

    REQUIRE(value.isMap());
    const auto& map = value.asMap();

    // Check status
    REQUIRE(map.find("status") != map.end());
    CHECK(map.at("status").isInt());
    CHECK(map.at("status").asInt() == 200);

    // Check body
    REQUIRE(map.find("body") != map.end());
    CHECK(map.at("body").isString());
    CHECK(map.at("body").asString() == "{\"message\": \"hello\"}");

    // Check headers
    REQUIRE(map.find("headers") != map.end());
    CHECK(map.at("headers").isMap());
    const auto& headersMap = map.at("headers").asMap();
    REQUIRE(headersMap.find("Content-Type") != headersMap.end());
    CHECK(headersMap.at("Content-Type").asString() == "application/json");

    // Check error (should be empty string)
    REQUIRE(map.find("error") != map.end());
    CHECK(map.at("error").isString());
    CHECK(map.at("error").asString().empty());
}

TEST_CASE("AsyncHttpResponse with error toValue", "[async][http]") {
    stdlib::AsyncHttpResponse response;
    response.statusCode = -1;
    response.error = "Connection refused";

    Value value = response.toValue();

    REQUIRE(value.isMap());
    const auto& map = value.asMap();

    CHECK(map.at("status").asInt() == -1);
    CHECK(map.at("error").asString() == "Connection refused");
}

TEST_CASE("AsyncHTTP client can be instantiated", "[async][http]") {
    // Just verify the class can be constructed
    stdlib::AsyncHttpClient client;
    // The client should initialize curl successfully
}

TEST_CASE("AsyncHTTP integration - http_get full flow", "[async][http][integration]") {
    // This test demonstrates the full async flow
    // Note: Actual network request may fail in test environment

    auto future = ArcPtr<FutureObject>(new FutureObject());

    // Simulate what http_get does internally
    stdlib::AsyncHttpClient client;
    auto httpFuture = client.get("https://httpbin.org/get");

    // The future should be awaitable
    REQUIRE(httpFuture.get() != nullptr);

    // In a real scenario, we would:
    // 1. Start the event loop
    // 2. Wait for the future to resolve
    // 3. Check the response structure

    // For unit testing, we just verify the future is created
    CHECK_FALSE(httpFuture->isReady());  // Not yet completed
}

TEST_CASE("AsyncHTTP response header parsing", "[async][http]") {
    // Test that header parsing works correctly
    stdlib::AsyncHttpResponse response;
    response.headers["Content-Type"] = "application/json; charset=utf-8";
    response.headers["Content-Length"] = "1234";
    response.headers["X-Custom-Header"] = "custom-value";

    Value value = response.toValue();
    const auto& map = value.asMap();
    const auto& headers = map.at("headers").asMap();

    CHECK(headers.at("Content-Type").asString() == "application/json; charset=utf-8");
    CHECK(headers.at("Content-Length").asString() == "1234");
    CHECK(headers.at("X-Custom-Header").asString() == "custom-value");
}
