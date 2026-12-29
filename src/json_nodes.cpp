#include "../include/json_nodes.hpp"

namespace json
{
const JsonArray& JsonNode::as_array() const
{
    if (type != NodeType::Array) throw std::bad_cast();
    return static_cast<const JsonArray&>(*this); // NOLINT(*-pro-type-static-cast-downcast)
}

const JsonObject& JsonNode::as_object() const
{
    if (type != NodeType::Object) throw std::bad_cast();
    return static_cast<const JsonObject&>(*this); // NOLINT(*-pro-type-static-cast-downcast)
}

const JsonNode& JsonArray::operator[](const std::size_t index) const
{
    return *items.at(index);
}

std::size_t JsonArray::size() const
{
    return items.size();
}

std::string JsonArray::to_string() const
{
    std::string res = "[";
    for (size_t i {0}; i < items.size(); ++i)
    {
        if (items[i])
        {
            res += items[i]->to_string();
        }

        if (i + 1 < items.size())
        {
            res += ',';
        }
    }
    res += ']';
    return res;
}

std::string JsonArray::to_string(int indent, int depth = 0) const
{
    std::string res = "[";
    res += '\n';
    for (size_t i {0}; i < items.size(); ++i)
    {
        if (items[i])
        {
            res += std::string(indent, ' ');
            res += items[i]->to_string(indent);
        }

        if (i + 1 < items.size())
        {
            res += ',';
        }
        res += '\n';
    }
    res += ']';
    return res;
}

const JsonNode& JsonObject::operator[](const std::string& key) const
{
    return *fields.at(key);
}

std::size_t JsonObject::size() const
{
    return fields.size();
}

bool JsonObject::contains(const std::string& key) const
{
    return fields.contains(key);
}

const JsonNode* JsonObject::find(const std::string& key) const
{
    const auto it = fields.find(key);
    return it != fields.end() ? it->second.get() : nullptr;
}

std::string JsonObject::to_string() const
{
    std::string res = "{";
    bool first = true;

    for (const auto& [key, val] : fields)
    {
        if (!first)
        {
            res += ',';
        }

        first = false;

        res += "\"" + key + "\": ";
        res += val ? val->to_string() : "null";
    }

    res += '}';
    return res;
}
}
