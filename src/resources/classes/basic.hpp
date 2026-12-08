#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "env.h"

class Token {
public:
    enum class TokenType {
        NUMBER,
        OPERATOR,
        KEYWORD,    //both true and false are keywords here, basically just macros for 0 and 1.
        IDENTIFIER,
        SEMICOLON,
    };
private:

    TokenType Type = TokenType::IDENTIFIER;
    std::string Value;

public:

    Token() = default;
    Token(TokenType type, std::string val) : Type(type), Value(std::move(val)) {}

    static std::vector<Token> GetTokensFrom(std::vector<Token>& tokens, const std::string& op);

    [[nodiscard]] TokenType GetType() const {return Type;}
    [[nodiscard]] const std::string& GetValue() const {return Value;}

    bool operator==(std::vector<Token>::const_reference token) const = default;
};

class TreeNode {
    Token Node;

    std::unique_ptr<TreeNode> Left;
    std::unique_ptr<TreeNode> Right;

    TreeNode* Parent = nullptr;

public:
    mutable int storedRegister = -1;    //for parsing later

    explicit TreeNode(Token node,
        std::unique_ptr<TreeNode> left = nullptr,
        std::unique_ptr<TreeNode> right = nullptr
        );

    [[nodiscard]] TreeNode* GetLeft() const {return Left.get();}
    [[nodiscard]] TreeNode* GetRight() const {return Right.get();}
    [[nodiscard]] TreeNode* GetParent() const {return Parent;}
    [[nodiscard]] const Token& GetNode() const {return Node;}
    [[nodiscard]] bool IsLeaf() const {return Left == nullptr && Right == nullptr;}
    [[nodiscard]] int FindNodeDepth() const;
    [[nodiscard]] int FindTreeDepth() const;

    void SetLeft(std::unique_ptr<TreeNode> left) {Left = std::move(left);}
    void SetRight(std::unique_ptr<TreeNode> right) {Right = std::move(right);}
    void SetNode(Token node) {Node = std::move(node);}
};

class Expression {

    std::unique_ptr<TreeNode> Root;

public:

    explicit Expression(const std::vector<Token>& tokens, size_t start = 0, size_t end = -1);

    [[nodiscard]] TreeNode GetRoot() const;
};