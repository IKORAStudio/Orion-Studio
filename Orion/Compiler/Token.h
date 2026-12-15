#include <string>

enum class TokenType {
    // Keywords
    KW_MODULE, KW_USE, KW_ENTRY, KW_FUNC, KW_STRUCT, KW_LET, KW_CONST, KW_REF,
    KW_IF, KW_ELSE, KW_FOR, KW_RETURN,
    
    // Primitive Types
    TYPE_INT, TYPE_FLOAT, TYPE_STR, TYPE_VOID,
    
    // Identifiers & Literals
    IDENTIFIER, INT_LITERAL, FLOAT_LITERAL, STR_LITERAL,
    
    // Operators & Delimiters
    ARROW,      // ->
    SCOPE_RES,  // ::
    ASSIGN,     // =
    EQ,         // ==
    ADD, SUB, MUL, DIV,
    LPAREN, RPAREN,     // ( )
    LBRACE, RBRACE,     // { }
    LBRACKET, RBRACKET, // [ ]
    COMMA, DOT,         // , .
    
    END_OF_FILE, UNKNOWN
};

struct Token {
    TokenType type;
    std::string value;
    int line;
};