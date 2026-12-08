//
// Created by Rylan Reeves on 12-4-2026.
//

#include "filein.hpp"

#include <iostream>
#include <sstream>
#include <algorithm>

std::vector<std::string> Lexer::SeparateBy(const std::string &str, const std::string &delimiter) {

    if (delimiter.empty()) throw std::invalid_argument("Delimiter cannot be empty.");
    if (str.empty()) return {};

    std::string copy = str;

    std::vector<std::string> out;

    size_t pos = copy.find(delimiter);

    while (pos != std::string::npos) {

        if (pos != 0) out.push_back(copy.substr(0, pos));
        out.push_back(copy.substr(pos,delimiter.length()));

        copy = copy.substr(pos + delimiter.length());
        pos = copy.find(delimiter);
    }

    if (!copy.empty()) out.push_back(copy);

    return out;
}

std::vector<Token> Lexer::Tokenize(const std::string &str) {    //separate the string by whitespace and then return them as tokens, all classified as identifiers.

    std::stringstream ss(str);

    std::vector<Token> out;

    std::string token;
    while (ss >> token) {

        if (token.empty()) continue;

        out.emplace_back(Token::TokenType::IDENTIFIER, token);
    }

    return out;
}

std::vector<Token> Lexer::LexOperators(const std::vector<Token>& tokens) {  //searches through all operators, changes the token's type if it is an operator, and separate tokens if needed. Otherwise, keep it the same.

    std::vector<Token> out = tokens;

    for (auto& op : Operators) {
        std::vector<Token> current_values;

        std::vector<std::string> separated;

        for (auto& token : out) {
            if (token.GetType() != Token::TokenType::IDENTIFIER) {
                current_values.emplace_back(token);
                continue;
            }
            separated = SeparateBy(token.GetValue(), op);

            std::vector<Token> separated_tokens;

            for (auto& value : separated) {

                const bool is_operator =
                    std::find(std::begin(Operators), std::end(Operators), value)
                    != std::end(Operators);

                if (is_operator) {
                    separated_tokens.emplace_back(Token::TokenType::OPERATOR, value);
                }else {
                    separated_tokens.emplace_back(Token::TokenType::IDENTIFIER, value);
                }
            }

            current_values.insert(current_values.end(), separated_tokens.begin(), separated_tokens.end());
        }

        out = std::move(current_values);
    }

    return out;
}

std::vector<Token> Lexer::LexKeywords(const std::vector<Token>& tokens) {   //search for keywords in the identifiers. If a keyword is found, then change the token's type.

    std::vector<Token> out;

    for (auto& token : tokens) {
        if (token.GetType() == Token::TokenType::IDENTIFIER) {
            const bool is_keyword =
                std::find(std::begin(Keywords), std::end(Keywords), token.GetValue())
                        != std::end(Keywords);

            const bool is_reserved =
                std::find(std::begin(ReservedWords), std::end(ReservedWords), token.GetValue())
                        != std::end(ReservedWords);

            if (is_keyword) {

                out.emplace_back(Token::TokenType::KEYWORD, token.GetValue());

            }else if (is_reserved) {

                throw (std::invalid_argument("Reserved word used as identifier: " + token.GetValue()));

            }else {

                out.emplace_back(Token::TokenType::IDENTIFIER, token.GetValue());

            }

        }else {
            out.emplace_back(token);
        }
    }

    return out;
}

std::vector<Token> Lexer::LexNumbers(const std::vector<Token>& tokens) {    //change the type of tokens that are all numbers.

    std::vector<Token> out;

    for (auto& token : tokens) {
        if (token.GetType() == Token::TokenType::IDENTIFIER) {
            std::stringstream ss(token.GetValue());
            int64_t num;
            if (ss >> num && ss.eof()) {    //if the stringstream has a number in it, and that number took up the entire stream
                out.emplace_back(Token::TokenType::NUMBER, std::to_string(num));
            }else {
                out.emplace_back(token);
            }
        }else {
            out.emplace_back(token);
        }
    }

    return out;

}

std::vector<Token> Lexer::CheckIdentifiers(const std::vector<Token>& tokens) {  //make sure the remaining identifiers are lexically valid.

    std::vector<Token> out;

    for (int i = 0; i < tokens.size(); i++) {
        const auto& token = tokens[i];
        if (token.GetType() == Token::TokenType::IDENTIFIER) {

            const std::string& value = token.GetValue();

            if (value.empty()) {
                throw (std::invalid_argument("Token " + std::to_string(i + 1) + " is an empty identifier."));
            }

            if (!isalpha(value[0])) {
                throw (std::invalid_argument("Invalid identifier: " + value + "; identifiers have to start with an alphabetical character ('a'-'z' or 'A'-'Z')"));
            }

            for (size_t i = 1; i < value.length(); i++) {
                if (!isalnum(value[i])) {
                    switch (value[i]) {
                        case '_':
                            continue;
                        default:
                            throw (std::invalid_argument("Invalid identifier: " + value + "; identifiers can only contain alphanumeric characters ('a'-'z', 'A'-'Z', '0'-'9'), or '_'"));
                    }
                }
            }
        }

        out.emplace_back(token);
    }

    return out;
}

std::vector<Token> Lexer::Lex(const std::string& str, int& current_line) {  //combine all the helper functions into one larger function.

    std::vector<Token> tokens;

    std::stringstream ss(str);

    try {
        std::string line;

        while (std::getline(ss, line)) {

            std::vector<Token> line_tokens = CheckIdentifiers(
                    LexKeywords(
                        LexNumbers(
                            LexOperators(
                                Tokenize(line)
                            )
                        )
                    )
            );

            tokens.insert(tokens.end(), line_tokens.begin(), line_tokens.end());
            current_line++;
        }
    } catch (std::exception& e) {
        std::string error_message = "Lexing error on line " + std::to_string(current_line) + ":\n" + e.what();
        throw (std::runtime_error(error_message));
    }

    return tokens;
}