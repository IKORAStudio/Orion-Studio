class Parser {
private:
    Lexer& lexer;
    Token currentToken;

    void consume(TokenType expected, const std::string& errMsg) {
        if (currentToken.type == expected) {
            currentToken = lexer.nextToken();
        } else {
            throw std::runtime_error("Parser Error: " + errMsg + " at line " + std::to_string(currentToken.line));
        }
    }

public:
    Parser(Lexer& lex) : lexer(lex) {
        currentToken = lexer.nextToken(); // Prime the parser
    }

    // Parsing operasi matematika sederhana (misal: 10 + 5)
    std::unique_ptr<ASTNode> parseExpression() {
        auto left = parsePrimary();

        while (currentToken.type == TokenType::ADD || currentToken.type == TokenType::SUB ||
               currentToken.type == TokenType::MUL || currentToken.type == TokenType::DIV) {
            std::string op = currentToken.value;
            currentToken = lexer.nextToken();
            auto right = parsePrimary();
            left = std::make_unique<BinaryExprAST>(op, std::move(left), std::move(right));
        }
        return left;
    }

    std::unique_ptr<ASTNode> parsePrimary() {
        if (currentToken.type == TokenType::INT_LITERAL) {
            double val = std::stod(currentToken.value);
            currentToken = lexer.nextToken();
            return std::make_unique<NumberLiteralAST>(val, false);
        }
        if (currentToken.type == TokenType::IDENTIFIER) {
            std::string name = currentToken.value;
            currentToken = lexer.nextToken();
            return std::make_unique<VariableExprAST>(name);
        }
        throw std::runtime_error("Unexpected token in expression");
    }

    // Parsing pernyataan: let namaVar = <expr>
    std::unique_ptr<ASTNode> parseVarDecl() {
        consume(TokenType::KW_LET, "Expected 'let'");
        
        std::string varName = currentToken.value;
        consume(TokenType::IDENTIFIER, "Expected variable name after 'let'");
        
        consume(TokenType::ASSIGN, "Expected '=' in variable declaration");
        
        auto initExpr = parseExpression();
        return std::make_unique<VarDeclAST>(varName, std::move(initExpr));
    }
};