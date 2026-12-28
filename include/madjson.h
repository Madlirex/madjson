#ifndef MADJSON_LIBRARY_H
#define MADJSON_LIBRARY_H

#include <memory>
#include <string_view>

#include "json_nodes.hpp"

namespace json {

/**
 * @brief Parses a JSON-formatted string into an abstract syntax tree of JSON nodes.
 *
 * @param text A view over the UTF-8 encoded JSON input text to parse.
 * @return A @c std::unique_ptr owning the root @ref JsonNode of the parsed document.
 * @throws std::runtime_error If the input contains invalid JSON syntax or unexpected tokens.
 */
[[nodiscard]] std::unique_ptr<JsonNode> parse(std::string_view text);

} // namespace json

#endif // MADJSON_LIBRARY_H
