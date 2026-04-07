/**
 * Networking.hpp - Networking standard library for Astra
 * 
 * Provides HTTP client functionality:
 * - HTTP GET, POST, PUT, DELETE requests
 * - Request/response handling
 * - URL parsing
 * - Header management
 */

#ifndef ASTRA_NETWORKING_HPP
#define ASTRA_NETWORKING_HPP

#include "runtime/Value.hpp"
#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <curl/curl.h>
#include <memory>

namespace astra {
namespace stdlib {

/**
 * HTTP response object.
 */
struct HttpResponse {
    int statusCode = 0;
    std::string body;
    std::map<std::string, std::string> headers;
    
    Value toValue() const {
        auto mapObj = ArcPtr<MapObject>(new MapObject());
        mapObj->set("status", Value(statusCode));
        mapObj->set("body", Value(ArcPtr<StringObject>(new StringObject(body))));
        
        auto headersMap = ArcPtr<MapObject>(new MapObject());
        for (const auto& [key, value] : headers) {
            headersMap->set(key, Value(ArcPtr<StringObject>(new StringObject(value))));
        }
        mapObj->set("headers", Value(headersMap));
        
        return Value(mapObj);
    }
};

/**
 * HTTP client for making requests.
 */
class HttpClient {
public:
    HttpClient() {
        curl_global_init(CURL_GLOBAL_DEFAULT);
    }
    
    ~HttpClient() {
        curl_global_cleanup();
    }
    
    /**
     * Make an HTTP GET request.
     */
    HttpResponse get(const std::string& url, 
                     const std::map<std::string, std::string>& headers = {}) {
        return request("GET", url, "", headers);
    }
    
    /**
     * Make an HTTP POST request.
     */
    HttpResponse post(const std::string& url, 
                      const std::string& body,
                      const std::map<std::string, std::string>& headers = {}) {
        return request("POST", url, body, headers);
    }
    
    /**
     * Make an HTTP PUT request.
     */
    HttpResponse put(const std::string& url,
                     const std::string& body,
                     const std::map<std::string, std::string>& headers = {}) {
        return request("PUT", url, body, headers);
    }
    
    /**
     * Make an HTTP DELETE request.
     */
    HttpResponse del(const std::string& url,
                     const std::map<std::string, std::string>& headers = {}) {
        return request("DELETE", url, "", headers);
    }
    
private:
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }
    
    static size_t HeaderCallback(char* buffer, size_t size, size_t nitems, void* userp) {
        std::string header(buffer, size * nitems);
        size_t colon = header.find(':');
        if (colon != std::string::npos) {
            std::string key = header.substr(0, colon);
            std::string value = header.substr(colon + 1);
            // Trim whitespace
            while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
                value = value.substr(1);
            }
            while (!value.empty() && (value.back() == ' ' || value.back() == '\t' || value.back() == '\r' || value.back() == '\n')) {
                value.pop_back();
            }
            ((std::map<std::string, std::string>*)userp)->insert({key, value});
        }
        return size * nitems;
    }
    
    HttpResponse request(const std::string& method,
                        const std::string& url,
                        const std::string& body,
                        const std::map<std::string, std::string>& headers) {
        HttpResponse response;
        CURL* curl = curl_easy_init();
        
        if (!curl) {
            response.statusCode = -1;
            return response;
        }
        
        struct curl_slist* headerList = nullptr;
        
        // Set URL
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        
        // Set method
        if (method == "POST") {
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
        } else if (method == "PUT") {
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PUT");
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
        } else if (method == "DELETE") {
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "DELETE");
        }
        
        // Set headers
        for (const auto& [key, value] : headers) {
            std::string header = key + ": " + value;
            headerList = curl_slist_append(headerList, header.c_str());
        }
        if (headerList) {
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headerList);
        }
        
        // Set write callback
        std::string responseBody;
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseBody);
        
        // Set header callback
        std::map<std::string, std::string> responseHeaders;
        curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, HeaderCallback);
        curl_easy_setopt(curl, CURLOPT_HEADERDATA, &responseHeaders);
        
        // Perform request
        CURLcode res = curl_easy_perform(curl);
        
        if (res == CURLE_OK) {
            long statusCode;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statusCode);
            response.statusCode = static_cast<int>(statusCode);
            response.body = responseBody;
            response.headers = responseHeaders;
        } else {
            response.statusCode = -1;
        }
        
        if (headerList) {
            curl_slist_free_all(headerList);
        }
        curl_easy_cleanup(curl);
        
        return response;
    }
};

/**
 * Networking standard library functions.
 */
class Networking {
public:
    /**
     * HTTP GET request.
     * Usage: http_get(url, headers?) -> response map
     */
    static Value http_get(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value();
        }
        
        std::string url = args[0].asString();
        std::map<std::string, std::string> headers;
        
        if (args.size() > 1 && args[1].isMap()) {
            auto* mapObj = args[1].mapObject();
            auto keys = mapObj->keys();
            for (const auto& key : keys) {
                auto val = mapObj->get(key);
                if (val.isString()) {
                    headers[key] = val.asString();
                }
            }
        }
        
        HttpClient client;
        auto response = client.get(url, headers);
        return response.toValue();
    }
    
    /**
     * HTTP POST request.
     * Usage: http_post(url, body, headers?) -> response map
     */
    static Value http_post(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString() || !args[1].isString()) {
            return Value();
        }
        
        std::string url = args[0].asString();
        std::string body = args[1].asString();
        std::map<std::string, std::string> headers;
        
        if (args.size() > 2 && args[2].isMap()) {
            auto* mapObj = args[2].mapObject();
            auto keys = mapObj->keys();
            for (const auto& key : keys) {
                auto val = mapObj->get(key);
                if (val.isString()) {
                    headers[key] = val.asString();
                }
            }
        }
        
        HttpClient client;
        auto response = client.post(url, body, headers);
        return response.toValue();
    }
    
    /**
     * HTTP PUT request.
     * Usage: http_put(url, body, headers?) -> response map
     */
    static Value http_put(const std::vector<Value>& args) {
        if (args.size() < 2 || !args[0].isString() || !args[1].isString()) {
            return Value();
        }
        
        std::string url = args[0].asString();
        std::string body = args[1].asString();
        std::map<std::string, std::string> headers;
        
        if (args.size() > 2 && args[2].isMap()) {
            auto* mapObj = args[2].mapObject();
            auto keys = mapObj->keys();
            for (const auto& key : keys) {
                auto val = mapObj->get(key);
                if (val.isString()) {
                    headers[key] = val.asString();
                }
            }
        }
        
        HttpClient client;
        auto response = client.put(url, body, headers);
        return response.toValue();
    }
    
    /**
     * HTTP DELETE request.
     * Usage: http_delete(url, headers?) -> response map
     */
    static Value http_delete(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value();
        }
        
        std::string url = args[0].asString();
        std::map<std::string, std::string> headers;
        
        if (args.size() > 1 && args[1].isMap()) {
            auto* mapObj = args[1].mapObject();
            auto keys = mapObj->keys();
            for (const auto& key : keys) {
                auto val = mapObj->get(key);
                if (val.isString()) {
                    headers[key] = val.asString();
                }
            }
        }
        
        HttpClient client;
        auto response = client.del(url, headers);
        return response.toValue();
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_NETWORKING_HPP

