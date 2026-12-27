#include "parser.hpp"

namespace
{
[[nodiscard]] std::runtime_error end_of_input_error()
{
    return std::runtime_error("[MADJSON/PARSER] Unexpected end of input");
}

[[nodiscard]] std::runtime_error unexpected_token_error(const token::Token& value)
{
    return std::runtime_error("[MADJSON/PARSER] Unexpected token '" + value.value + "' at " +
        std::to_string(value.line) + ":" + std::to_string(value.col));
}

std::unique_ptr<json::JsonNode> parse_primitive(const std::vector<token::Token>& tokens, std::size_t& pos)
{
    if (pos >= tokens.size())
        throw end_of_input_error();

    const token::Token& tok = tokens[pos];
    ++pos;

    switch (tok.type)
    {
    case token::TokenType::String:
        return std::make_unique<json::JsonValue<std::string>>(tok.value);
    case token::TokenType::Null:
        return std::make_unique<json::JsonValue<std::nullptr_t>>(nullptr);
    case token::TokenType::Number:
        return std::make_unique<json::JsonValue<double>>(std::stod(tok.value));
    case token::TokenType::True:
        return std::make_unique<json::JsonValue<bool>>(true);
    case token::TokenType::False:
        return std::make_unique<json::JsonValue<bool>>(false);

    default:
        throw unexpected_token_error(tok);
    }
}

std::unique_ptr<json::JsonNode> parse_value(const std::vector<token::Token>& tokens, std::size_t& pos);

std::unique_ptr<json::JsonObject> parse_object(const std::vector<token::Token>& tokens, std::size_t& pos)
{
    if (pos >= tokens.size())
        throw end_of_input_error();

    ++pos;
    auto obj = std::make_unique<json::JsonObject>();

    while (pos < tokens.size() && tokens[pos].type != token::TokenType::RightBrace)
    {
        if (tokens[pos].type != token::TokenType::String)
            throw unexpected_token_error(tokens[pos]);

        std::string key = tokens[pos].value;

        if (++pos >= tokens.size()) throw end_of_input_error();
        if (tokens[pos].type != token::TokenType::Colon)
            throw unexpected_token_error(tokens[pos]);

        if (++pos >= tokens.size()) throw end_of_input_error();

        auto value = parse_value(tokens, pos);
        obj->fields.emplace(std::move(key), std::move(value));

        if (pos >= tokens.size()) throw end_of_input_error();

        if (tokens[pos].type == token::TokenType::Comma)
        {
            ++pos;
            if (pos < tokens.size() && tokens[pos].type == token::TokenType::RightBrace)
                throw unexpected_token_error(tokens[pos]);
        }
        else if (tokens[pos].type != token::TokenType::RightBrace)
            throw unexpected_token_error(tokens[pos]);
    }

    if (pos >= tokens.size() || tokens[pos].type != token::TokenType::RightBrace)
        throw end_of_input_error();
    ++pos;

    return obj;
}

std::unique_ptr<json::JsonArray> parse_array(const std::vector<token::Token>& tokens, std::size_t& pos)
{
    if (pos >= tokens.size())
        throw end_of_input_error();

    ++pos;
    auto arr = std::make_unique<json::JsonArray>();

    while (pos < tokens.size() && tokens[pos].type != token::TokenType::RightBracket)
    {
        arr->items.emplace_back(parse_value(tokens, pos));

        if (pos >= tokens.size()) throw end_of_input_error();

        if (tokens[pos].type == token::TokenType::Comma)
        {
            ++pos;
            if (pos < tokens.size() && tokens[pos].type == token::TokenType::RightBracket)
                throw unexpected_token_error(tokens[pos]);
        }
        else if (tokens[pos].type != token::TokenType::RightBracket)
            throw unexpected_token_error(tokens[pos]);
    }

    if (pos >= tokens.size() || tokens[pos].type != token::TokenType::RightBracket)
        throw end_of_input_error();
    ++pos;

    return arr;
}

std::unique_ptr<json::JsonNode> parse_value(const std::vector<token::Token>& tokens, std::size_t& pos)
{
    if (pos >= tokens.size() || tokens[pos].type == token::TokenType::EndOfFile)
        throw end_of_input_error();

    if (tokens[pos].type == token::TokenType::LeftBracket)
    {
        return parse_array(tokens, pos);
    }
    if (tokens[pos].type == token::TokenType::LeftBrace)
    {
        return parse_object(tokens, pos);
    }

    return parse_primitive(tokens, pos);
}
}

namespace parser
{
std::unique_ptr<json::JsonNode> parse(const std::vector<token::Token>& tokens)
{
    std::size_t pos {0};

    auto root = parse_value(tokens, pos);

    if (pos >= tokens.size() || tokens[pos].type != token::TokenType::EndOfFile)
        throw unexpected_token_error(tokens[pos]);

    return root;
}
}
