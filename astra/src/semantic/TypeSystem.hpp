/**
 * TypeSystem.hpp - Type system for Astra
 * 
 * Supports gradual typing with inference using std::optional
 * for unknown or unresolved types. Includes generic type support.
 */

#ifndef ASTRA_TYPE_SYSTEM_HPP
#define ASTRA_TYPE_SYSTEM_HPP

#include <string>
#include <vector>
#include <optional>
#include <memory>
#include <unordered_map>

namespace astra {

/**
 * Primitive type enumeration.
 */
enum class PrimitiveType {
    Int,
    Float,
    Bool,
    String,
    None,       // void/none type
    Dynamic     // Dynamic/any type for gradual typing fallback
};

/**
 * Type kind enumeration for distinguishing different type forms.
 */
enum class TypeKind {
    Primitive,
    Function,
    Generic,        // A generic type parameter (e.g., T)
    Instantiated,   // A generic type with arguments (e.g., Array<int>)
    Struct,
    Class,
    Trait
};

/**
 * Type representation with support for generics.
 * 
 * Examples:
 * - Primitive: int, float, bool, string
 * - Function: (int, int) -> int
 * - Generic parameter: T, U
 * - Instantiated generic: Array<int>, Map<string, int>
 * - User-defined: Point, Person
 */
struct Type {
    TypeKind kind;
    PrimitiveType primitive;         // For primitive types
    std::string name;                // Type name (for user-defined, generic params)
    std::string signature;           // For function types: "(int, int) -> int"
    std::vector<Type> typeArgs;      // Generic type arguments
    
    // Default constructor - creates dynamic type
    Type() 
        : kind(TypeKind::Primitive)
        , primitive(PrimitiveType::Dynamic)
        , name("dynamic") {}
    
    // Primitive type constructor
    explicit Type(PrimitiveType p) 
        : kind(TypeKind::Primitive)
        , primitive(p) {
        switch (p) {
            case PrimitiveType::Int: name = "int"; break;
            case PrimitiveType::Float: name = "float"; break;
            case PrimitiveType::Bool: name = "bool"; break;
            case PrimitiveType::String: name = "string"; break;
            case PrimitiveType::None: name = "none"; break;
            case PrimitiveType::Dynamic: name = "dynamic"; break;
        }
    }
    
    // Function type constructor
    Type(const std::string& funcSig) 
        : kind(TypeKind::Function)
        , primitive(PrimitiveType::Dynamic)
        , signature(funcSig) {}
    
    // Generic type parameter constructor
    static Type generic(const std::string& paramName) {
        Type t;
        t.kind = TypeKind::Generic;
        t.name = paramName;
        return t;
    }
    
    // Instantiated generic type constructor
    static Type instantiated(const std::string& baseName, std::vector<Type> args) {
        Type t;
        t.kind = TypeKind::Instantiated;
        t.name = baseName;
        t.typeArgs = std::move(args);
        return t;
    }
    
    // User-defined type constructor (struct, class, trait)
    static Type userDefined(const std::string& typeName, TypeKind k = TypeKind::Struct) {
        Type t;
        t.kind = k;
        t.name = typeName;
        return t;
    }
    
    bool isDynamic() const { return kind == TypeKind::Primitive && primitive == PrimitiveType::Dynamic; }
    bool isNumeric() const { 
        return kind == TypeKind::Primitive && 
               (primitive == PrimitiveType::Int || primitive == PrimitiveType::Float); 
    }
    bool isFunction() const { return kind == TypeKind::Function; }
    bool isGeneric() const { return kind == TypeKind::Generic; }
    bool isInstantiated() const { return kind == TypeKind::Instantiated; }
    
    bool operator==(const Type& other) const {
        if (kind != other.kind) return false;
        if (kind == TypeKind::Primitive) return primitive == other.primitive;
        if (kind == TypeKind::Function) return signature == other.signature;
        if (kind == TypeKind::Generic) return name == other.name;
        if (kind == TypeKind::Instantiated) {
            if (name != other.name) return false;
            if (typeArgs.size() != other.typeArgs.size()) return false;
            for (size_t i = 0; i < typeArgs.size(); ++i) {
                if (!(typeArgs[i] == other.typeArgs[i])) return false;
            }
            return true;
        }
        return name == other.name;
    }
    
    bool operator!=(const Type& other) const {
        return !(*this == other);
    }

