/**
 * LanguageServerMain.cpp - Standalone LSP server binary for Astra
 * 
 * Provides a Language Server Protocol server that can be used by IDEs
 * for code completion, go-to-definition, diagnostics, etc.
 */

#include "lsp/LanguageServer.hpp"
#include <iostream>
#include <string>
#include <sstream>
#include <regex>

namespace astra {
namespace lsp {

/**
 * Simple JSON-RPC message parser and handler.
 * In a production implementation, this would use a proper JSON-RPC library.
 */
class SimpleLSPHandler {
public:
    SimpleLSPHandler() {
        server_ = std::make_unique<LanguageServer>();
    }
    
    void run() {
        // Read initialization message
        std::string line;
        while (std::getline(std::cin, line)) {
            if (line.empty()) continue;
            
            // Simple message handling (production would use proper JSON-RPC)
            if (line.find("initialize") != std::string::npos) {
                handleInitialize();
            } else if (line.find("textDocument/didOpen") != std::string::npos) {
                handleDidOpen(line);
            } else if (line.find("textDocument/didChange") != std::string::npos) {
                handleDidChange(line);
            } else if (line.find("textDocument/completion") != std::string::npos) {
                handleCompletion(line);
            } else if (line.find("textDocument/hover") != std::string::npos) {
                handleHover(line);
            } else if (line.find("textDocument/definition") != std::string::npos) {
                handleDefinition(line);
            } else if (line.find("textDocument/references") != std::string::npos) {
                handleReferences(line);
            } else if (line.find("shutdown") != std::string::npos) {
                handleShutdown();
                break;
            }
        }
    }
    
private:
    void handleInitialize() {
        // Send initialize response
        std::cout << R"({"jsonrpc":"2.0","id":1,"result":{"capabilities":{
            "textDocumentSync":1,
            "completionProvider":{"triggerCharacters":["."]},
            "hoverProvider":true,
            "definitionProvider":true,
            "referencesProvider":true,
            "documentSymbolProvider":true,
            "codeActionProvider":true
        }}})" << std::endl;
    }
    
    void handleDidOpen(const std::string& message) {
        // Extract URI and content from message (simplified)
        std::regex uriRegex(R"delim("uri"\s*:\s*"([^"]+)")delim");
        std::regex contentRegex(R"delim("text"\s*:\s*"([^"]+)")delim");
        std::smatch match;
        
        std::string uri, content;
        if (std::regex_search(message, match, uriRegex)) {
            uri = match[1];
        }
        if (std::regex_search(message, match, contentRegex)) {
            content = match[1];
            // Unescape JSON string
            content = unescapeJsonString(content);
        }
        
        if (!uri.empty() && !content.empty()) {
            server_->openDocument(uri, content);
        }
    }
    
    void handleDidChange(const std::string& message) {
        // Similar to didOpen
        std::regex uriRegex(R"delim("uri"\s*:\s*"([^"]+)")delim");
        std::regex contentRegex(R"delim("text"\s*:\s*"([^"]+)")delim");
        std::smatch match;
        
        std::string uri, content;
        if (std::regex_search(message, match, uriRegex)) {
            uri = match[1];
        }
        if (std::regex_search(message, match, contentRegex)) {
            content = match[1];
            content = unescapeJsonString(content);
        }
        
        if (!uri.empty() && !content.empty()) {
            server_->updateDocument(uri, content, 1);
        }
    }
    
    void handleCompletion(const std::string& message) {
        // Extract position
        Position pos = extractPosition(message);
        std::string uri = extractUri(message);
        
        auto completions = server_->getCompletions(uri, pos);
        
        // Format response
        std::cout << R"({"jsonrpc":"2.0","id":1,"result":{"items":[)";
        bool first = true;
        for (const auto& item : completions) {
            if (!first) std::cout << ",";
            first = false;
            std::cout << R"({"label":")" << escapeJsonString(item.label) 
                      << R"(","kind":)" << static_cast<int>(item.kind) << "}";
        }
        std::cout << "]}}" << std::endl;
    }
    
    void handleHover(const std::string& message) {
        Position pos = extractPosition(message);
        std::string uri = extractUri(message);
        
        auto hover = server_->getHover(uri, pos);
        if (hover) {
            std::cout << R"({"jsonrpc":"2.0","id":1,"result":{"contents":")"
                      << escapeJsonString(hover->contents) << "\"}}" << std::endl;
        } else {
            std::cout << R"({"jsonrpc":"2.0","id":1,"result":null})" << std::endl;
        }
    }
    
    void handleDefinition(const std::string& message) {
        Position pos = extractPosition(message);
        std::string uri = extractUri(message);
        
        auto location = server_->getDefinition(uri, pos);
        if (location) {
            std::cout << R"({"jsonrpc":"2.0","id":1,"result":{"uri":")"
                      << location->uri << R"(","range":{)"
                      << R"("start":{"line":)" << location->range.start.line
                      << R"(,"character":)" << location->range.start.character << "},"
                      << R"("end":{"line":)" << location->range.end.line
                      << R"(,"character":)" << location->range.end.character << "}}}" << std::endl;
        } else {
            std::cout << R"({"jsonrpc":"2.0","id":1,"result":null})" << std::endl;
        }
    }
    
    void handleReferences(const std::string& message) {
        Position pos = extractPosition(message);
        std::string uri = extractUri(message);
        
        auto refs = server_->getReferences(uri, pos);
        
        std::cout << R"({"jsonrpc":"2.0","id":1,"result":[)";
        bool first = true;
        for (const auto& ref : refs) {
            if (!first) std::cout << ",";
            first = false;
            std::cout << R"({"uri":")" << ref.uri << R"(","range":{)"
                      << R"("start":{"line":)" << ref.range.start.line
                      << R"(,"character":)" << ref.range.start.character << "},"
                      << R"("end":{"line":)" << ref.range.end.line
                      << R"(,"character":)" << ref.range.end.character << "}}";
        }
        std::cout << "]}" << std::endl;
    }
    
    void handleShutdown() {
        std::cout << R"({"jsonrpc":"2.0","id":1,"result":null})" << std::endl;
    }
    
    Position extractPosition(const std::string& message) {
        Position pos;
        std::regex lineRegex(R"("line"\s*:\s*(\d+))");
        std::regex charRegex(R"("character"\s*:\s*(\d+))");
        std::smatch match;
        
        if (std::regex_search(message, match, lineRegex)) {
            pos.line = std::stoi(match[1]);
        }
        if (std::regex_search(message, match, charRegex)) {
            pos.character = std::stoi(match[1]);
        }
        
        return pos;
    }
    
    std::string extractUri(const std::string& message) {
        std::regex uriRegex(R"delim("uri"\s*:\s*"([^"]+)")delim");
        std::smatch match;
        if (std::regex_search(message, match, uriRegex)) {
            return match[1];
        }
        return "";
    }
    
    std::string escapeJsonString(const std::string& str) {
        std::ostringstream oss;
        for (char c : str) {
            switch (c) {
                case '"': oss << "\\\""; break;
                case '\\': oss << "\\\\"; break;
                case '\n': oss << "\\n"; break;
                case '\r': oss << "\\r"; break;
                case '\t': oss << "\\t"; break;
                default: oss << c; break;
            }
        }
        return oss.str();
    }
    
    std::string unescapeJsonString(const std::string& str) {
        std::ostringstream oss;
        for (size_t i = 0; i < str.length(); ++i) {
            if (str[i] == '\\' && i + 1 < str.length()) {
                switch (str[i + 1]) {
                    case '"': oss << '"'; ++i; break;
                    case '\\': oss << '\\'; ++i; break;
                    case 'n': oss << '\n'; ++i; break;
                    case 'r': oss << '\r'; ++i; break;
                    case 't': oss << '\t'; ++i; break;
                    default: oss << str[i]; break;
                }
            } else {
                oss << str[i];
            }
        }
        return oss.str();
    }
    
    std::unique_ptr<LanguageServer> server_;
};

} // namespace lsp
} // namespace astra

int main(int argc, char* argv[]) {
    astra::lsp::SimpleLSPHandler handler;
    handler.run();
    return 0;
}

