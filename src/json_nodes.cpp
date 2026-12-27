#include "json_nodes.hpp"

namespace json
{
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
}
