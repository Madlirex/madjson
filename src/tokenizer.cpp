#include "../include/tokenizer.hpp"

#include <string>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>
#include <cctype>

namespace
{
const std::map<char, token::TokenType> CHAR_TOKEN_TYPES = {
    {'{', token::TokenType::LeftBrace},
    {'}', token::TokenType::RightBrace},
    {'[', token::TokenType::LeftBracket},
    {']', token::TokenType::RightBracket},
    {',', token::TokenType::Comma},
    {':', token::TokenType::Colon}
};

const std::map<std::string, token::TokenType> LITERAL_TOKEN_TYPES = {
    {"true", token::TokenType::True},
    {"false", token::TokenType::False},
    {"null", token::TokenType::Null}
};

const std::map<char, char> ESCAPE_CHARS = {
    {'r', '\r'},
    {'n', '\n'},
    {'\\', '\\'},
    {'t', '\t'},
    {'"', '\"'},
    {'b', '\b'},
    {'/', '/'},
    {'f', '\f'}
};

constexpr char WHITESPACES[] {' ', '\n', '\r', '\t'};

bool is_whitespace(const char character)
{
    for (const char c : WHITESPACES) // NOLINT(*-use-anyofallof)
    {
        if (c == character) return true;
    }
    return false;
}

std::runtime_error tokenizer_error(const std::string& message, const int line, const int col)
{
    return std::runtime_error(
        "[MADJSON/TOKENIZER] " + message + " at " + std::to_string(line) + ":" + std::to_string(col));
}

token::Token tokenize_word(const std::string_view text, int& i, int& x, const int y)
{
    const int start_x = x;
    std::string word;

    while (i < text.size() && std::isalpha(static_cast<unsigned char>(text[i])))
    {
        word.push_back(text[i]);
        ++i;
        ++x;
    }

    --i;
    --x;

    if (!LITERAL_TOKEN_TYPES.contains(word)) { throw tokenizer_error("Invalid literal '" + word + "'", y, start_x); }

    return {LITERAL_TOKEN_TYPES.at(word), word, y, start_x};
}

token::Token tokenize_num(const std::string_view text, int& i, int& x, const int y)
{
    const int start_x = x;
    std::string num;

    if (text[i] == '-')
    {
        num.push_back(text[i++]);
        ++x;
    }

    if (i >= text.size() || !std::isdigit(static_cast<unsigned char>(text[i])))
    {
        throw tokenizer_error("Invalid number", y, x);
    }

    if (text[i] == '0')
    {
        num.push_back(text[i++]);
        ++x;

        if (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i])))
        {
            throw tokenizer_error("Leading zeros are not allowed", y, x);
        }
    }
    else
    {
        while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i])))
        {
            num.push_back(text[i++]);
            ++x;
        }
    }

    if (i < text.size() && text[i] == '.')
    {
        num.push_back(text[i++]);
        ++x;

        if (i >= text.size() || !std::isdigit(static_cast<unsigned char>(text[i])))
        {
            throw tokenizer_error("Expected digit after '.'", y, x);
        }

        while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i])))
        {
            num.push_back(text[i++]);
            ++x;
        }
    }

    if (i < text.size() && (text[i] == 'e' || text[i] == 'E'))
    {
        num.push_back(text[i++]);
        ++x;

        if (i < text.size() && (text[i] == '+' || text[i] == '-'))
        {
            num.push_back(text[i++]);
            ++x;
        }

        if (i >= text.size() || !std::isdigit(static_cast<unsigned char>(text[i])))
        {
            throw tokenizer_error("Missing exponent digit", y, x);
        }

        while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i])))
        {
            num.push_back(text[i++]);
            ++x;
        }
    }

    --x;
    --i;
    return {token::TokenType::Number, num, y, start_x};
}
}

namespace token
{
std::string Token::to_string() const
{
    std::string result;
    if (!value.empty()) { result = "\"" + value + "\""; }

    result += " at " + std::to_string(line) + ":" + std::to_string(col) + " ";
    return result;
}

Token::Token(const TokenType token_type, std::string val, const int y, const int x)
    : value(std::move(val)), line(y), col(x), type(token_type) {}

std::vector<Token> tokenize(const std::string_view text)
{
    std::vector<Token> result;

    std::string literal;
    int start_x {0};
    int x {0};
    int y {0};
    bool is_string {false};
    bool escape_seq {false};

    for (int i {0}; i < text.size(); i++)
    {
        if (is_string)
        {
            if (static_cast<unsigned char>(text[i]) < 0x20)
            {
                throw tokenizer_error("Unescaped control character in string", y, x);
            }
            if (text[i] == '"' and !escape_seq)
            {
                is_string = false;
                result.emplace_back(TokenType::String, literal, y, start_x);
            }
            else if (escape_seq)
            {
                if (!ESCAPE_CHARS.contains(text[i]))
                {
                    throw tokenizer_error("Invalid escape sequence \\" + std::string(1, text[i]), y, x);
                }
                literal.push_back(ESCAPE_CHARS.at(text[i]));
                escape_seq = false;
            }
            else if (text[i] == '\\') { escape_seq = true; }
            else { literal.push_back(text[i]); }
        }

        else if (text[i] == '"')
        {
            is_string = true;
            literal = "";
            start_x = x;
        }

        else if (CHAR_TOKEN_TYPES.contains(text[i]))
        {
            result.emplace_back(CHAR_TOKEN_TYPES.at(text[i]), std::string(1, text[i]), y, x);
        }

        else if (is_whitespace(text[i]))
        {
            if (text[i] == '\n')
            {
                ++y;
                x = -1;
            }
        }

        else if (std::isalpha(static_cast<unsigned char>(text[i]))) { result.push_back(tokenize_word(text, i, x, y)); }

        else if (std::isdigit(static_cast<unsigned char>(text[i])) || text[i] == '-')
        {
            result.push_back(tokenize_num(text, i, x, y));
        }

        else { throw tokenizer_error("Unexpected character '" + std::string(1, text[i]) + "'", y, x); }
        ++x;
    }

    if (is_string) { throw tokenizer_error("Unterminated string", y, x); }

    result.emplace_back(TokenType::EndOfFile, "", y, x);

    return result;
}
}
