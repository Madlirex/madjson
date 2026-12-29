#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <type_traits>
#include <utility>
#include <vector>

namespace json
{
template <typename T>
struct JsonValue;
struct JsonArray;
struct JsonObject;

/**
 * @brief Identifies the underlying runtime type of JSON node.
 */
enum class NodeType
{
    Null, ///< JSON null literal
    Bool, ///< JSON boolean (true or false)
    Number, ///< JSON numeric value (stored as double)
    String, ///< JSON UTF-8 string
    Array, ///< Ordered list of JSON nodes
    Object ///< Key-value map of string keys to JSON nodes
};

/**
 * @brief Abstract base class representing any node in a JSON document tree.
 */
struct JsonNode
{
    friend struct JsonArray;
    friend struct JsonObject;

    NodeType type; ///< The concrete type of this JSON node.

    /**
     * @brief Constructs a JSON node with a specific runtime type tag.
     * @param node_type The type tag corresponding to the derived node class.
     */
    explicit JsonNode(const NodeType node_type) : type(node_type) {}

    virtual ~JsonNode() = default;

    /**
     * @brief Serializes the node and its children into a JSON-formatted string.
     * @return A valid JSON string representation of this node.
     */
    [[nodiscard]] virtual std::string to_string() const = 0;

    /**
     * @brief Safely extracts the underlying primitive value from a scalar node.
     *
     * Supported template types are @c std::nullptr_t, @c bool, @c double, and @c std::string.
     *
     * @tparam T The expected C++ value type.
     * @return A copy of the stored value.
     * @throws std::bad_cast If the node's runtime @ref type does not match @p T.
     */
    template <typename T>
    [[nodiscard]] T as_value() const
    {
        if constexpr (std::is_same_v<T, std::nullptr_t>) { if (type != NodeType::Null) throw std::bad_cast(); }
        else if constexpr (std::is_same_v<T, bool>) { if (type != NodeType::Bool) throw std::bad_cast(); }
        else if constexpr (std::is_same_v<T, double>) { if (type != NodeType::Number) throw std::bad_cast(); }
        else if constexpr (std::is_same_v<T, std::string>) { if (type != NodeType::String) throw std::bad_cast(); }
        else { static_assert(sizeof(T) == 0, "Unsupported JSON value type"); }
        return static_cast<const JsonValue<T>&>(*this).get();
    }

    /**
     * @brief Casts this node to a @ref JsonArray.
     *
     * @return A constant reference to the underlying @ref JsonArray.
     * @throws std::bad_cast If the node's runtime @ref type is not @ref NodeType::Array.
     */
    [[nodiscard]] const JsonArray& as_array() const;

    /**
     * @brief Casts this node to a @ref JsonObject.
     *
     * @return A constant reference to the underlying @ref JsonObject.
     * @throws std::bad_cast If the node's runtime @ref type is not @ref NodeType::Object.
     */
    [[nodiscard]] const JsonObject& as_object() const;

    /**
     * @brief Serializes the node and its children into a pretty-printed JSON string.
     * @param indent Number of spaces used per indentation level.
     * @return A formatted, multi-line JSON string representation of this node.
     */
    [[nodiscard]] virtual std::string to_string(const int indent) const { return to_string_indented(indent, 0); }

protected:
    /**
     * @brief Recursive helper for pretty-printing at a given nesting depth.
     * @param indent Number of spaces per indentation level.
     * @param depth Current nesting depth (0 for the root node).
     * @return Formatted JSON string at the specified depth.
     */
    [[nodiscard]] virtual std::string to_string_indented(int indent, int depth) const = 0;
};

/**
 * @brief Concrete JSON node storing a scalar primitive value.
 *
 * @tparam T The scalar type (@c std::nullptr_t, @c bool, @c double, or @c std::string).
 */
template <typename T>
struct JsonValue : JsonNode
{
    T value; ///< The stored primitive value.

    /**
     * @brief Constructs a scalar JSON node and automatically deduces its @ref NodeType.
     * @param val The value to store in this node.
     */
    explicit JsonValue(T val) : JsonNode(deduce_type()), value(std::move(val)) {}

    /**
     * @brief Checks at compile time whether this specialization represents a JSON null.
     * @return @c true if @p T is @c std::nullptr_t; @c false otherwise.
     */
    [[nodiscard]] bool is_null() const { return std::is_same_v<T, std::nullptr_t>; }

    /**
     * @brief Retrieves the stored value.
     * @return A copy of @ref value.
     */
    [[nodiscard]] T get() const { return value; }

    /**
     * @brief Serializes the scalar value into its JSON string representation.
     * @return Formatted JSON literal (e.g., @c "null", @c "true", @c "\"text\"", or numeric string).
     */
    [[nodiscard]] std::string to_string() const override
    {
        if constexpr (std::is_same_v<T, std::nullptr_t>) { return "null"; }
        else if constexpr (std::is_same_v<T, bool>) { return value ? "true" : "false"; }
        else if constexpr (std::is_same_v<T, std::string>) { return "\"" + value + "\""; }
        else { return std::to_string(value); }
    }

