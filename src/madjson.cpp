#include "../include/madjson.h"

#include "tokenizer.hpp"
#include "parser.hpp"

namespace json
{
std::unique_ptr<JsonNode> parse(const std::string_view text)
{
    const std::vector<token::Token> tokens = token::tokenize(text);
    return parser::parse(tokens);
}
}
