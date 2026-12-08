#include <iostream>
#include <fstream>

#include "resources/classes/fileio/parser.hpp"

int main() {

    std::cout << "Welcome to the BAL compiler! Write the name of the BAL file you wish to compile below:\n";
    std::string input;
    std::cin >> input;

    Parser parser(input);

    std::cout << "Write the name of the NASM file you wish to write to below:\n";
    std::cin >> input;

    std::ofstream out(input);
    out << parser.Compile();

    std::cout << "Code compiled successfully.\n";

    return 0;
}