    /**
     * @brief Serializes the scalar value into its JSON string representation.
     *
     * Delegates to @ref to_string_indented, ignoring indentation for primitive values.
     *
     * @param indent Number of spaces per indentation level (unused for scalar values).
     * @return Formatted JSON literal (e.g., @c "null", @c "true", @c "\"text\"", or numeric string).
     */
    [[nodiscard]] std::string to_string(const int indent) const override { return to_string_indented(indent, 0); }

protected:
    [[nodiscard]] std::string to_string_indented(int indent, int depth) const override { return to_string(); }

private:
    /**
     * @brief Maps the C++ template type @p T to its corresponding @ref NodeType enum.
     * @return The matching @ref NodeType.
     * @throws std::runtime_error If @p T is not a supported JSON scalar type.
     */
    static constexpr NodeType deduce_type()
    {
        if constexpr (std::is_same_v<T, std::nullptr_t>) return NodeType::Null;
        else if constexpr (std::is_same_v<T, bool>) return NodeType::Bool;
        else if constexpr (std::is_same_v<T, double>) return NodeType::Number;
        else if constexpr (std::is_same_v<T, std::string>) return NodeType::String;
        throw std::runtime_error("Unsupported node value type");
    }
};

/**
 * @brief JSON node representing an ordered array of heterogeneous JSON elements.
 */
struct JsonArray : JsonNode
{
    std::vector<std::unique_ptr<JsonNode>> items; ///< Owned elements of the array.

    /**
     * @brief Constructs an empty JSON array node.
     */
    JsonArray() : JsonNode(NodeType::Array) {}

    /**
     * @brief Accesses the element at the specified zero-based index.
     * @param index Zero-based position in the array.
     * @return A constant reference to the child @ref JsonNode.
     */
    [[nodiscard]] const JsonNode& operator[](std::size_t index) const;

    /**
     * @brief Returns the number of elements in the array.
     * @return Element count.
     */
    [[nodiscard]] std::size_t size() const;

    /**
     * @brief Serializes the array and all its elements into a JSON array string (e.g., @c "[...]").
     * @return JSON-formatted array string.
     */
    [[nodiscard]] std::string to_string() const override;

    /**
     * @brief Serializes the array and its elements into a pretty-printed JSON array string.
     *
     * Delegates to @ref to_string_indented starting at root depth @c 0.
     *
     * @param indent Number of spaces used per indentation level.
     * @return Formatted, multi-line JSON array string (e.g., @c "[\n  ...\n]").
     */
    [[nodiscard]] std::string to_string(const int indent) const override { return to_string_indented(indent, 0); }

protected:
    [[nodiscard]] std::string to_string_indented(int indent, int depth) const override;
};

/**
 * @brief JSON node representing an associative map of string keys to JSON nodes.
 */
struct JsonObject : JsonNode
{
    std::map<std::string, std::unique_ptr<JsonNode>> fields; ///< Owned key-value entries.

    /**
     * @brief Constructs an empty JSON object node.
     */
    JsonObject() : JsonNode(NodeType::Object) {}

    /**
     * @brief Accesses the child node associated with the given key.
     * @param key The property name to look up.
     * @return A constant reference to the corresponding @ref JsonNode.
     */
    [[nodiscard]] const JsonNode& operator[](const std::string& key) const;

    /**
     * @brief Checks whether a property with the given key exists in the object.
     * @param key The property name to search for.
     * @return @c true if the key is present; @c false otherwise.
     */
    [[nodiscard]] bool contains(const std::string& key) const;

    /**
     * @brief Searches for a property by key without throwing if missing.
     * @param key The property name to search for.
     * @return Pointer to the child @ref JsonNode if found, or @c nullptr if not present.
     */
    [[nodiscard]] const JsonNode* find(const std::string& key) const;

    /**
     * @brief Returns the number of key-value pairs in the object.
     * @return Entry count.
     */
    [[nodiscard]] std::size_t size() const;

    /**
     * @brief Serializes the object and its key-value pairs into a JSON object string (e.g., @c "{...}").
     * @return JSON-formatted object string.
     */
    [[nodiscard]] std::string to_string() const override;

    /**
     * @brief Serializes the object and its key-value pairs into a pretty-printed JSON object string.
     *
     * Delegates to @ref to_string_indented starting at root depth @c 0.
     *
     * @param indent Number of spaces used per indentation level.
     * @return Formatted, multi-line JSON object string (e.g., @c "{\n  ...\n}").
     */
    [[nodiscard]] std::string to_string(const int indent) const override { return to_string_indented(indent, 0); }

protected:
    [[nodiscard]] std::string to_string_indented(int indent, int depth) const override;
};
} // namespace json
