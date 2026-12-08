//
// Created by Rylan Reeves on 12-5-26
//

#include "parser.hpp"
#include "../basic.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <utility>

void Parser::RemoveVariablesOfScope(const int scope) {  //finds all variables within or above a certain scope and removes them from the stack

    while (!Variables.empty() && Variables.back().ScopeDepth >= scope) {
        Variables.pop_back();
    }
}

void Parser::InitStatements() { //initializes all statements from the input file

    std::string filename = std::filesystem::absolute("../" + InputFile).string();

    std::cout << "Parsing file " << filename << "..." << std::endl;

    std::ifstream BALFile;

    BALFile.open(filename);

    if (!BALFile.is_open()) throw std::invalid_argument("Could not open BAL file.");

    std::string line;
    std::string source;

    while (std::getline(BALFile, line)) {   //handles comments
        size_t comment = line.find('#');

        if (comment != std::string::npos) {
            line.erase(comment);
        }

        source += line + '\n';
    }

    std::stringstream BALSource(source);

    std::string statement;

    while (std::getline(BALSource, statement, ';')) {

        std::vector<Token> data = Lexer::Lex(statement, current_line);

        if (!data.empty()) {        //if/else chain to determine how a statement is handled
            auto StmtType = StatementType::ASSIGNMENT;
            bool inc_scope = false;
            bool dec_scope = false;

            if (data[0].GetType() == Token::TokenType::IDENTIFIER) {
                StmtType = StatementType::ASSIGNMENT;
            }else if (data[0].GetType() == Token::TokenType::KEYWORD) {
                if (data[0].GetValue() == "int") {
                    StmtType = StatementType::DECLARATION;
                }else if (data[0].GetValue() == "while") {
                    inc_scope = true;
                    StmtType = StatementType::WHILE_START;
                }else if (data[0].GetValue() == "if") {
                    inc_scope = true;
                    StmtType = StatementType::IF_START;
                }else if (data[0].GetValue() == "for") {
                    inc_scope = true;
                    StmtType = StatementType::FOR_START;
                }else if (data[0].GetValue() == "else") {
                    StmtType = StatementType::ELSE_START;
                }else if (data[0].GetValue() == "end") {
                    dec_scope = true;
                    StmtType = StatementType::SCOPE_END;
                }else if (data[0].GetValue() == "write") {
                    StmtType = StatementType::WRITE;
                }else if (data[0].GetValue() == "elif") {
                    StmtType = StatementType::ELSE_IF_START;
                }else{
                    throw std::invalid_argument("Invalid statement; token " + data[0].GetValue() + " is not a valid statement.");
                }
            }else {
                throw std::invalid_argument("Invalid statement; token " + data[0].GetValue() + " is not a valid statement.");
            }
            current_scope += inc_scope;

            Statements.push_back({StmtType, data, static_cast<uint64_t>(current_scope)});

            current_scope -= dec_scope;
        }
    }
    if (current_scope < 0) throw std::runtime_error("Scope depth mismatched. Likely an unmatched end; statement(s)?");
    if (current_scope > 0) throw std::runtime_error("Scope depth mismatched. Likely missing end; statement(s)?");
}

std::string Parser::ValueOf(const TreeNode* node) const {

    if (node == nullptr) throw std::invalid_argument("Node given is null");

    if (node->GetNode().GetType() == Token::TokenType::IDENTIFIER) {    //try to find the memory location if it's an identifier
        for (int i = 0; i < Variables.size(); i++) {
            if (Variables[i].Name == node->GetNode().GetValue()) {
                return "[rsp+" + std::to_string((Variables.size() - (i + 1)) * 8) + "] ; " + node->GetNode().GetValue();
            }
        }
        throw std::invalid_argument("Variable " + node->GetNode().GetValue() + " not initialized.");
    }

    if (node->GetNode().GetType() == Token::TokenType::NUMBER) {    //just pass in the raw number if possible
        return node->GetNode().GetValue();
    }

    if (node->GetNode().GetType() == Token::TokenType::OPERATOR) {  //if it's an already evaluated operator, return the register where the value is stored
        if (node->storedRegister != -1) {
            return "r" + std::to_string(node->storedRegister);
        }
    }

    throw std::invalid_argument("Invalid expression; token " + node->GetNode().GetValue() + " is not a number or variable name.");
}

