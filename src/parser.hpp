#pragma once

#include <memory>
#include "../include/json_nodes.hpp"
#include "tokenizer.hpp"

namespace parser
{

[[nodiscard]] std::unique_ptr<json::JsonNode> parse(const std::vector<token::Token>& tokens);

}