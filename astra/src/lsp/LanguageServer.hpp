/**
 * LanguageServer.hpp - Language Server Protocol support for Astra
 * 
 * Provides IDE integration through the Language Server Protocol:
 * - Code completion
 * - Go to definition
 * - Find references
 * - Hover information
 * - Diagnostics
 * - Code actions
 * 
 * This is a simplified implementation. A full LSP server would use
 * a proper LSP library and handle all protocol messages.
 */

#ifndef ASTRA_LANGUAGE_SERVER_HPP
#define ASTRA_LANGUAGE_SERVER_HPP

#include <string>
#include <vector>
#include <map>
#include <optional>
#include <functional>
#include <regex>
#include <set>
#include <sstream>
#include "parser/AST.hpp"
#include "semantic/TypeSystem.hpp"

namespace astra {
namespace lsp {

/**
 * Position in a text document (0-indexed).
 */
struct Position {
    int line = 0;
    int character = 0;
    
    Position() = default;
    Position(int l, int c) : line(l), character(c) {}
    
    bool operator<(const Position& other) const {
        if (line != other.line) return line < other.line;
        return character < other.character;
    }
    
    bool operator==(const Position& other) const {
        return line == other.line && character == other.character;
    }
};

/**
 * Range in a text document.
 */
struct Range {
    Position start;
    Position end;
    
    Range() = default;
    Range(Position s, Position e) : start(s), end(e) {}
    Range(int sl, int sc, int el, int ec) 
        : start(sl, sc), end(el, ec) {}
    
    bool contains(const Position& pos) const {
        if (pos.line < start.line || pos.line > end.line) return false;
        if (pos.line == start.line && pos.character < start.character) return false;
        if (pos.line == end.line && pos.character > end.character) return false;
        return true;
    }
};

/**
 * Location of a symbol.
 */
struct Location {
    std::string uri;
    Range range;
    
    Location() = default;
    Location(const std::string& u, Range r) : uri(u), range(r) {}
};

/**
 * Diagnostic severity levels.
 */
enum class DiagnosticSeverity {
    Error = 1,
    Warning = 2,
    Information = 3,
    Hint = 4
};

/**
 * Diagnostic message.
 */
struct Diagnostic {
    Range range;
    DiagnosticSeverity severity;
    std::string code;
    std::string source = "astra";
    std::string message;
    
    Diagnostic() : severity(DiagnosticSeverity::Error) {}
    Diagnostic(Range r, DiagnosticSeverity s, const std::string& msg)
        : range(r), severity(s), message(msg) {}
};

/**
 * Completion item kind.
 */
enum class CompletionItemKind {
    Text = 1,
    Method = 2,
    Function = 3,
    Constructor = 4,
    Field = 5,
    Variable = 6,
    Class = 7,
    Interface = 8,
    Module = 9,
    Property = 10,
    Unit = 11,
    Value = 12,
    Enum = 13,
    Keyword = 14,
    Snippet = 15,
    Color = 16,
    File = 17,
    Reference = 18,
    Folder = 19,
    EnumMember = 20,
    Constant = 21,
    Struct = 22,
    Event = 23,
    Operator = 24,
    TypeParameter = 25
};

/**
 * Completion item.
 */
struct CompletionItem {
    std::string label;
    CompletionItemKind kind;
    std::string detail;
    std::string documentation;
    std::string insertText;
    
    CompletionItem() : kind(CompletionItemKind::Text) {}
    CompletionItem(const std::string& lbl, CompletionItemKind k)
        : label(lbl), kind(k), insertText(lbl) {}
};

/**
 * Hover information.
 */
struct Hover {
    std::string contents;  // Markdown content
    std::optional<Range> range;
    