std::string Parser::OperatorToAsm(TreeNode& node, int& current_register) {  //turns an operator to assembly code and marks it as evaluated.
    std::string out;
    const auto& value = node.GetNode().GetValue();
    if (node.GetNode().GetType() != Token::TokenType::OPERATOR) throw std::invalid_argument("Invalid expression; token " + value + " is not an operator.");

    //if-else chain for writing asm code.
    // look for NASM comments below (; formatted like this) to see comments on what each of them does.

    if (value == "+") {

        out += "\n; add the two operands, store it in final register\n";

        out += "mov r" +
            std::to_string(current_register) +
                ", " + ValueOf(node.GetLeft()) + "\n";
        out += "add r" +
            std::to_string(current_register) +
                ", " + ValueOf(node.GetRight()) + "\n";
    }else if (value == "-") {

        out += "\n; subtract the two operands, store it in final register\n";

        out += "mov r" +
            std::to_string(current_register) +
                ", " + ValueOf(node.GetLeft()) + "\n";
        out += "sub r" +
            std::to_string(current_register) +
                ", " + ValueOf(node.GetRight()) + "\n";
    }else if (value == "*") {

            out += "\n; multiply the two operands, store it in final register\n";

            out += "mov r" +
                std::to_string(current_register) +
                    ", " + ValueOf(node.GetLeft()) + "\n";
            out += "mov rax, " + ValueOf(node.GetRight()) + "\n";
            out += "imul r" + std::to_string(current_register) + ", rax\n";
    }else if (value == "/") {

            out += "\n; divide the two operands, store the quotient \n";

            out += "mov rax, " + ValueOf(node.GetLeft()) + "\n";
            out += "cqo\n";
            out += "mov rbx, " + ValueOf(node.GetRight()) + "\n";
            out += "idiv rbx\n";
            out += "mov r" + std::to_string(current_register) + ", rax\n";
    } else if (value == "%") {

            out += "\n; divide the two operands, store the remainder \n";

            out += "mov rax, " + ValueOf(node.GetLeft()) + "\n";
            out += "cqo\n";
            out += "mov rbx, " + ValueOf(node.GetRight()) + "\n";
            out += "idiv rbx\n";
            out += "mov r" + std::to_string(current_register) + ", rdx\n";
    }else if (value == "==") {

            out += "\n; see if two operands are equal, normalize and store the result\n";

            out += "mov rax, " + ValueOf(node.GetLeft()) + "\n";
            out += "cmp rax, " + ValueOf(node.GetRight()) + "\n";
            out += "sete r" + std::to_string(current_register) + "b\n";
            out += "movzx r" + std::to_string(current_register) + ", r" + std::to_string(current_register) + "b\n";
    }else if (value == "<") {

            out += "\n; see if the left operand is less than the right operand, normalize and store the result\n";

            out += "mov rax, " + ValueOf(node.GetLeft()) + "\n";
            out += "cmp rax, " + ValueOf(node.GetRight()) + "\n";
            out += "setl r" + std::to_string(current_register) + "b\n";
            out += "movzx r" + std::to_string(current_register) + ", r" + std::to_string(current_register) + "b\n";
    }else if (value == ">") {

            out += "\n; see if the left operand is greater than the right operand, normalize and store the result\n";

            out += "mov rax, " + ValueOf(node.GetLeft()) + "\n";
            out += "cmp rax, " + ValueOf(node.GetRight()) + "\n";
            out += "setg r" + std::to_string(current_register) + "b\n";
            out += "movzx r" + std::to_string(current_register) + ", r" + std::to_string(current_register) + "b\n";
    }else if (value == "!") {
            out += "\n; normalize and invert the right operand\n";

            out += "mov rax, " + ValueOf(node.GetRight()) + "\n";
            out += "cmp rax, 0\n";
            out += "sete r" + std::to_string(current_register) + "b\n";
            out += "movzx r" + std::to_string(current_register) + ", r" + std::to_string(current_register) + "b\n";
    }else if (value == "&&") {

            out += "\n; normalize left operand, store it in final register\n";

            out += "mov rax, " + ValueOf(node.GetLeft()) + "\n";
            out += "cmp rax, 0\n";
            out += "setne r" + std::to_string(current_register) + "b\n\n";

            out += "; normalize right operand, store it in rax\n\n";

            out += "mov rax, " + ValueOf(node.GetRight()) + "\n";
            out += "cmp rax, 0\n";
            out += "setne al\n\n";

            out += "; or the two together\n";

            out += "and r" + std::to_string(current_register) + "b, al\n";
            out += "movzx r" + std::to_string(current_register) + ", r" + std::to_string(current_register) + "b\n";

    }else if (value == "||") {
            out += "\n; normalize left operand, store it in final register\n";

            out += "mov rax, " + ValueOf(node.GetLeft()) + "\n";
            out += "cmp rax, 0\n";
            out += "setne r" + std::to_string(current_register) + "b\n\n";

            out += "; normalize right operand, store it in rax\n";

            out += "mov rax, " + ValueOf(node.GetRight()) + "\n";
            out += "cmp rax, 0\n";
            out += "setne al\n\n";

            out += "; or the two together\n";

            out += "or r" + std::to_string(current_register) + "b, al\n";
            out += "movzx r" + std::to_string(current_register) + ", r" + std::to_string(current_register) + "b\n";
    }else {
        throw std::invalid_argument("Invalid expression; token " + value + " is not an implemented operator.");
    }
    node.storedRegister = current_register; //mark it as evaluated, and return the correct register for it to be stored in.

    return out;
}

