/**
 * AsyncHTTP.hpp - Async HTTP client for Astra
 *
 * Provides non-blocking HTTP requests integrated with the async runtime:
 * - http_get(url, headers?) -> Future
 * - http_post(url, body, headers?) -> Future
 * - http_put(url, body, headers?) -> Future
 * - http_delete(url, headers?) -> Future
 *
 * Example usage:
 *   let response = await http_get("https://api.example.com/data")
 *   print(response.body)
 *
 *   let result = await http_post("https://api.example.com/users",
 *                                "{\"name\":\"Alice\"}",
 *                                {"Content-Type": "application/json"})
 */

#ifndef ASTRA_STDLIB_ASYNC_HTTP_HPP
#define ASTRA_STDLIB_ASYNC_HTTP_HPP

#include "runtime/Value.hpp"
#include "runtime/AsyncRuntime.hpp"
#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <memory>
#include <curl/curl.h>

namespace astra {
namespace stdlib {

/**
 * HTTP response data.
 */
struct AsyncHttpResponse {
    int statusCode = 0;
    std::string body;
    std::map<std::string, std::string> headers;
    std::string error;

    Value toValue() const {
        auto mapObj = ArcPtr<MapObject>(new MapObject());
        mapObj->set("status", Value(static_cast<int64_t>(statusCode)));
        mapObj->set("body", Value(ArcPtr<StringObject>(new StringObject(body))));
        mapObj->set("error", Value(ArcPtr<StringObject>(new StringObject(error))));

        auto headersMap = ArcPtr<MapObject>(new MapObject());
        for (const auto& [key, value] : headers) {
            headersMap->set(key, Value(ArcPtr<StringObject>(new StringObject(value))));
        }
        mapObj->set("headers", Value(headersMap));

        return Value(mapObj);
    }
};

/**
 * Callback data for async HTTP requests.
 */
struct AsyncHttpCallbackData {
    std::string responseBody;
    std::map<std::string, std::string> responseHeaders;
    CURL* curl = nullptr;
    ArcPtr<FutureObject> future;
    std::string error;

    AsyncHttpCallbackData(ArcPtr<FutureObject> fut) : future(std::move(fut)) {}
};

/**
 * Async HTTP client.
 */
class AsyncHttpClient {
public:
    AsyncHttpClient() {
        curl_global_init(CURL_GLOBAL_DEFAULT);
    }

    ~AsyncHttpClient() {
        curl_global_cleanup();
    }

    /**
     * Make an async HTTP GET request.
     * Returns a Future that resolves to the response.
     */
    ArcPtr<FutureObject> get(const std::string& url,
                             const std::map<std::string, std::string>& headers = {}) {
        return request("GET", url, "", headers);
    }

    /**
     * Make an async HTTP POST request.
     */
    ArcPtr<FutureObject> post(const std::string& url,
                              const std::string& body,
                              const std::map<std::string, std::string>& headers = {}) {
        return request("POST", url, body, headers);
    }

    /**
     * Make an async HTTP PUT request.
     */
    ArcPtr<FutureObject> put(const std::string& url,
                             const std::string& body,
                             const std::map<std::string, std::string>& headers = {}) {
        return request("PUT", url, body, headers);
    }

    /**
     * Make an async HTTP DELETE request.
     */
    ArcPtr<FutureObject> del(const std::string& url,
                             const std::map<std::string, std::string>& headers = {}) {
        return request("DELETE", url, "", headers);
    }

private:
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        auto* data = static_cast<AsyncHttpCallbackData*>(userp);
        data->responseBody.append(static_cast<char*>(contents), size * nmemb);
        return size * nmemb;
    }

    static size_t HeaderCallback(char* buffer, size_t size, size_t nitems, void* userp) {
        auto* data = static_cast<AsyncHttpCallbackData*>(userp);
        std::string header(buffer, size * nitems);
        size_t colon = header.find(':');
        if (colon != std::string::npos) {
            std::string key = header.substr(0, colon);
            std::string value = header.substr(colon + 1);
            // Trim whitespace
            while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
                value = value.substr(1);
            }
            while (!value.empty() && (value.back() == ' ' || value.back() == '\t' ||
                                      value.back() == '\r' || value.back() == '\n')) {
                value.pop_back();
            }
            data->responseHeaders[key] = value;
        }
        return size * nitems;
    }

