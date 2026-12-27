#pragma once
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace json
{

template <typename T>
struct JsonValue;

enum class NodeType
{
    Null,
    Bool,
    Number,
    String,
    Array,
    Object
};

struct JsonNode
{
    NodeType type;

    explicit JsonNode(const NodeType node_type) : type(node_type) {}
    virtual ~JsonNode() = default;

    [[nodiscard]] virtual std::string to_string() const = 0;

    template <typename T>
    [[nodiscard]] T as_value() const
    {
        if constexpr (std::is_same_v<T, std::nullptr_t>)
        {
            if (type != NodeType::Null) throw std::bad_cast();
        }
        else if constexpr (std::is_same_v<T, bool>)
        {
            if (type != NodeType::Bool) throw std::bad_cast();
        }
        else if constexpr (std::is_same_v<T, double>)
        {
            if (type != NodeType::Number) throw std::bad_cast();
        }
        else if constexpr (std::is_same_v<T, std::string>)
        {
            if (type != NodeType::String) throw std::bad_cast();
        }
        else
        {
            static_assert(sizeof(T) == 0, "Unsupported JSON value type");
        }

        return static_cast<const JsonValue<T>&>(*this).get();
    }
};

template <typename T>
struct JsonValue : JsonNode
{
    T value;

    explicit JsonValue(T val) : JsonNode(deduce_type()), value(std::move(val)) {}

    [[nodiscard]] bool is_null() const { return std::is_same_v<T, std::nullptr_t>; }

    [[nodiscard]] T get() const { return value; }

    [[nodiscard]] std::string to_string() const override
    {
        if constexpr (std::is_same_v<T, std::nullptr_t>)
        {
            return "null";
        }
        else if constexpr (std::is_same_v<T, bool>)
        {
            return value ? "true" : "false";
        }
        else if constexpr (std::is_same_v<T, std::string>)
        {
            return "\"" + value + "\"";
        }
        else
        {
            return std::to_string(value);
        }
    }

private:

    static constexpr NodeType deduce_type()
    {
        if constexpr (std::is_same_v<T, std::nullptr_t>) return NodeType::Null;
        else if constexpr (std::is_same_v<T, bool>) return NodeType::Bool;
        else if constexpr (std::is_same_v<T, double>) return NodeType::Number;
        else if constexpr (std::is_same_v<T, std::string>) return NodeType::String;
        throw std::runtime_error("Unsupported node value type");
    }
};

struct JsonArray : JsonNode
{
    std::vector<std::unique_ptr<JsonNode>> items;

    JsonArray() : JsonNode(NodeType::Array) {}

    [[nodiscard]] const JsonNode& operator[](std::size_t index) const;

    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::string to_string() const override;
};

struct JsonObject : JsonNode
{
    std::map<std::string, std::unique_ptr<JsonNode>> fields;

    JsonObject() : JsonNode(NodeType::Object) {}

    [[nodiscard]] const JsonNode& operator[](const std::string& key) const;

    [[nodiscard]] bool contains(const std::string& key) const;
    [[nodiscard]] const JsonNode* find(const std::string& key) const;

    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::string to_string() const override;
};

}