std::string Parser::TreeNodeToAsm(TreeNode& node, int available_register) { //turns a Tree into NASM code, automatically puts the result in rax.
    std::string out;

    int current_depth = node.FindTreeDepth();

    if (current_depth == 0) {   //trivial case
        out += "\n; single-element expression\n";
        out += "mov rax, " + ValueOf(&node) + "\n";
        return out;
    }

    if (current_depth == 1) {   //not quite trivial, returns the correct OperatorToAsm plus moving that to rax.

        out += OperatorToAsm(node, available_register);

        if (node.GetParent() == nullptr) {
            out += "\n; end expression\n";
            out += "mov rax, r" + std::to_string(available_register) + "\n";
        }

        return out;
    }

    if (node.GetRight() == nullptr) throw std::invalid_argument("Invalid expression; token " + node.GetNode().GetValue() + " requires a right operand.");

    if (node.GetLeft() == nullptr) {    //unary operator logic

        if (node.GetNode().GetValue() != "!") throw std::invalid_argument("Invalid expression; token " + node.GetNode().GetValue() + " requires a left operand.");

        bool child_evaluated = (node.GetRight()->GetNode().GetType() == Token::TokenType::IDENTIFIER) ||
            (node.GetRight()->GetNode().GetType() == Token::TokenType::NUMBER) ||
                node.GetRight()->storedRegister != -1;

        if (!child_evaluated) out += TreeNodeToAsm(*node.GetRight(), GetRegister());    //evaluate the child if it isn't already

        out += OperatorToAsm(node, available_register);
        FreeRegister(node.GetRight()->storedRegister);  //free up any available register space

        if (node.GetParent() == nullptr) {
            out += "\n; final register\n";
            out += "mov rax, r" + std::to_string(node.storedRegister) + "\n";
        }

    }else {     //binary operator logic

        int left_depth = node.GetLeft()->FindTreeDepth();
        int right_depth = node.GetRight()->FindTreeDepth();

        TreeNode* greater_depth;
        TreeNode* lesser_depth;

        if (left_depth > right_depth) {     //determine the longer path, to be evaluated first. Helps keep register utilization low
            greater_depth = node.GetLeft();
            lesser_depth = node.GetRight();
        }else {
            greater_depth = node.GetRight();
            lesser_depth = node.GetLeft();
        }

        bool greater_evaluated =
            (greater_depth->GetNode().GetType() == Token::TokenType::IDENTIFIER) ||
                (greater_depth->GetNode().GetType() == Token::TokenType::NUMBER) ||
                    greater_depth->storedRegister != -1;

        bool lesser_evaluated =
            (lesser_depth->GetNode().GetType() == Token::TokenType::IDENTIFIER) ||
                (lesser_depth->GetNode().GetType() == Token::TokenType::NUMBER) ||
                    lesser_depth->storedRegister != -1;

        if (!greater_evaluated) out += TreeNodeToAsm(*greater_depth, available_register);   //evaluate either side, should it not already be evaluated.
        if (!lesser_evaluated) out += TreeNodeToAsm(*lesser_depth, GetRegister());

        out += OperatorToAsm(node, available_register);

        if (greater_depth->storedRegister != available_register)    //free up unused registers
            FreeRegister(greater_depth->storedRegister);

        if (lesser_depth->storedRegister != available_register)
            FreeRegister(lesser_depth->storedRegister);

        if (node.GetParent() == nullptr) {      //end of recursion.
            out += "\n; final register of expression\n";
            out += "mov rax, r" + std::to_string(node.storedRegister) + "\n";
        }
    }

    return out;
}