    Hover() = default;
    Hover(const std::string& c) : contents(c) {}
};

/**
 * Symbol kind for document symbols.
 */
enum class SymbolKind {
    File = 1,
    Module = 2,
    Namespace = 3,
    Package = 4,
    Class = 5,
    Method = 6,
    Property = 7,
    Field = 8,
    Constructor = 9,
    Enum = 10,
    Interface = 11,
    Function = 12,
    Variable = 13,
    Constant = 14,
    String = 15,
    Number = 16,
    Boolean = 17,
    Array = 18,
    Object = 19,
    Key = 20,
    Null = 21,
    EnumMember = 22,
    Struct = 23,
    Event = 24,
    Operator = 25,
    TypeParameter = 26
};

/**
 * Document symbol.
 */
struct DocumentSymbol {
    std::string name;
    std::string detail;
    SymbolKind kind;
    Range range;
    Range selectionRange;
    std::vector<DocumentSymbol> children;
    
    DocumentSymbol() : kind(SymbolKind::Variable) {}
    DocumentSymbol(const std::string& n, SymbolKind k, Range r)
        : name(n), kind(k), range(r), selectionRange(r) {}
};

/**
 * Code action kind.
 */
enum class CodeActionKind {
    QuickFix,
    Refactor,
    RefactorExtract,
    RefactorInline,
    RefactorRewrite,
    Source,
    SourceOrganizeImports
};

/**
 * Text edit for code actions.
 */
struct TextEdit {
    Range range;
    std::string newText;
    
    TextEdit() = default;
    TextEdit(Range r, const std::string& t) : range(r), newText(t) {}
};

/**
 * Code action.
 */
struct CodeAction {
    std::string title;
    CodeActionKind kind;
    std::vector<Diagnostic> diagnostics;
    std::vector<TextEdit> edits;
    
    CodeAction() : kind(CodeActionKind::QuickFix) {}
    CodeAction(const std::string& t, CodeActionKind k)
        : title(t), kind(k) {}
};

/**
 * Document state tracked by the server.
 */
struct DocumentState {
    std::string uri;
    std::string content;
    int version = 0;
    std::optional<Program> ast;
    std::vector<Diagnostic> diagnostics;
    std::vector<DocumentSymbol> symbols;
    
    // Symbol table for quick lookups
    std::map<std::string, Location> definitions;
    std::map<std::string, std::vector<Location>> references;
};

/**
 * Astra Language Server.
 * 
 * Provides IDE features for the Astra language.
 */
class LanguageServer {
public:
    LanguageServer() {
        initKeywords();
        initBuiltins();
    }
    
    /**
     * Open a document and parse it.
     */
    void openDocument(const std::string& uri, const std::string& content) {
        DocumentState doc;
        doc.uri = uri;
        doc.content = content;
        doc.version = 1;
        
        // Parse and analyze
        analyzeDocument(doc);
        
        documents_[uri] = std::move(doc);
    }
    
    /**
     * Update a document.
     */
    void updateDocument(const std::string& uri, const std::string& content, int version) {
        auto it = documents_.find(uri);
        if (it == documents_.end()) {
            openDocument(uri, content);
            return;
        }
        
        it->second.content = content;
        it->second.version = version;
        analyzeDocument(it->second);
    }
    
    /**
     * Close a document.
     */
    void closeDocument(const std::string& uri) {
        documents_.erase(uri);
    }
    
    /**
     * Get diagnostics for a document.
     */
    std::vector<Diagnostic> getDiagnostics(const std::string& uri) {
        auto it = documents_.find(uri);
        if (it == documents_.end()) return {};
        return it->second.diagnostics;
    }
    
    /**
     * Get completions at a position.
     */
    std::vector<CompletionItem> getCompletions(const std::string& uri, Position pos) {
        std::vector<CompletionItem> items;
        
        auto it = documents_.find(uri);
        if (it == documents_.end()) return items;
        
        // Get the current line and word prefix
        std::string prefix = getWordAtPosition(it->second.content, pos);
        
        // Add keywords
        for (const auto& kw : keywords_) {
            if (prefix.empty() || startsWith(kw, prefix)) {
                items.emplace_back(kw, CompletionItemKind::Keyword);
            }
        }
        
        // Add built-in functions
        for (const auto& [name, info] : builtins_) {
            if (prefix.empty() || startsWith(name, prefix)) {
                CompletionItem item(name, CompletionItemKind::Function);
                item.detail = info.signature;
                item.documentation = info.documentation;
                items.push_back(item);
            }
        }
        
        // Add symbols from document
        for (const auto& [name, loc] : it->second.definitions) {
            if (prefix.empty() || startsWith(name, prefix)) {
                items.emplace_back(name, CompletionItemKind::Variable);
            }
        }
        
        return items;
    }
    
