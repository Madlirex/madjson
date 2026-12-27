#ifndef MADJSON_LIBRARY_H
#define MADJSON_LIBRARY_H

#include <memory>
#include <string_view>
#include "../src/json_nodes.hpp"

namespace json
{

[[nodiscard]] std::unique_ptr<JsonNode> parse(std::string_view text);

}

#endif // MADJSON_LIBRARY_H