int Parser::GetRegister() { //returns a register that can be used until it is freed.
    if (available_registers.empty()) throw std::runtime_error("No available registers.");

    int out = available_registers.back();
    available_registers.pop_back();
    return out;
}

void Parser::FreeRegister(int register_id) {    //free up a register for other functions to use.
    if (register_id == -1) return;
    if (register_id < 8 || register_id > 15) throw std::invalid_argument("Invalid register ID; must be between 8 and 15 (inclusive).");

    for (int available_register : available_registers) {
        if (available_register == register_id) {
            return;
        }
    }

    available_registers.push_back(register_id);
}

void Parser::CheckTreeNodes(TreeNode& node) {   //make sure that a Tree is a valid expression.

    if (node.IsLeaf()) {

        if (node.GetNode().GetType() == Token::TokenType::IDENTIFIER) return;   //automatically skip over numbers and variables
        if (node.GetNode().GetType() == Token::TokenType::NUMBER) return;

        if (node.GetNode().GetType() == Token::TokenType::KEYWORD) {    //this is where we reinterpret true and false as 1 and 0.
            if (node.GetNode().GetValue() == "true") {
                node.SetNode(Token(Token::TokenType::NUMBER, "1"));
                return;
            }
            if (node.GetNode().GetValue() == "false") {
                node.SetNode(Token(Token::TokenType::NUMBER, "0"));
                return;
            }
        }
        throw std::invalid_argument("Invalid expression; token " + node.GetNode().GetValue() + " is not a number or variable name.");
    }

    if (node.GetNode().GetType() == Token::TokenType::OPERATOR) { //make sure each operator has the correct amount of operands, then check the operands themselves.

        if (node.GetNode().GetValue() == "!") { //unary operator logic

            if (node.GetLeft() != nullptr) throw std::invalid_argument("Invalid expression; token " + node.GetNode().GetValue() + " cannot have a left operand.");
            if (node.GetRight() == nullptr) throw std::invalid_argument("Invalid expression; token " + node.GetNode().GetValue() + " requires a right operand.");

            CheckTreeNodes(*node.GetRight());

        }else {     //binary operator logic

            if (node.GetRight() == nullptr) throw std::invalid_argument("Invalid expression; token " + node.GetNode().GetValue() + " requires a right operand.");
            if (node.GetLeft() == nullptr) throw std::invalid_argument("Invalid expression; token " + node.GetNode().GetValue() + " requires a left operand.");

            CheckTreeNodes(*node.GetLeft());
            CheckTreeNodes(*node.GetRight());
        }
        return;
    }

    throw std::invalid_argument("Invalid expression; token " + node.GetNode().GetValue() + " is not a number, variable name, or operator.");
}

std::string Parser::ExprToAsm(Expression &expr, int available_register) {   //check the Tree first, then turn it into assembly. Will automatically leave the result of the expression in rax.

    auto root = expr.GetRoot();

    CheckTreeNodes(root);
    return TreeNodeToAsm(root, available_register);
}

std::string Parser::DeclAsm(const std::vector<Token>& tokens) {     //function for handling declaration type statements, creates the variable both in the compiler and the assembly
    std::string out;

    if (tokens.size() < 2) throw std::invalid_argument("Invalid declaration statement.");

    for (auto & Variable : Variables) {
        if (Variable.Name == tokens[1].GetValue()) {
            throw std::invalid_argument("Variable " + tokens[1].GetValue() + " already declared.");
        }
    }

    int value = 0;

    if (tokens.size() > 2) {
        if (tokens[2].GetValue() != "=") throw std::invalid_argument("Invalid declaration statement.");

        Expression expr(tokens, 3);
        int register_id = GetRegister();

        out += "\n; declare variable " + tokens[1].GetValue() + "\n";
        out += ExprToAsm(expr, register_id);
        out += "\n; assign value to variable " + tokens[1].GetValue() + "\n";
        out += "push rax\n";

        FreeRegister(register_id);

    }else {
        out += "\n; declare variable " + tokens[1].GetValue() + "\n";
        out += "mov rax, 0\n";
        out += "push rax\n";
    }

    Variables.emplace_back(Variable(tokens[1].GetValue(), current_scope));

    return out;
}