    /**
     * Get string representation of type.
     */
    std::string toString() const {
        if (kind == TypeKind::Primitive) {
            return name;
        }
        if (kind == TypeKind::Function) {
            return signature;
        }
        if (kind == TypeKind::Generic) {
            return name;
        }
        if (kind == TypeKind::Instantiated) {
            std::string result = name + "<";
            bool first = true;
            for (const auto& arg : typeArgs) {
                if (!first) result += ", ";
                result += arg.toString();
                first = false;
            }
            result += ">";
            return result;
        }
        return name;
    }
};

/**
 * Optional type - represents a type that may or may not be known.
 * std::nullopt means the type is unknown and needs to be inferred.
 */
using OptionalType = std::optional<Type>;

/**
 * Generic type constraint for compile-time type checking.
 * 
 * Examples:
 * - T: Comparable - T must implement Comparable trait
 * - T: Numeric - T must be a numeric type
 */
struct TypeConstraint {
    std::string typeParam;       // The type parameter name (e.g., "T")
    std::string constraintName;  // The constraint (trait/bound) name
    
    TypeConstraint(std::string param, std::string constraint)
        : typeParam(std::move(param))
        , constraintName(std::move(constraint)) {}
};

/**
 * Generic type environment for substituting type parameters.
 */
class GenericTypeEnv {
public:
    void bind(const std::string& param, const Type& type) {
        bindings_[param] = type;
    }
    
    std::optional<Type> lookup(const std::string& param) const {
        auto it = bindings_.find(param);
        if (it != bindings_.end()) {
            return it->second;
        }
        return std::nullopt;
    }
    
    bool hasBinding(const std::string& param) const {
        return bindings_.find(param) != bindings_.end();
    }
    
    /**
     * Substitute type parameters in a type.
     */
    Type substitute(const Type& type) const {
        if (type.isGeneric()) {
            auto bound = lookup(type.name);
            if (bound) return *bound;
            return type;  // Unbound parameter stays as-is
        }
        if (type.isInstantiated()) {
            std::vector<Type> substitutedArgs;
            for (const auto& arg : type.typeArgs) {
                substitutedArgs.push_back(substitute(arg));
            }
            return Type::instantiated(type.name, substitutedArgs);
        }
        return type;
    }
    
    void clear() { bindings_.clear(); }
    
private:
    std::unordered_map<std::string, Type> bindings_;
};

/**
 * Type utilities.
 */
class TypeUtils {
public:
    static Type makeInt() { return Type(PrimitiveType::Int); }
    static Type makeFloat() { return Type(PrimitiveType::Float); }
    static Type makeBool() { return Type(PrimitiveType::Bool); }
    static Type makeString() { return Type(PrimitiveType::String); }
    static Type makeNone() { return Type(PrimitiveType::None); }
    static Type makeDynamic() { return Type(PrimitiveType::Dynamic); }
    
    static bool isPrimitiveOf(const Type& type, PrimitiveType prim) {
        return type.kind == TypeKind::Primitive && type.primitive == prim;
    }
    
    static bool isNumeric(const Type& type) {
        return type.isNumeric();
    }
    
    static bool isDynamic(const Type& type) {
        return type.isDynamic();
    }

    static bool isNone(const Type& type) {
        return isPrimitiveOf(type, PrimitiveType::None);
    }

    static bool isSame(const Type& a, const Type& b) {
        return a == b;
    }

    static bool isArray(const Type& type) {
        return type.isInstantiated() && type.name == "Array";
    }

    static bool isMap(const Type& type) {
        return type.isInstantiated() && type.name == "Map";
    }

    static Type arrayType(const Type& elemType) {
        return Type::instantiated("Array", {elemType});
    }

    static Type mapType(const Type& keyType, const Type& valueType) {
        return Type::instantiated("Map", {keyType, valueType});
    }

    static Type elementType(const Type& arrayType) {
        if (arrayType.isInstantiated() && arrayType.name == "Array" &&
            !arrayType.typeArgs.empty()) {
            return arrayType.typeArgs[0];
        }
        return makeDynamic();
    }

    static Type valueType(const Type& mapType) {
        if (mapType.isInstantiated() && mapType.name == "Map" &&
            mapType.typeArgs.size() >= 2) {
            return mapType.typeArgs[1];
        }
        return makeDynamic();
    }

