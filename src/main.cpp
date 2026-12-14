#include "repl/repl.hpp"
#include "common/exceptions.hpp"
#include <iostream>
#include <filesystem>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    REPL repl;
    if (argc > 1)
    {
        bool debug = argc > 2 && std::string(argv[2]) == "--debug";
        if (std::filesystem::path(argv[1]).extension() != ".bgt")
        {
            std::cerr << "Le fichier doit être un fichier bagetscript (.bgt).\n";
            return 1;
        }

        try
        {
            repl.run(argv[1], debug);
        }
        catch (const BagetScriptError& error)
        {
            const std::string open_error = "impossible d'ouvrir '" + std::filesystem::weakly_canonical(argv[1]).string() + "'";
            if (error.what() == open_error)
            {
                std::cerr << "Impossible d'ouvrir le fichier : " << argv[1] << '\n';
                return 1;
            }
            std::cerr << argv[1] << ':' << error.line << ':' << error.column << ": erreur : " << error.what() << '\n';
            return 1;
        }
        catch (const std::exception& error)
        {
            std::cerr << "Erreur interne : " << error.what() << '\n';
            return 2;
        }
        return 0;
    }



    repl.run();

    return 0;
}