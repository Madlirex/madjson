#pragma once

#include <memory>
#include <vector>

#include "../include/json_nodes.hpp"
#include "tokenizer.hpp"

namespace parser {

/**
 * @brief Parses a sequence of lexical tokens into a JSON abstract syntax tree.
 *
 * @param tokens The ordered list of tokens produced by the JSON tokenizer.
 * @return A @c std::unique_ptr owning the root @ref json::JsonNode of the parsed document.
 * @throws std::runtime_error If the token sequence violates JSON grammar rules or ends unexpectedly.
 */
[[nodiscard]] std::unique_ptr<json::JsonNode> parse(const std::vector<token::Token>& tokens);

} // namespace parser
