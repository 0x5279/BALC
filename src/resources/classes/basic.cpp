//
// Created by Rylan Reeves on 11-29-26
//

#include "basic.hpp"

//TOKEN//

std::vector<Token> Token::GetTokensFrom (std::vector<Token>& tokens, const std::string& op) {
    std::vector<Token> out;

    if (tokens.empty()) return out;

    while (!tokens.empty()) {
        auto token = tokens.front();
        if (token.GetValue() == op) {
            tokens.erase(tokens.begin());
            return out;
        }
        out.emplace_back(token);
        tokens.erase(tokens.begin());
    }
    return out;
}

//TREE NODE//

TreeNode::TreeNode(Token node,      //constructor since the default didn't want to play ball
    std::unique_ptr<TreeNode> left,
    std::unique_ptr<TreeNode> right)
    : Node(std::move(node)),
      Left(std::move(left)),
      Right(std::move(right))
{
    if (Left) Left->Parent = this;
    if (Right) Right->Parent = this;
}

int TreeNode::FindNodeDepth() const {   //finds the depth of a certain node (unused)

    int depth = 0;
    auto current_parent = Parent;

    while (current_parent != nullptr) {
        current_parent = current_parent->Parent;
        depth++;
    }

    return depth;
}

int TreeNode::FindTreeDepth() const {   //finds the depth of the tree below at that point.
    if (IsLeaf()) return 0;

    if (Left == nullptr) return Right->FindTreeDepth() + 1;

    return std::max(Left->FindTreeDepth(), Right->FindTreeDepth()) + 1;
}


//EXPRESSION//

TreeNode Expression::GetRoot() const {return std::move(*Root);}

std::unique_ptr<TreeNode> makeTree(const std::vector<Token>& Tokens, size_t start, size_t end) {

    if (end < start) return nullptr;        //handle trivial cases
    if (start == end) return std::make_unique<TreeNode>(Tokens[start]);

    //handle enclosing parentheses

    if (Tokens[start].GetValue() == "(" && Tokens[end].GetValue() == ")") {
        bool encloses_all = true;
        int paren_parity = 0;
        for (size_t i = start + 1; i < end; i++) {
            const auto& token = Tokens[i];

            if (token.GetValue() == "(") paren_parity++;

            else if (token.GetValue() == ")") {
                paren_parity--;
                if (paren_parity < 0) {
                    encloses_all = false;
                    break;
                }

            }
        }

        if (encloses_all) return makeTree(Tokens, start + 1, end - 1);
    }

    uint64_t offset = 0; //for easier handling of parenthesis

    uint64_t min_precedence = INT64_MAX;
    size_t min_index = end;
    
    for (size_t i = start; i <= end; i++) {     //find the lowest precedence operator
        uint64_t current_precedence = offset;
        if (Tokens[i].GetType() != Token::TokenType::OPERATOR) {continue;}

        if (Tokens[i].GetValue() == "(") {
            offset += 6;
            continue;
        }
        if (Tokens[i].GetValue() == ")") {
            offset -= 6;
            continue;
        }
        if (Tokens[i].GetValue() == "||") { //comparison operators
            current_precedence += 1;
        }else if (Tokens[i].GetValue() == "&&") { //logical OR
            current_precedence += 2;
        }else if (Tokens[i].GetValue() == "==" || Tokens[i].GetValue() == ">" || Tokens[i].GetValue() == "<") { //logical AND
            current_precedence += 3;
        }else if (Tokens[i].GetValue() == "+" || Tokens[i].GetValue() == "-") { //AS
            current_precedence += 4;
        }else if (Tokens[i].GetValue() == "*" || Tokens[i].GetValue() == "/" || Tokens[i].GetValue() == "%") { //MD + modulus
            current_precedence += 5;
        }else if (Tokens[i].GetValue() == "!") { //logical NOT
            current_precedence += 6;
        }

        if (i == start || current_precedence <= min_precedence) {    //if we have a new lowest precedence (left associative), then set the minimum precedence and index accordingly.
            min_precedence = current_precedence;
            min_index = i;
        }
    }

    std::unique_ptr<TreeNode> out;

    // split the tokens at the lowest precedence operator, evaluate the lhs and the rhs.

    if (Tokens[min_index].GetValue() == "!") {      //handle the unary operator '!'
        out = std::make_unique<TreeNode>(Tokens[min_index],
        nullptr,
        makeTree(Tokens, min_index + 1, end)
        );
        if (out->GetRight() == nullptr) throw std::invalid_argument("Invalid number of arguments for " + Tokens[min_index].GetValue() + ".");
    }else {
        out = std::make_unique<TreeNode>(Tokens[min_index],
        makeTree(Tokens, start, min_index - 1),
        makeTree(Tokens, min_index + 1, end)
        );
        if (out->GetLeft() == nullptr || out->GetRight() == nullptr) throw std::invalid_argument("Invalid number of arguments for " + Tokens[min_index].GetValue() + ".");
    }

    return out;
}

Expression::Expression(const std::vector<Token>& tokens, size_t start, size_t end) {    //creates a Tree with the given tokens.

    if (end == -1) end = tokens.size() - 1;

    int paren_parity = 0;
    for (size_t i = start; i <= end; i++) {
        auto& token = tokens[i];
        if (token.GetValue() == "(") paren_parity++;

        else if (token.GetValue() == ")") {
            paren_parity--;
            if (paren_parity < 0) throw std::invalid_argument("Unmatched parenthesis somewhere in expression.");
        }
    }

    if (tokens.empty()) Root = nullptr;
    else Root = makeTree(tokens, start, tokens.size() - 1);
}