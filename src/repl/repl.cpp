#include "repl/repl.hpp"
#include "interpreter/interpreter.hpp"
#include "common/exceptions.hpp"
#include "lexer/lexer.hpp"

#include <iostream>
#include <fstream>
#include <string>
#include <iterator>
#include <filesystem>

void REPL::execute(const std::string& source, Interpreter& interpreter)
{
    interpreter.run_source(source);
}

void REPL::run()
{
    std::cout << "BagetScript v0.1\n";
    std::cout << "Tapez 'quitter' pour fermer cette fenêtre.\n\n";

    Interpreter interpreter;
    std::string input;

    while (true)
    {
        std::cout << ">>> ";

        if (!std::getline(std::cin, input))
            break;

        if (input == "quitter")
            break;

        try
        {
            execute(input, interpreter);
        }
        catch (const BagetScriptError& error)
        {
            std::cerr << error.line << ':' << error.column << ": erreur : " << error.what() << '\n';
        }
    }
}


void REPL::run(const std::filesystem::path& file, bool debug)
{
        if (debug)
        {
            std::ifstream stream(file);
            if (!stream.is_open())
                throw RuntimeError("impossible d'ouvrir '" + std::filesystem::weakly_canonical(file).string() + "'", 1, 1);
            std::string source((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
            print_tokens(to_tokens(source));
            return;
        }

        Interpreter interpreter;
        interpreter.run_file(file);
    }