    /**
     * Get hover information.
     */
    std::optional<Hover> getHover(const std::string& uri, Position pos) {
        auto it = documents_.find(uri);
        if (it == documents_.end()) return std::nullopt;
        
        std::string word = getWordAtPosition(it->second.content, pos);
        if (word.empty()) return std::nullopt;
        
        // Check keywords
        if (keywords_.count(word)) {
            return Hover("**" + word + "** (keyword)");
        }
        
        // Check built-ins
        auto builtinIt = builtins_.find(word);
        if (builtinIt != builtins_.end()) {
            std::string content = "```astra\n" + builtinIt->second.signature + "\n```\n\n";
            content += builtinIt->second.documentation;
            return Hover(content);
        }
        
        // Check document symbols
        auto defIt = it->second.definitions.find(word);
        if (defIt != it->second.definitions.end()) {
            return Hover("**" + word + "** - defined at line " + 
                        std::to_string(defIt->second.range.start.line + 1));
        }
        
        return std::nullopt;
    }
    
    /**
     * Go to definition.
     */
    std::optional<Location> getDefinition(const std::string& uri, Position pos) {
        auto it = documents_.find(uri);
        if (it == documents_.end()) return std::nullopt;
        
        std::string word = getWordAtPosition(it->second.content, pos);
        if (word.empty()) return std::nullopt;
        
        auto defIt = it->second.definitions.find(word);
        if (defIt != it->second.definitions.end()) {
            return defIt->second;
        }
        
        return std::nullopt;
    }
    
    /**
     * Find all references.
     */
    std::vector<Location> getReferences(const std::string& uri, Position pos) {
        auto it = documents_.find(uri);
        if (it == documents_.end()) return {};
        
        std::string word = getWordAtPosition(it->second.content, pos);
        if (word.empty()) return {};
        
        auto refIt = it->second.references.find(word);
        if (refIt != it->second.references.end()) {
            return refIt->second;
        }
        
        return {};
    }
    
    /**
     * Get document symbols.
     */
    std::vector<DocumentSymbol> getDocumentSymbols(const std::string& uri) {
        auto it = documents_.find(uri);
        if (it == documents_.end()) return {};
        return it->second.symbols;
    }
    
    /**
     * Get code actions for a range.
     */
    std::vector<CodeAction> getCodeActions(const std::string& uri, Range range,
                                            const std::vector<Diagnostic>& diagnostics) {
        std::vector<CodeAction> actions;
        
        // Suggest quick fixes for diagnostics
        for (const auto& diag : diagnostics) {
            if (diag.message.find("undefined variable") != std::string::npos) {
                // Extract variable name from message
                size_t start = diag.message.find('\'');
                size_t end = diag.message.rfind('\'');
                if (start != std::string::npos && end != std::string::npos && end > start) {
                    std::string varName = diag.message.substr(start + 1, end - start - 1);
                    
                    CodeAction action("Add 'let " + varName + " = ...'", CodeActionKind::QuickFix);
                    action.diagnostics.push_back(diag);
                    action.edits.push_back(TextEdit(
                        Range(diag.range.start.line, 0, diag.range.start.line, 0),
                        "let " + varName + " = 0  # FIXME: Replace with appropriate initial value\n"
                    ));
                    actions.push_back(action);
                }
            }
        }
        
        return actions;
    }
    
private:
    struct BuiltinInfo {
        std::string signature;
        std::string documentation;
    };
    
    void initKeywords() {
        keywords_ = {
            "let", "var", "fn", "return", "if", "else", "elif",
            "while", "for", "in", "break", "continue", "match",
            "true", "false", "none", "and", "or", "not",
            "struct", "class", "trait", "impl", "self", "new",
            "async", "await", "spawn", "import", "from", "as",
            "pub", "priv"
        };
    }
    
