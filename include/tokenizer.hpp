#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace TOKEN
{

/**
 * @brief Represents all valid lexical token types in JSON (RFC 8259).
 */
enum class TokenType : uint8_t
{
    LeftBrace,     ///< '{' - Starts a JSON object
    RightBrace,    ///< '}' - Ends a JSON object
    LeftBracket,   ///< '[' - Starts a JSON array
    RightBracket,  ///< ']' - Ends a JSON array
    Colon,         ///< ':' - Separates object key and value
    Comma,         ///< ',' - Separates elements in objects and arrays
    String,        ///< Double-quoted string literal (decoded, without surrounding quotes)
    Number,        ///< Numeric literal (integer, decimal, or scientific notation)
    True,          ///< Boolean literal @code true
    False,         ///< Boolean literal @code false
    Null,          ///< Null literal @code null
    EndOfFile      ///< Sentinel token marking the end of the input stream
};

/**
 * @brief A single lexical unit extracted from raw JSON text, including source position.
 */
struct Token
{
    std::string value; ///< Raw or decoded text content of the token
    int line {0};      ///< 0-based line number where the token starts
    int col {0};       ///< 0-based column number where the token starts
    TokenType type;    ///< Category of the token

    /**
     * @brief Formats the token's value and source location into a human-readable string.
     * @return Formatted string (e.g., @code"hello" at 1:5@endcode).
     */
    [[nodiscard]] std::string to_string() const;
    Token() = default;
    Token(TokenType tokenType, std::string  value, int y, int x);
};

/**
 * @brief Scans raw JSON text and breaks it into a sequence of tokens.
 *
 * Skips JSON whitespace (' ', '\\t', '\\r', '\\n') and validates string escapes,
 * literal keywords (<code>true</code> , <code>false</code>, <code>null</code>), and numeric formats. Always appends
 * a trailing <code>TokenType::EndOfFile</code> token.
 *
 * @param text Raw JSON source text to tokenize.
 * @return Ordered list of tokens ending with <code>TokenType::EndOfFile</code>.
 * @throws <code>std::runtime_error</code> If an unexpected character, invalid number, unknown
 *                            keyword, invalid escape sequence, or unterminated string is encountered.
 */
[[nodiscard]] std::vector<Token> tokenize(std::string_view text);

} // namespace TOKEN
