#include <memory>
#include <vector>
#include <string>
#include <llvm/IR/Value.h>

// Base Class untuk semua AST Nodes
class ASTNode {
public:
    virtual ~ASTNode() = default;
    // Method ini akan kita isi saat tahap CodeGen nanti!
    virtual llvm::Value* codegen() = 0; 
};

// --- Expression Nodes ---
class NumberLiteralAST : public ASTNode {
    double val;
    bool isFloat;
public:
    NumberLiteralAST(double v, bool f) : val(v), isFloat(f) {}
    llvm::Value* codegen() override;
};

class VariableExprAST : public ASTNode {
    std::string name;
public:
    VariableExprAST(const std::string& n) : name(n) {}
    llvm::Value* codegen() override;
};

class BinaryExprAST : public ASTNode {
    std::string op;
    std::unique_ptr<ASTNode> LHS, RHS;
public:
    BinaryExprAST(const std::string& op, std::unique_ptr<ASTNode> lhs, std::unique_ptr<ASTNode> rhs)
        : op(op), LHS(std::move(lhs)), RHS(std::move(rhs)) {}
    llvm::Value* codegen() override;
};

// --- Statement & Declaration Nodes ---
class VarDeclAST : public ASTNode {
    std::string varName;
    std::unique_ptr<ASTNode> initExpr;
public:
    VarDeclAST(const std::string& name, std::unique_ptr<ASTNode> init)
        : varName(name), initExpr(std::move(init)) {}
    llvm::Value* codegen() override;
};

class StructDeclAST : public ASTNode {
    std::string structName;
    std::vector<std::pair<std::string, std::string>> fields; // <Type, Name>
public:
    StructDeclAST(const std::string& name, std::vector<std::pair<std::string, std::string>> f)
        : structName(name), fields(std::move(f)) {}
    llvm::Value* codegen() override;
};

// --- Top Level Nodes ---
class EntryPointAST : public ASTNode {
    std::vector<std::unique_ptr<ASTNode>> body;
public:
    EntryPointAST(std::vector<std::unique_ptr<ASTNode>> b) : body(std::move(b)) {}
    llvm::Value* codegen() override;
};