    ArcPtr<FutureObject> request(const std::string& method,
                                 const std::string& url,
                                 const std::string& body,
                                 const std::map<std::string, std::string>& headers) {
        auto future = ArcPtr<FutureObject>(new FutureObject());
        auto* callbackData = new AsyncHttpCallbackData(future);

        // Create curl handle
        CURL* curl = curl_easy_init();
        if (!curl) {
            future->setError("Failed to initialize CURL");
            delete callbackData;
            return future;
        }

        callbackData->curl = curl;

        // Build header list
        struct curl_slist* headerList = nullptr;
        for (const auto& [key, value] : headers) {
            std::string header = key + ": " + value;
            headerList = curl_slist_append(headerList, header.c_str());
        }

        // Configure curl
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, callbackData);
        curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, HeaderCallback);
        curl_easy_setopt(curl, CURLOPT_HEADERDATA, callbackData);
        curl_easy_setopt(curl, CURLOPT_PRIVATE, callbackData);

        // Set method-specific options
        if (method == "POST") {
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
        } else if (method == "PUT") {
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PUT");
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
        } else if (method == "DELETE") {
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "DELETE");
        }

        if (headerList) {
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headerList);
        }

        // Schedule the request to run in a worker thread
        EventLoop::instance().spawn([curl, callbackData, method, headerList]() -> Value {
            AsyncHttpResponse response;

            // Perform the request
            CURLcode res = curl_easy_perform(curl);

            if (res == CURLE_OK) {
                long statusCode;
                curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statusCode);
                response.statusCode = static_cast<int>(statusCode);
                response.body = callbackData->responseBody;
                response.headers = callbackData->responseHeaders;
            } else {
                response.statusCode = -1;
                response.error = curl_easy_strerror(res);
            }

            // Cleanup curl
            if (headerList) {
                curl_slist_free_all(headerList);
            }
            curl_easy_cleanup(curl);

            // Resolve the future
            callbackData->future->setResult(response.toValue());
            delete callbackData;

            return response.toValue();
        }, "http_" + method + "_" + url);

        return future;
    }
};

/**
 * Async HTTP standard library functions.
 *
 * These functions return Future objects that can be awaited.
 */
class AsyncHTTP {
public:
    /**
     * Async HTTP GET request.
     * Usage: await http_get(url) or await http_get(url, headers)
     *
     * Returns a response map with:
     * - status: int (HTTP status code)
     * - body: string (response body)
     * - headers: map (response headers)
     * - error: string (error message if any)
     */
    static Value http_get(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            auto future = ArcPtr<FutureObject>(new FutureObject());
            future->setError("http_get requires a URL string argument");
            return wrapFuture(future);
        }

        std::string url = args[0].asString();
        std::map<std::string, std::string> headers;

        if (args.size() > 1 && args[1].isMap()) {
            const auto& mapObj = args[1].asMap();
            for (const auto& [key, value] : mapObj) {
                if (value.isString()) {
                    headers[key] = value.asString();
                }
            }
        }

        AsyncHttpClient client;
        auto future = client.get(url, headers);
        return wrapFuture(future);
    }

    /**
     * Async HTTP POST request.
     * Usage: await http_post(url, body) or await http_post(url, body, headers)
     */
    static Value http_post(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString() || !args[1].isString()) {
            auto future = ArcPtr<FutureObject>(new FutureObject());
            future->setError("http_post requires url (string) and body (string) arguments");
            return wrapFuture(future);
        }

        std::string url = args[0].asString();
        std::string body = args[1].asString();
        std::map<std::string, std::string> headers;

        if (args.size() > 2 && args[2].isMap()) {
            const auto& mapObj = args[2].asMap();
            for (const auto& [key, value] : mapObj) {
                if (value.isString()) {
                    headers[key] = value.asString();
                }
            }
        }

        AsyncHttpClient client;
        auto future = client.post(url, body, headers);
        return wrapFuture(future);
    }

    /**
     * Async HTTP PUT request.
     * Usage: await http_put(url, body) or await http_put(url, body, headers)
     */
    static Value http_put(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString() || !args[1].isString()) {
            auto future = ArcPtr<FutureObject>(new FutureObject());
            future->setError("http_put requires url (string) and body (string) arguments");
            return wrapFuture(future);
        }

        std::string url = args[0].asString();
        std::string body = args[1].asString();
        std::map<std::string, std::string> headers;

        if (args.size() > 2 && args[2].isMap()) {
            const auto& mapObj = args[2].asMap();
            for (const auto& [key, value] : mapObj) {
                if (value.isString()) {
                    headers[key] = value.asString();
                }
            }
        }

        AsyncHttpClient client;
        auto future = client.put(url, body, headers);
        return wrapFuture(future);
    }

    /**
     * Async HTTP DELETE request.
     * Usage: await http_delete(url) or await http_delete(url, headers)
     */
    static Value http_delete(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            auto future = ArcPtr<FutureObject>(new FutureObject());
            future->setError("http_delete requires a URL string argument");
            return wrapFuture(future);
        }

        std::string url = args[0].asString();
        std::map<std::string, std::string> headers;

        if (args.size() > 1 && args[1].isMap()) {
            const auto& mapObj = args[1].asMap();
            for (const auto& [key, value] : mapObj) {
                if (value.isString()) {
                    headers[key] = value.asString();
                }
            }
        }

        AsyncHttpClient client;
        auto future = client.del(url, headers);
        return wrapFuture(future);
    }

private:
    /**
     * Wrap a FutureObject in a callable function for await.
     * This matches the pattern used by async_resolved in AsyncRuntime.
     */
    static Value wrapFuture(ArcPtr<FutureObject> future) {
        auto awaitFn = ArcPtr<FunctionObject>(new FunctionObject(
            [future](const std::vector<Value>&) -> Value {
                return future->await();
            },
            "http_future_await"
        ));
        return Value(awaitFn);
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_ASYNC_HTTP_HPP