    void initBuiltins() {
        builtins_["print"] = {
            "fn print(value: any)",
            "Print a value to standard output."
        };
        builtins_["str"] = {
            "fn str(value: any) -> string",
            "Convert a value to its string representation."
        };
        builtins_["len"] = {
            "fn len(collection: any) -> int",
            "Get the length of a collection (array, string, map)."
        };
        builtins_["range"] = {
            "fn range(start: int, end: int) -> array",
            "Create an array of integers from start to end-1."
        };
        builtins_["sqrt"] = {
            "fn sqrt(x: float) -> float",
            "Compute the square root of x."
        };
        builtins_["abs"] = {
            "fn abs(x: number) -> number",
            "Get the absolute value of x."
        };
    }
    
    void analyzeDocument(DocumentState& doc) {
        doc.diagnostics.clear();
        doc.symbols.clear();
        doc.definitions.clear();
        doc.references.clear();
        
        // Parse the document
        // In a full implementation, this would use the actual parser
        // For now, do basic analysis
        
        // Extract symbols and references from the content
        extractSymbols(doc);
    }
    
    void extractSymbols(DocumentState& doc) {
        std::istringstream stream(doc.content);
        std::string line;
        int lineNum = 0;
        
        std::regex letVarRegex(R"((let|var)\s+(\w+))");
        std::regex fnRegex(R"(fn\s+(\w+)\s*[\(<])");
        std::regex structClassRegex(R"((struct|class|trait)\s+(\w+))");
        
        while (std::getline(stream, line)) {
            std::smatch match;
            
            // Check for let/var declarations
            if (std::regex_search(line, match, letVarRegex)) {
                std::string name = match[2];
                int col = static_cast<int>(match.position(2));
                Range range(lineNum, col, lineNum, col + static_cast<int>(name.length()));
                
                DocumentSymbol sym(name, SymbolKind::Variable, range);
                doc.symbols.push_back(sym);
                doc.definitions[name] = Location(doc.uri, range);
            }
            
            // Check for function definitions
            if (std::regex_search(line, match, fnRegex)) {
                std::string name = match[1];
                int col = static_cast<int>(match.position(1));
                Range range(lineNum, col, lineNum, col + static_cast<int>(name.length()));
                
                DocumentSymbol sym(name, SymbolKind::Function, range);
                doc.symbols.push_back(sym);
                doc.definitions[name] = Location(doc.uri, range);
            }
            
            // Check for struct/class/trait definitions
            if (std::regex_search(line, match, structClassRegex)) {
                std::string kind = match[1];
                std::string name = match[2];
                int col = static_cast<int>(match.position(2));
                Range range(lineNum, col, lineNum, col + static_cast<int>(name.length()));
                
                SymbolKind symKind = kind == "struct" ? SymbolKind::Struct :
                                     kind == "class" ? SymbolKind::Class :
                                     SymbolKind::Interface;
                
                DocumentSymbol sym(name, symKind, range);
                doc.symbols.push_back(sym);
                doc.definitions[name] = Location(doc.uri, range);
            }
            
            lineNum++;
        }
    }
    
    std::string getWordAtPosition(const std::string& content, Position pos) {
        std::istringstream stream(content);
        std::string line;
        int lineNum = 0;
        
        while (std::getline(stream, line) && lineNum < pos.line) {
            lineNum++;
        }
        
        if (lineNum != pos.line) return "";
        if (pos.character >= static_cast<int>(line.length())) return "";
        
        // Find word boundaries
        int start = pos.character;
        int end = pos.character;
        
        while (start > 0 && (std::isalnum(line[start - 1]) || line[start - 1] == '_')) {
            start--;
        }
        while (end < static_cast<int>(line.length()) && 
               (std::isalnum(line[end]) || line[end] == '_')) {
            end++;
        }
        
        if (start >= end) return "";
        return line.substr(start, end - start);
    }
    
    static bool startsWith(const std::string& str, const std::string& prefix) {
        if (prefix.size() > str.size()) return false;
        return str.compare(0, prefix.size(), prefix) == 0;
    }
    
    std::map<std::string, DocumentState> documents_;
    std::set<std::string> keywords_;
    std::map<std::string, BuiltinInfo> builtins_;
};

} // namespace lsp
} // namespace astra

#endif // ASTRA_LANGUAGE_SERVER_HPP