std::string Parser::AssignAsm(const std::vector<Token>& tokens) {   //function for handling assignment type statements.
    std::string out;

    if (tokens.size() < 3) throw std::invalid_argument("Invalid assignment statement.");
    if (tokens[1].GetValue() != "=") throw std::invalid_argument("Invalid assignment statement.");

    int address = -1;

    for (int i = 0; i < Variables.size(); i++) {        //ensures the variable exists
        if (Variables[i].Name == tokens[0].GetValue()) {
            address = (static_cast<int>(Variables.size()) - (i + 1)) * 8;
        }
    }

    if (address == -1) throw std::invalid_argument("Variable " + tokens[0].GetValue() + " not declared.");

    Expression expr(tokens, 2);

    int register_id = GetRegister();

    out += ExprToAsm(expr, register_id);    //places the result of an expression into the memory slot for the variable.
    out += "\n; assign value to variable " + tokens[0].GetValue() + "\n";
    out += "mov [rsp+" + std::to_string(address) + "], rax\n";

    FreeRegister(register_id);
    return out;
}

std::string Parser::IfAsm(const std::vector<Token>& tokens, int index) {  //function for handling if statements.
    std::string out;

    current_scope++;

    int register_id = GetRegister();
    Expression expr(tokens, 1);

    out += "\n; if statement\n";
    out += ExprToAsm(expr, register_id);
    out += "cmp rax, 0\n";

    FreeRegister(register_id);

    StatementType _;
    std::string branch_flag = NearestAvailableFlag(_, index, false, {StatementType::ELSE_IF_START,StatementType::ELSE_START,StatementType::SCOPE_END});

    out += "je flagid_" + branch_flag + " ; end, else, or elif statement\n";    //creates a unique flag to be initialized later
    return out;
}

std::string Parser::ForAsm(std::vector<Token> &tokens, int index) {
    std::string out;

    current_scope++;

    auto copy = tokens;

    if (tokens.size() < 2) throw std::invalid_argument("Invalid for loop statement.");

    copy.erase(copy.begin());
    if (copy.front().GetValue() == "(") copy.erase(copy.begin());
    if (copy.back().GetValue() == ")") copy.erase(copy.end());

    std::vector<Token> decl_statement = Token::GetTokensFrom(copy,",");
    std::vector<Token> expr_statement = Token::GetTokensFrom(copy,",");
    std::vector<Token> incr_statement = copy;

    out += DeclAsm(decl_statement);

    int register_id = GetRegister();
    Expression expr(expr_statement, 0);

    out += "\n; for loop\n";
    out += "flagid_" + std::to_string(index) + "_loop:\n";
    out += ExprToAsm(expr, register_id);
    out += "cmp rax, 0\n";

    StatementType _;
    std::string end_flag = NearestAvailableFlag(_, index, false, {StatementType::SCOPE_END});

    FreeRegister(register_id);
    out += "je flagid_" + end_flag + " ; end of loop\n";

    if (copy.size() < 3) throw std::invalid_argument("Invalid assignment statement.");
    if (copy[1].GetValue() != "=") throw std::invalid_argument("Invalid assignment statement.");

    int address = -1;

    for (int i = 0; i < Variables.size(); i++) {        //ensures the variable exists
        if (Variables[i].Name == copy[0].GetValue()) {
            address = (static_cast<int>(Variables.size()) - (i + 1)) * 8;
        }
    }

    if (address == -1) throw std::invalid_argument("Variable " + copy[0].GetValue() + " not declared.");

    Expression assign_expr(incr_statement, 2);

    register_id = GetRegister();

    out += ExprToAsm(assign_expr, register_id);    //places the result of an expression into the memory slot for the variable.
    out += "\n; assign temporary variable to the for loop\n";
    out += "push rax\n";

    Variables.emplace_back(Variable("%it_" + std::to_string(index) + "_loop", current_scope - 1));

    return out;
}

