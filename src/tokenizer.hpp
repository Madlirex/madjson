#pragma once
#include <string>
#include <vector>

namespace TOKEN
{
enum class TokenType
{
    LeftBrace,
    RightBrace,
    LeftBracket,
    RightBracket,
    Colon,
    Comma,
    String,
    Number,
    True,
    False,
    Null,
    EndOfFile
};

struct Token
{
    TokenType type;
    std::string value;
    int line {1};
    int col {1};

    [[nodiscard]] std::string to_string() const;
};

std::vector<Token> tokenize(std::string_view text);

}