    /**
     * Check if a type can be assigned to another type.
     * Handles generic type unification.
     */
    static bool isAssignable(const Type& from, const Type& to, GenericTypeEnv* env = nullptr) {
        // Dynamic types are compatible with everything
        if (isDynamic(from) || isDynamic(to)) return true;
        
        // Exact match
        if (from == to) return true;
        
        // Generic parameter on target side - try to bind
        if (to.isGeneric() && env) {
            auto existing = env->lookup(to.name);
            if (existing) {
                // Already bound - check compatibility
                return isAssignable(from, *existing);
            }
            // Bind the type parameter
            env->bind(to.name, from);
            return true;
        }
        
        // Generic parameter on source side - substitute
        if (from.isGeneric() && env) {
            auto bound = env->lookup(from.name);
            if (bound) {
                return isAssignable(*bound, to);
            }
            // Unbound parameter - can match anything
            return true;
        }
        
        // Int can be promoted to float
        if (isPrimitiveOf(from, PrimitiveType::Int) && 
            isPrimitiveOf(to, PrimitiveType::Float)) {
            return true;
        }
        
        // Instantiated generics must match base type and arguments
        if (from.isInstantiated() && to.isInstantiated()) {
            if (from.name != to.name) return false;
            if (from.typeArgs.size() != to.typeArgs.size()) return false;
            for (size_t i = 0; i < from.typeArgs.size(); ++i) {
                if (!isAssignable(from.typeArgs[i], to.typeArgs[i], env)) {
                    return false;
                }
            }
            return true;
        }
        
        return false;
    }
    
    static std::string typeToString(const Type& type) {
        if (type.isFunction()) return type.signature;
        if (type.isGeneric()) return type.name;
        if (type.isInstantiated()) {
            std::string result = type.name + "<";
            bool first = true;
            for (const auto& arg : type.typeArgs) {
                if (!first) result += ", ";
                result += typeToString(arg);
                first = false;
            }
            result += ">";
            return result;
        }
        if (type.kind == TypeKind::Struct || 
            type.kind == TypeKind::Class || 
            type.kind == TypeKind::Trait) {
            return type.name;
        }
        switch (type.primitive) {
            case PrimitiveType::Int: return "int";
            case PrimitiveType::Float: return "float";
            case PrimitiveType::Bool: return "bool";
            case PrimitiveType::String: return "string";
            case PrimitiveType::None: return "none";
            case PrimitiveType::Dynamic: return "dynamic";
        }
        return "unknown";
    }
    
    static OptionalType parseType(const std::string& name) {
        if (name == "int") return makeInt();
        if (name == "float") return makeFloat();
        if (name == "bool") return makeBool();
        if (name == "string") return makeString();
        if (name == "none") return makeNone();
        if (name == "dynamic") return makeDynamic();
        // Generic type parameters are detected by convention:
        // Single uppercase letters T, U, V, etc. are treated as type parameters
        // This is a common convention in many languages (Rust, TypeScript, etc.)
        // For explicit generic types, use Type::generic() directly
        if (name.length() == 1 && name[0] >= 'A' && name[0] <= 'Z') {
            return Type::generic(name);
        }
        // Otherwise, treat as user-defined type (struct, class, trait)
        return Type::userDefined(name);
    }
    
    /**
     * Infer type arguments from a call to a generic function.
     */
    static std::optional<GenericTypeEnv> inferTypeArgs(
        const std::vector<std::string>& typeParams,
        const std::vector<Type>& paramTypes,
        const std::vector<Type>& argTypes) 
    {
        if (paramTypes.size() != argTypes.size()) {
            return std::nullopt;
        }
        
        GenericTypeEnv env;
        
        for (size_t i = 0; i < paramTypes.size(); ++i) {
            if (!isAssignable(argTypes[i], paramTypes[i], &env)) {
                return std::nullopt;
            }
        }
        
        // Verify all type parameters were bound
        for (const auto& param : typeParams) {
            if (!env.hasBinding(param)) {
                return std::nullopt;
            }
        }
        
        return env;
    }
};

/**
 * Symbol table entry for type checking.
 */
struct Symbol {
    std::string name;
    OptionalType type;
    bool isMutable;
    std::vector<std::string> genericParams;  // For generic functions/types
    
    Symbol() : isMutable(false) {}
    Symbol(const std::string& n, OptionalType t, bool mut = false)
        : name(n), type(std::move(t)), isMutable(mut) {}
};

/**
 * Scoped symbol table for type checking.
 */
class SymbolTable {
public:
    SymbolTable() {
        pushScope();
    }
    
    void pushScope() {
        scopes_.emplace_back();
    }
    
    void popScope() {
        if (scopes_.size() > 1) {
            scopes_.pop_back();
        }
    }
    
    bool define(const std::string& name, const Symbol& symbol) {
        auto& current = scopes_.back();
        if (current.find(name) != current.end()) {
            return false;
        }
        current[name] = symbol;
        return true;
    }
    
    std::optional<Symbol> lookup(const std::string& name) const {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) {
                return found->second;
            }
        }
        return std::nullopt;
    }
    
    bool update(const std::string& name, const OptionalType& type) {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) {
                found->second.type = type;
                return true;
            }
        }
        return false;
    }
    
private:
    std::vector<std::unordered_map<std::string, Symbol>> scopes_;
};

} // namespace astra

#endif // ASTRA_TYPE_SYSTEM_HPP