std::string Parser::ElseIfAsm(std::vector<Token>& tokens, size_t index) { //function for handling elif statements
    std::string out;

    StatementType next_statement_type;
    std::string end_flag = NearestAvailableFlag(next_statement_type, index, false, {StatementType::SCOPE_END});
    std::string next_flag = NearestAvailableFlag(next_statement_type, index, false, {StatementType::ELSE_IF_START,StatementType::ELSE_START,StatementType::SCOPE_END});

    if (end_flag.empty()) throw std::invalid_argument("No statement to match elif; statement.");
    if (next_flag.empty()) throw std::invalid_argument("No statement to match elif; statement.");

    size_t prev_length = Variables.size();
    RemoveVariablesOfScope(current_scope);
    size_t length_diff = prev_length - Variables.size();    //get rid of any variables declared in the previous if statement

    out += "\n; end of scope\n";

    if (length_diff > 0) {
        out += "\n; deallocate variables\n";
        out += "add rsp, " + std::to_string(length_diff * 8) + "\n";
    }

    out += "\n; elif statement\n";
    out += "\njmp flagid_" + end_flag + " ; end statement\n";
    out += "flagid_" + std::to_string(index) + "_branch:\n";

    int register_id = GetRegister();
    Expression expr(tokens, 1);

    out += ExprToAsm(expr, register_id);
    out += "cmp rax, 0\n";

    FreeRegister(register_id);

    out += "je flagid_" + next_flag + " ; end, else, or elif statement\n";    //creates a unique flag to be initialized later

    return out;
}


std::string Parser::WhileAsm(const std::vector<Token>& tokens, int index) {    //function for handling while statements
    std::string out;

    current_scope++;

    int register_id = GetRegister();
    Expression expr(tokens, 1);

    out += "\n; while statement\n";     //initializes two unique flags, one for the loop and one to exit the loop.
    out += "flagid_" + std::to_string(index) + "_loop:\n";
    out += ExprToAsm(expr, register_id);
    out += "cmp rax, 0\n";

    FreeRegister(register_id);

    StatementType _;
    std::string exit_flag = NearestAvailableFlag(_, index, false, {StatementType::SCOPE_END});

    if (exit_flag.empty()) throw std::invalid_argument("No statement to match while; statement.");

    out += "je flagid_" + exit_flag + " ; while loop exit\n";

    return out;
}

std::string Parser::ScopeEndAsm(size_t index) {     //function for handling the end of a scope
    std::string out;

    StatementType type;
    std::string flag_id = NearestAvailableFlag(type, index, true, {});   //finds the flag of the nearest available conditional statement

    if (flag_id.empty()) throw std::invalid_argument("No statement to match end; statement.");

    size_t prev_length = Variables.size();
    RemoveVariablesOfScope(current_scope);
    size_t length_diff = prev_length - Variables.size();    //lowers the scope and removes the variables in said scope from the stack

    current_scope--;
    out += "\n; end of scope\n";

    if (length_diff > 0) {
        out += "\n; deallocate variables\n";
        out += "add rsp, " + std::to_string(length_diff * 8) + "\n";
    }

    if (type == StatementType::WHILE_START) {
        out += "\n; end of while loop\n";
        out += "jmp flagid_" + flag_id + "\n";
    }

    if (type == StatementType::FOR_START) {
        auto node = TreeNode(
            Token(Token::TokenType::IDENTIFIER,"%it_" + flag_id));

        std::string destination;

        for (int i = (int)Variables.size() - 1; i >= 0; i++) {    //finds the last variable declared in the current scope.
                                                                    //This is safe because we change the scope right after initializing a for loop, meaning everything before the iterator has to be of greater scope.
            auto &var = Variables[i];

            if (var.ScopeDepth == current_scope) {
                destination = std::to_string(((int)Variables.size() - i) * 8);
                break;
            }
        }

        out += "\n; end of for loop\n";
        out += "mov rax, " + ValueOf(&node) + "\n";
        out += "mov [rsp+" + destination + "], rax\n";
        out += "jmp flagid_" + flag_id + "\n";
    }

    out += "flagid_" + std::to_string(index) + "_end:\n";

    return out;
}

std::string Parser::ElseAsm(size_t index) {   //function for handling an else statement
    std::string out;

    StatementType _;
    std::string end_flag = NearestAvailableFlag(_, index, false, {StatementType::SCOPE_END});

    if (end_flag.empty()) throw std::invalid_argument("No statement to match else; statement.");

    size_t prev_length = Variables.size();
    RemoveVariablesOfScope(current_scope);
    size_t length_diff = prev_length - Variables.size();    //get rid of any variables declared in the previous if statement

    out += "\n; end of scope\n";

    if (length_diff > 0) {
        out += "\n; deallocate variables\n";
        out += "add rsp, " + std::to_string(length_diff * 8) + "\n";
    }

    out += "\n; else statement\n";
    out += "jmp flagid_" + end_flag + " ; end statement\n";
    out += "flagid_" + std::to_string(index) + "_branch:\n";

    return out;
}

