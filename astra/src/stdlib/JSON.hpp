/**
 * JSON.hpp - JSON parsing and serialization for Astra
 * 
 * Provides:
 * - JSON parsing from strings
 * - JSON serialization to strings
 * - Type-safe conversion between Astra values and JSON
 */

#ifndef ASTRA_JSON_HPP
#define ASTRA_JSON_HPP

#include "runtime/Value.hpp"
#include <string>
#include <sstream>
#include <cctype>
#include <stdexcept>
#include <iomanip>

namespace astra {
namespace stdlib {

/**
 * JSON parser for converting JSON strings to Astra values.
 */
class JSONParser {
public:
    static Value parse(const std::string& json) {
        JSONParser parser(json);
        return parser.parseValue();
    }
    
private:
    JSONParser(const std::string& json) : input_(json), pos_(0) {}
    
    void skipWhitespace() {
        while (pos_ < input_.length() && std::isspace(input_[pos_])) {
            pos_++;
        }
    }
    
    char peek() {
        skipWhitespace();
        if (pos_ >= input_.length()) return '\0';
        return input_[pos_];
    }
    
    char consume() {
        skipWhitespace();
        if (pos_ >= input_.length()) {
            throw std::runtime_error("Unexpected end of JSON");
        }
        return input_[pos_++];
    }
    
    void expect(char c) {
        char got = consume();
        if (got != c) {
            throw std::runtime_error(std::string("Expected '") + c + "', got '" + got + "'");
        }
    }
    
    Value parseValue() {
        skipWhitespace();
        char c = peek();
        
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '"') return parseString();
        if (c == '-' || std::isdigit(c)) return parseNumber();
        if (c == 't') return parseTrue();
        if (c == 'f') return parseFalse();
        if (c == 'n') return parseNull();
        
        throw std::runtime_error("Unexpected character in JSON");
    }
    
    Value parseObject() {
        expect('{');
        auto mapObj = ArcPtr<MapObject>(new MapObject());
        
        if (peek() == '}') {
            consume();
            return Value(mapObj);
        }
        
        while (true) {
            skipWhitespace();
            if (peek() != '"') {
                throw std::runtime_error("Expected string key in object");
            }
            
            std::string key = parseStringValue();
            skipWhitespace();
            expect(':');
            Value value = parseValue();
            
            mapObj->set(key, value);
            
            skipWhitespace();
            if (peek() == '}') {
                consume();
                break;
            }
            expect(',');
        }
        
        return Value(mapObj);
    }
    
    Value parseArray() {
        expect('[');
        std::vector<Value> elements;
        
        if (peek() == ']') {
            consume();
            return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
        }
        
        while (true) {
            elements.push_back(parseValue());
            skipWhitespace();
            if (peek() == ']') {
                consume();
                break;
            }
            expect(',');
        }
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(elements)));
    }
    
    std::string parseStringValue() {
        expect('"');
        std::string result;
        
        while (pos_ < input_.length()) {
            char c = input_[pos_++];
            
            if (c == '"') {
                return result;
            }
            
            if (c == '\\') {
                if (pos_ >= input_.length()) {
                    throw std::runtime_error("Incomplete escape sequence");
                }
                c = input_[pos_++];
                switch (c) {
                    case '"': result += '"'; break;
                    case '\\': result += '\\'; break;
                    case '/': result += '/'; break;
                    case 'b': result += '\b'; break;
                    case 'f': result += '\f'; break;
                    case 'n': result += '\n'; break;
                    case 'r': result += '\r'; break;
                    case 't': result += '\t'; break;
                    case 'u': {
                        // Unicode escape (simplified - just skip for now)
                        pos_ += 4;
                        result += '?';
                        break;
                    }
                    default: result += c; break;
                }
            } else {
                result += c;
            }
        }
        
        throw std::runtime_error("Unterminated string");
    }
    
    Value parseString() {
        return Value(ArcPtr<StringObject>(new StringObject(parseStringValue())));
    }
    
    Value parseNumber() {
        std::string numStr;
        bool isFloat = false;
        
        if (peek() == '-') {
            numStr += consume();
        }
        
        while (pos_ < input_.length() && std::isdigit(input_[pos_])) {
            numStr += input_[pos_++];
        }
        
        if (pos_ < input_.length() && input_[pos_] == '.') {
            isFloat = true;
            numStr += input_[pos_++];
            while (pos_ < input_.length() && std::isdigit(input_[pos_])) {
                numStr += input_[pos_++];
            }
        }
        
        if (pos_ < input_.length() && (input_[pos_] == 'e' || input_[pos_] == 'E')) {
            isFloat = true;
            numStr += input_[pos_++];
            if (pos_ < input_.length() && (input_[pos_] == '+' || input_[pos_] == '-')) {
                numStr += input_[pos_++];
            }
            while (pos_ < input_.length() && std::isdigit(input_[pos_])) {
                numStr += input_[pos_++];
            }
        }
        
        if (isFloat) {
            return Value(std::stod(numStr));
        } else {
            return Value(std::stoll(numStr));
        }
    }
    
    Value parseTrue() {
        expect('t');
        expect('r');
        expect('u');
        expect('e');
        return Value(true);
    }
    
    Value parseFalse() {
        expect('f');
        expect('a');
        expect('l');
        expect('s');
        expect('e');
        return Value(false);
    }
    
    Value parseNull() {
        expect('n');
        expect('u');
        expect('l');
        expect('l');
        return Value();  // none value
    }
    
    std::string input_;
    size_t pos_;
};

