#pragma once
#include <string>
#include <vector>

#include "../basic.hpp"


class Lexer {

    static constexpr std::string ReservedWords[] = {
        "bool",
        "string",
        "char",
        "do",
        "fn"
    };

    static constexpr std::string Keywords[] = {
        "int",
        "while",
        "for",
        "if",
        "else",
        "elif",
        "end",
        "true",
        "false",
        "write"
    };

    static constexpr std::string Operators[] = {
        "+",
        "-",
        "*",
        "/",
        "%",
        "==",
        "=",
        "<",
        ">",
        "||",
        "&&",
        "!",
        "(",
        ")",
        ","
    };

    static std::vector<std::string> SeparateBy(const std::string& str, const std::string& delimiter);

    [[nodiscard]] static std::vector<Token> Tokenize(const std::string& str);  //separates by whitespace and turns the string into tokens.
    [[nodiscard]] static std::vector<Token> LexOperators(const std::vector<Token>& tokens); //separates out the operators.
    [[nodiscard]] static std::vector<Token> LexNumbers(const std::vector<Token>& tokens); //separates out the numbers.
    [[nodiscard]] static std::vector<Token> LexKeywords(const std::vector<Token>& tokens); //separates out keywords.
    [[nodiscard]] static std::vector<Token> CheckIdentifiers(const std::vector<Token>& tokens); //checks for illegal Identifiers

    public:

    [[nodiscard]] static std::vector<Token> Lex(const std::string& str, int& current_line);

};