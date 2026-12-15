#include <vector>
#include <cctype>

class Lexer {
private:
    std::string source;
    size_t cursor = 0;
    int currentLine = 1;

    char peek(int offset = 0) {
        if (cursor + offset >= source.length()) return '\0';
        return source[cursor + offset];
    }

    char advance() {
        char c = peek();
        cursor++;
        if (c == '\n') currentLine++;
        return c;
    }

public:
    Lexer(const std::string& src) : source(src) {}

    Token nextToken() {
        while (std::isspace(peek())) advance();

        if (peek() == '\0') return {TokenType::END_OF_FILE, "", currentLine};

        // Identifiers & Keywords
        if (std::isalpha(peek()) || peek() == '_') {
            std::string val;
            while (std::isalnum(peek()) || peek() == '_') val += advance();
            
            if (val == "module") return {TokenType::KW_MODULE, val, currentLine};
            if (val == "entry")  return {TokenType::KW_ENTRY, val, currentLine};
            if (val == "let")    return {TokenType::KW_LET, val, currentLine};
            if (val == "struct") return {TokenType::KW_STRUCT, val, currentLine};
            if (val == "return") return {TokenType::KW_RETURN, val, currentLine};
            // ... keyword lainnya ...
            return {TokenType::IDENTIFIER, val, currentLine};
        }

        // Numbers (Int & Float)
        if (std::isdigit(peek())) {
            std::string numStr;
            bool isFloat = false;
            while (std::isdigit(peek()) || (peek() == '.' && !isFloat)) {
                if (peek() == '.') isFloat = true;
                numStr += advance();
            }
            return {isFloat ? TokenType::FLOAT_LITERAL : TokenType::INT_LITERAL, numStr, currentLine};
        }

        // Operators: Arrow (->)
        if (peek() == '-' && peek(1) == '>') {
            advance(); advance();
            return {TokenType::ARROW, "->", currentLine};
        }

        // Operators: Scope Resolution (::)
        if (peek() == ':' && peek(1) == ':') {
            advance(); advance();
            return {TokenType::SCOPE_RES, "::", currentLine};
        }

        // Single Character Tokens
        char c = advance();
        switch (c) {
            case '=': return {TokenType::ASSIGN, "=", currentLine};
            case '+': return {TokenType::ADD, "+", currentLine};
            case '{': return {TokenType::LBRACE, "{", currentLine};
            case '}': return {TokenType::RBRACE, "}", currentLine};
            case '(': return {TokenType::LPAREN, "(", currentLine};
            case ')': return {TokenType::RPAREN, ")", currentLine};
            case '.': return {TokenType::DOT, ".", currentLine};
        }

        return {TokenType::UNKNOWN, std::string(1, c), currentLine};
    }
};