/**
 * JSON serializer for converting Astra values to JSON strings.
 */
class JSONSerializer {
public:
    static std::string stringify(const Value& value) {
        JSONSerializer serializer;
        return serializer.serialize(value);
    }
    
private:
    std::string serialize(const Value& value) {
        if (value.isInt()) {
            return std::to_string(value.asInt());
        }
        if (value.isFloat()) {
            std::ostringstream oss;
            oss << value.asFloat();
            return oss.str();
        }
        if (value.isBool()) {
            return value.asBool() ? "true" : "false";
        }
        if (value.isString()) {
            return serializeString(value.asString());
        }
        if (value.isArray()) {
            return serializeArray(value.arrayObject());
        }
        if (value.isMap()) {
            return serializeObject(value.mapObject());
        }
        if (value.isNone()) {
            return "null";
        }
        return "null";
    }
    
    std::string serializeString(const std::string& str) {
        std::ostringstream oss;
        oss << '"';
        for (char c : str) {
            switch (c) {
                case '"': oss << "\\\""; break;
                case '\\': oss << "\\\\"; break;
                case '\b': oss << "\\b"; break;
                case '\f': oss << "\\f"; break;
                case '\n': oss << "\\n"; break;
                case '\r': oss << "\\r"; break;
                case '\t': oss << "\\t"; break;
                default:
                    if (std::iscntrl(c)) {
                        oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                    } else {
                        oss << c;
                    }
                    break;
            }
        }
        oss << '"';
        return oss.str();
    }
    
    std::string serializeArray(ArrayObject* arr) {
        std::ostringstream oss;
        oss << '[';
        size_t len = arr->length();
        for (size_t i = 0; i < len; ++i) {
            if (i > 0) oss << ',';
            oss << serialize(arr->get(i));
        }
        oss << ']';
        return oss.str();
    }
    
    std::string serializeObject(MapObject* map) {
        std::ostringstream oss;
        oss << '{';
        auto keys = map->keys();
        bool first = true;
        for (const auto& key : keys) {
            if (!first) oss << ',';
            first = false;
            oss << serializeString(key) << ':' << serialize(map->get(key));
        }
        oss << '}';
        return oss.str();
    }
};

/**
 * JSON standard library functions.
 */
class JSON {
public:
    /**
     * Parse JSON string to Astra value.
     * Usage: json_parse(json_string) -> value
     */
    static Value json_parse(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isString()) {
            return Value();
        }
        
        try {
            return JSONParser::parse(args[0].asString());
        } catch (const std::exception& e) {
            // Return none on error (could throw instead)
            return Value();
        }
    }
    
    /**
     * Serialize Astra value to JSON string.
     * Usage: json_stringify(value) -> json_string
     */
    static Value json_stringify(const std::vector<Value>& args) {
        if (args.empty()) {
            return Value(ArcPtr<StringObject>(new StringObject("null")));
        }
        
        std::string json = JSONSerializer::stringify(args[0]);
        return Value(ArcPtr<StringObject>(new StringObject(json)));
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_JSON_HPP

