#pragma once

#include "filein.hpp"

class Parser {
public:

    enum class StatementType {
        DECLARATION,
        ASSIGNMENT,
        IF_START,
        FOR_START,
        ELSE_START,
        ELSE_IF_START,
        WHILE_START,
        SCOPE_END,
        WRITE,
    };

    struct Statement {
        StatementType Type;
        std::vector<Token> Data;
        uint64_t ScopeDepth;
    };

    struct Variable {
        std::string Name;
        uint64_t ScopeDepth;
    };



private:

    std::string InputFile;
    std::vector<Variable> Variables;
    std::vector<Statement> Statements;
    int current_line = 1;
    int current_scope = 0;

    std::string NearestAvailableFlag(StatementType &return_stmt, int indx, bool reversed, const std::vector<StatementType> &valid_types) const;

    std::vector<int> available_registers {8,9,10,11,12,13,14,15};
    void RemoveVariablesOfScope(int scope);

    int GetRegister();
    void FreeRegister(int register_id);

    std::string ValueOf(const TreeNode *node) const;

    std::string OperatorToAsm(TreeNode &node, int &current_register);

    std::string TreeNodeToAsm(TreeNode &node, int available_register);

    void CheckTreeNodes(TreeNode &node);

    std::string ExprToAsm(Expression &expr, int available_register);
    std::string DeclAsm(const std::vector<Token>& tokens);
    std::string AssignAsm(const std::vector<Token>& tokens);
    std::string IfAsm(const std::vector<Token> &tokens, int flag_id);

    std::string ForAsm(std::vector<Token> &tokens, int index);

    std::string ElseAsm(size_t index);
    std::string ElseIfAsm(std::vector<Token> &tokens, size_t index);
    std::string WhileAsm(const std::vector<Token> &tokens, int index);
    std::string ScopeEndAsm(size_t index);
    std::string WriteAsm(const std::vector<Token>& tokens);

public:

    explicit Parser(std::string  file);
    void InitStatements();

    [[nodiscard]] std::vector<Variable> GetVariables() const {return Variables;}
    [[nodiscard]] std::vector<Statement> GetStatements() const {return Statements;}
    [[nodiscard]] int GetCurrentLine() const {return current_line;}

    std::string StmtToAsm(size_t index);

    std::string Compile();

};