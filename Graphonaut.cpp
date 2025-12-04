#include <iostream>
#include <string>
#include "exprtk.hpp"

int main()
{
    std::string expr_str;
    std::cout << "Enter an expression in terms of x (e.g. 3*sin(x)+2/x): ";
    std::getline(std::cin, expr_str);

    // Value storage for variable x
    double x = 0.0;

    // Set up symbol table
    exprtk::symbol_table<double> symbols;
    symbols.add_variable("x", x);
    symbols.add_constants();

    // Set up expression holder
    exprtk::expression<double> expression;
    expression.register_symbol_table(symbols);

    // Parser
    exprtk::parser<double> parser;

    if (!parser.compile(expr_str, expression))
    {
        std::cerr << "Error: failed to parse expression." << std::endl;
        return 1;
    }

    // Evaluate expression for x = 1..10
    for (int i = 1; i <= 10; ++i)
    {
        x = i;
        double result = expression.value();
        std::cout << "x = " << i << " -> " << result << std::endl;
    }

    return 0;
}
