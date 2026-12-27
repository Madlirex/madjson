#pragma once
#include <cstddef>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace json
{

struct JsonNode
{
    virtual ~JsonNode() = default;

    [[nodiscard]] virtual std::string to_string() const;
};

template <typename T>
struct JsonValue : JsonNode
{
    T value;

    explicit JsonValue(T val) : value(std::move(val)) {}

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
};

struct JsonArray : JsonNode
{
    std::vector<std::unique_ptr<JsonNode>> items;

    [[nodiscard]] const JsonNode& operator[](std::size_t index) const;

    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::string to_string() const override;
};

struct JsonObject : JsonNode
{
    std::map<std::string, std::unique_ptr<JsonNode>> fields; //find and operator[] TODO

    [[nodiscard]] const JsonNode& operator[](const std::string& key) const;

    [[nodiscard]] bool contains(const std::string& node) const;
    [[nodiscard]] const JsonNode* find(const std::string& key) const;

    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::string to_string() const override;
};

}
