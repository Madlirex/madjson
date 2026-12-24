#include "../include/tokenizer.hpp"

#include <string>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>
#include <cctype>

namespace
{

std::map<char, TOKEN::TokenType> charTokenTypes = {
    {'{', TOKEN::TokenType::LeftBrace},
    {'}', TOKEN::TokenType::RightBrace},
    {'[', TOKEN::TokenType::LeftBracket},
    {']', TOKEN::TokenType::RightBracket},
    {',', TOKEN::TokenType::Comma},
    {':', TOKEN::TokenType::Colon}
};

std::map<std::string, TOKEN::TokenType> literalTokenTypes = {
    {"true", TOKEN::TokenType::True},
    {"false", TOKEN::TokenType::False},
    {"null", TOKEN::TokenType::Null}
};

std::map<char, char> escapeChars = {
    {'r', '\r'},
    {'n', '\n'},
    {'\\', '\\'},
    {'t', '\t'},
    {'"', '\"'},
    {'b', '\b'},
    {'/', '/'},
    {'f', '\f'}
};

constexpr char whitespaces[] {' ', '\n', '\r', '\t'};
bool is_whitespace(const char character)
{
    for (const char c : whitespaces) // NOLINT(*-use-anyofallof)
    {
        if (c == character) return true;
    }
    return false;
}

TOKEN::Token tokenize_word(const std::string_view text, int& i, int& x, const int y)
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

    if (!literalTokenTypes.contains(word))
    {
        throw std::runtime_error("Invalid literal '" + word + "' at " + std::to_string(y) + ":" + std::to_string(x));
    }

    return {literalTokenTypes.at(word), word, y, start_x};
}

TOKEN::Token tokenize_num(const std::string_view text, int& i, int& x, const int y)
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
        throw std::runtime_error("Invalid number at " + std::to_string(y) + ":" + std::to_string(x));
    }

    if (text[i] == '0')
    {
        num.push_back(text[i++]);
        ++x;

        if (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i])))
        {
            throw std::runtime_error("Leading zeros are not allowed at " + std::to_string(y) + ":" + std::to_string(x));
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
            throw std::runtime_error("Expected digit after '.' at " + std::to_string(y) + ":" + std::to_string(x));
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
            throw std::runtime_error("Missing exponent digit at " + std::to_string(y) + ":" + std::to_string(x));
        }

        while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i])))
        {
            num.push_back(text[i++]);
            ++x;
        }
    }

    --x;
    --i;
    return {TOKEN::TokenType::Number, num, y, start_x};
}

}

namespace TOKEN
{

std::string Token::to_string() const
{
    std::string result;
    if (!value.empty())
    {
        result = "\"" + value + "\"";
    }

    result += " at " + std::to_string(line) + ":" + std::to_string(col) + " ";
    return result;
}

Token::Token(const TokenType tokenType, std::string  val, const int y, const int x)
    : value(std::move(val)), line(y), col(x), type(tokenType) {}

std::vector<Token> tokenize(const std::string_view text)
{
    std::vector<Token> result;

    std::string literal;
    int start_x {0};
    int x {0};
    int y {0};
    bool is_string {false};
    bool escape_seq {false};

    for (int i{0}; i < text.size(); i++)
    {
        if (is_string)
        {
            if (static_cast<unsigned char>(text[i]) < 0x20)
            {
                throw std::runtime_error("Unescaped control character in string at " + std::to_string(y) + ":" + std::to_string(x));
            }
            if (text[i] == '"' and !escape_seq)
            {
                is_string = false;
                result.emplace_back(TokenType::String, literal, y, start_x);
            }
            else if (escape_seq)
            {
                if (!escapeChars.contains(text[i]))
                {
                    throw std::runtime_error("Invalid escape sequence \\" + std::string(1, text[i]) + " at " +
                        std::to_string(y) + ":" + std::to_string(x));
                }
                literal.push_back(escapeChars[text[i]]);
                escape_seq = false;
            }
            else if (text[i] == '\\')
            {
                escape_seq = true;
            }
            else
            {
                literal.push_back(text[i]);
            }
        }

        else if (text[i] == '"')
        {
            is_string = true;
            literal = "";
            start_x = x;
        }

        else if (charTokenTypes.contains(text[i]))
        {
            result.emplace_back(charTokenTypes[text[i]], std::string(1, text[i]), y, x);
        }

        else if (is_whitespace(text[i]))
        {
            if (text[i] == '\n')
            {
                ++y;
                x = -1;
            }
        }

        else if (std::isalpha(static_cast<unsigned char>(text[i])))
        {
            result.push_back(tokenize_word(text, i, x, y));
        }

        else if (std::isdigit(static_cast<unsigned char>(text[i])) || text[i] == '-')
        {
            result.push_back(tokenize_num(text, i, x, y));
        }

        else
        {
            throw std::runtime_error("Unexpected character '" + std::string(1, text[i]) + "' at " + std::to_string(y) + ':' + std::to_string(x));
        }
        ++x;
    }

    if (is_string)
    {
        throw std::runtime_error("Unterminated string at " + std::to_string(y) + ':' + std::to_string(x));
    }

    result.emplace_back(TokenType::EndOfFile, "", y, x);

    return result;
}
}