std::string Parser::WriteAsm(const std::vector<Token> &tokens) {    //function for handling write type statements
    std::string out;

    Expression expr(tokens, 1);
    int register_id = GetRegister();    //writes the result of an expression to the output

    out += "\n; write statement\n";
    out += ExprToAsm(expr, register_id);
    out += "call printi\n";

    FreeRegister(register_id);

    return out;
}

std::string Parser::NearestAvailableFlag(StatementType& return_stmt, int indx, bool reversed, const std::vector<StatementType>& valid_types) const {  //a function for tracing a flag back to a certain statement

    int direction = 1;

    if (reversed) {
        direction = -1;
    }

    for (int i = indx + direction; i >= 0 && i < (int)Statements.size(); i += direction) {
        std::vector<Statement>::value_type stmt = Statements[i];

        if (stmt.ScopeDepth == current_scope) {
            bool continue_searching = true;

            if (!valid_types.empty()) {
                for (auto &type : valid_types) {
                    if (stmt.Type == type) {
                        continue_searching = false;
                        break;
                    }
                }
            }else {
                continue_searching = false;
            }

            if (continue_searching) continue;

            return_stmt = stmt.Type;

            switch (stmt.Type) {
                case StatementType::IF_START:
                case StatementType::ELSE_IF_START:
                case StatementType::ELSE_START:
                    return std::to_string(i) + "_branch";
                case StatementType::WHILE_START:
                case StatementType::FOR_START:
                    return std::to_string(i) + "_loop";
                case StatementType::SCOPE_END:
                    return std::to_string(i) + "_end";
                default:
                    break;
            }
        }
    }
    return "";
}

std::string Parser::StmtToAsm(size_t index) {   //a function to determine which statement function to use, also catches any runtime errors and correctly attributes them to an index.
    try {
        if (index >= Statements.size()) throw std::invalid_argument("Invalid statement index.");

        auto &stmt = Statements[index];

        switch (stmt.Type) {
            case StatementType::ASSIGNMENT:
                return AssignAsm(stmt.Data);
            case StatementType::DECLARATION:
                return DeclAsm(stmt.Data);
            case StatementType::WRITE:
                return WriteAsm(stmt.Data);
            case StatementType::IF_START:
                return IfAsm(stmt.Data, index);
            case StatementType::FOR_START:
                return ForAsm(stmt.Data, index);
            case StatementType::ELSE_IF_START:
                return ElseIfAsm(stmt.Data, index);
            case StatementType::WHILE_START:
                return WhileAsm(stmt.Data, index);
            case StatementType::ELSE_START:
                return ElseAsm(index);
            case StatementType::SCOPE_END:
                return ScopeEndAsm(index);
            default:
                throw std::invalid_argument("Invalid statement type.");
        }
    }catch (std::exception &e) {
        std::string err_msg = "Parser error in statement " + std::to_string(index + 1) + ": " + e.what();
        throw std::runtime_error(err_msg);
    }
}

std::string Parser::Compile() {     //combine all the parsing steps into one large function with some comments and needed assembly peripherals.
    std::string out;

    out += std::string("; Compiled from BALC ") + VERSION + "\n";

    std::filesystem::path asm_path = std::filesystem::absolute("../src/resources/asm");

    asm_path.append("printi-printui.asm");

    std::ifstream print(asm_path);

    if (!print.is_open()) throw std::invalid_argument("Could not open printi-printui.asm(Assembly file used for writes).");

    std::string print_asm((std::istreambuf_iterator(print)), std::istreambuf_iterator<char>());
    out += print_asm;

    out += "\n global _start";
    out += "\n_start:\n";

    InitStatements();

    for (int i = 0; i < Statements.size(); i++) {
        out += StmtToAsm(i);
    }

    out += "\n; exit\n";
    out += "mov rax, 60\n";
    out += "mov rdi, 0\n";
    out += "syscall\n";

    return out;
}

Parser::Parser(std::string file) : InputFile(std::move(file)) {}
