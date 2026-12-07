#include "common/exceptions.hpp"
#include "common/token.hpp"
#include "interpreter/interpreter.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace
{
int failures = 0;

void require(bool condition, const std::string& message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

enum class ExpectedError
{
    syntax,
    runtime
};

void require_error(const std::string& source, ExpectedError expected)
{
    try
    {
        std::vector<Token> tokens = to_tokens(source);
        Parser parser(tokens);
        Interpreter interpreter;

        for (auto& statement : parser.parse())
        {
            interpreter.execute(std::move(statement));
        }
    }
    catch (const SyntaxError&)
    {
        if (expected != ExpectedError::syntax)
            throw std::runtime_error("type d'erreur inattendu");
        return;
    }
    catch (const RuntimeError&)
    {
        if (expected != ExpectedError::runtime)
            throw std::runtime_error("type d'erreur inattendu");
        return;
    }
    throw std::runtime_error("erreur attendue mais aucune erreur levée");
}

std::string execute_source(const std::string& source)
{
    std::vector<Token> tokens = to_tokens(source);
    Parser parser(tokens);
    Interpreter interpreter;
    std::ostringstream output;
    std::streambuf* previous = std::cout.rdbuf(output.rdbuf());

    try
    {
        for (auto& statement : parser.parse())
        {
            interpreter.execute(std::move(statement));
        }
    }
    catch (const BagetScriptError&)
    {
        std::cout.rdbuf(previous);
        throw;
    }
    catch (const std::exception&)
    {
        std::cout.rdbuf(previous);
        throw;
    }

    std::cout.rdbuf(previous);
    return output.str();
}

std::string execute_project(const std::vector<std::pair<std::string, std::string>>& files, const std::string& entry)
{
    namespace fs = std::filesystem;
    static int counter = 0;
    fs::path root = fs::temp_directory_path() / ("bagetscript_tests_" + std::to_string(counter++));
    fs::remove_all(root);

    for (const auto& [path, content] : files)
    {
        fs::path file_path = root / fs::u8path(path);
        fs::create_directories(file_path.parent_path());
        std::ofstream(file_path, std::ios::binary) << content;
    }

    Interpreter interpreter;
    interpreter.set_libs_directory(root / "libs");
    std::ostringstream output;
    std::streambuf* previous = std::cout.rdbuf(output.rdbuf());

    try
    {
        interpreter.run_file(root / fs::u8path(entry));
    }
    catch (...)
    {
        std::cout.rdbuf(previous);
        fs::remove_all(root);
        throw;
    }

    std::cout.rdbuf(previous);
    fs::remove_all(root);
    return output.str();
}

void require_project_error(const std::vector<std::pair<std::string, std::string>>& files, const std::string& entry, const std::string& expected_message)
{
    try
    {
        (void)execute_project(files, entry);
    }
    catch (const RuntimeError& error)
    {
        require(std::string(error.what()).find(expected_message) != std::string::npos,
            "erreur attendue contenant \"" + expected_message + "\" mais obtenue \"" + error.what() + "\"");
        return;
    }
    throw std::runtime_error("erreur attendue contenant \"" + expected_message + "\" mais aucune erreur levée");
}

struct OutputTest
{
    const char* name;
    const char* source;
    const char* expected;
};

const std::vector<OutputTest> output_tests = {
    {"declaration nombre", "nombre entier = 42; afficher(entier);", "42\n"},
    {"declaration texte", "texte message = \"Bonjour\"; afficher(message);", "Bonjour\n"},
    {"declaration booleen", "booléen actif = vrai; afficher(actif);", "vrai\n"},
    {"collections imbriquees", "liste valeurs = [1, \"deux\", [3]]; tuple coordonnees = (4, 5); dictionnaire config = {\"nom\": \"Baget\", \"actif\": vrai}; afficher(valeurs); afficher(coordonnees); afficher(config);", "[1, \"deux\", [3]]\n(4, 5)\n{\"nom\": \"Baget\", \"actif\": vrai}\n"},
    {"collections vides et tuple unitaire", "liste valeurs = []; tuple vide = (); tuple seul = (9,); dictionnaire config = {}; afficher(valeurs); afficher(vide); afficher(seul); afficher(config);", "[]\n()\n(9,)\n{}\n"},
    {"collection en argument de fonction", "fonction identite(liste contenu) { retourner contenu; } afficher(identite([1, 2]));", "[1, 2]\n"},
    {"concaténation de listes", "liste gauche = [1, 2]; liste droite = [3]; liste concatenee = gauche + droite; gauche.ajouter(9); afficher(concatenee); afficher(gauche);", "[1, 2, 3]\n[1, 2, 9]\n"},
    {"méthodes de liste", "liste valeurs = [10, 20, 30]; valeurs.ajouter(40); valeurs.retirer(1); valeurs.modifier(0, 5); afficher(valeurs); afficher(valeurs.taille()); afficher(valeurs.ajouter(50).taille());", "[5, 30, 40]\n3\n4\n"},
    {"méthodes de dictionnaire et taille de tuple", "dictionnaire profil = {\"nom\": \"Ada\"}; profil.ajouter(\"age\", 36); profil.ajouter(\"nom\", \"Grace\"); profil.modifier(\"age\", 37); profil.retirer(\"nom\"); afficher(profil); afficher(profil.taille()); afficher((1, 2, 3).taille());", "{\"age\": 37}\n1\n3\n"},
    {"affectation", "nombre compteur = 1; compteur = 9; afficher(compteur);", "9\n"},
    {"priorite arithmetique", "afficher(1 + 2 * 3); afficher((1 + 2) * 3); afficher(-5);", "7\n9\n-5\n"},
    {"concatenation", "texte messageConcatene = \"Bon\" + \"jour\"; afficher(messageConcatene);", "Bonjour\n"},
    {"comparaisons", "afficher(3 < 5); afficher(5 > 3); afficher(4 == 4); afficher(4 == 5);", "vrai\nvrai\nvrai\nfaux\n"},
    {"operateurs booleens", "afficher(vrai et faux); afficher(vrai ou faux); afficher(non faux); afficher(vrai == vrai);", "faux\nvrai\nvrai\nvrai\n"},
    {"parentheses", "afficher((2 + 3) * (4 + 1));", "25\n"},
    {"si/sinon si/sinon", "nombre valeur = 2; si (valeur == 1) { afficher(\"un\"); } sinon si (valeur == 2) { afficher(\"deux\"); } sinon { afficher(\"autre\"); }", "deux\n"},
    {"conditions imbriquees", "booléen actif = vrai; si (actif) { si (non faux) { afficher(\"ok\"); } }", "ok\n"},
    {"boucle pour exclusive", "nombre total = 0; pour (i allant de 1 à 4) { total = total + i; } afficher(total);", "6\n"},
    {"boucle tant que", "nombre i = 0; tant que (i < 3) { afficher(i); i = i + 1; }", "0\n1\n2\n"},
    {"iteration collections", "liste l = [4, 5]; tuple t = (6, 7); dictionnaire d = {\"a\": 8}; pour (x dans l) { afficher(x); } pour (x dans t) { afficher(x); } pour (k, v dans d) { afficher(k); afficher(v); }", "4\n5\n6\n7\na\n8\n"},
    {"fonction avec parametres", "fonction a(nombre a, texte b) { afficher(a); afficher(b); } a(2, \"3\");", "2\n3\n"},
    {"retour de fonction", "fonction b() { retourner \"OK\"; } afficher(b());", "OK\n"},
    {"affectation avec appel de fonction", "fonction identite(nombre valeur) { retourner valeur; } fonction remplace(nombre valeur) { valeur = identite(valeur); retourner valeur; } afficher(remplace(42));", "42\n"},
    {"evaluation unique dans declaration", "fonction signe(nombre a) { si (a > 0) { afficher(\"Le nombre est positif\"); } sinon si (a < 0) { afficher(\"Le nombre est negatif\"); } sinon { afficher(\"Le nombre est egal a 0 !\"); } } nombre a = signe(1) + 1;", "Le nombre est positif\n"},
    {"pgcd recursif avec permutation des arguments", "fonction pgcd(nombre a, nombre b) { si (b == 0) { retourner a; } si (a < b) { retourner pgcd(b, a); } retourner pgcd(b, a - b); } afficher(pgcd(12, 18));", "6\n"},
};

void run_output_tests()
{
    for (const OutputTest& test : output_tests)
    {
        std::cout << "[TEST] " << test.name << "... ";
        std::string actual = execute_source(test.source);
        require(actual == test.expected,
            "sortie attendue \"" + std::string(test.expected)
            + "\" mais obtenue \"" + actual + "\"");
        std::cout << "OK\n";
    }
}

void run_special_tests()
{
    struct NamedTest
    {
        const char* name;
        std::function<void()> function;
    };

    const std::vector<NamedTest> tests = {
        {"lexer : mots-clefs et fin de fichier", []()
        {
            std::vector<Token> tokens = to_tokens("nombre texte booléen objet vrai faux affichER + - * / ( ) { } ; si sinon identifiant");

            require(tokens.size() >= 20, "nombre de tokens incorrect");
            require(tokens[0].type == TokenType::TYPE_NOMBRE, "mot-clé nombre non reconnu");
            require(tokens[1].type == TokenType::TYPE_TEXTE, "mot-clé texte non reconnu");
            require(tokens[2].type == TokenType::TYPE_BOOLEEN, "mot-clé booléen non reconnu");
            require(tokens[3].type == TokenType::IDENTIFIANT, "objet ne doit plus être un mot-clé");
            require(tokens[4].type == TokenType::VRAI, "mot-clé vrai non reconnu");
            require(tokens[5].type == TokenType::FAUX, "mot-clé faux non reconnu");
            require(tokens[6].type == TokenType::IDENTIFIANT, "affichER doit rester un identifiant");
            require(tokens.back().type == TokenType::FIN_DE_FICHIER, "FIN_DE_FICHIER absent");
        }},
        {"declaration avec type de classe", []()
        {
            Parser parser(to_tokens("couleur ciel = couleur(20, 24, 48);"));
            require(parser.parse().size() == 1, "déclaration avec type de classe non reconnue");
        }},
        {"objet n'est plus un type générique", []()
        {
            require_error("objet ciel = couleur(20, 24, 48);", ExpectedError::runtime);
        }},
        {"lexer : fonction, retourner et virgule", []()
        {
            std::vector<Token> tokens = to_tokens("fonction retourner,");

            require(tokens[0].type == TokenType::FONCTION, "FONCTION non reconnu");
            require(tokens[1].type == TokenType::RETOURNER, "RETOURNER non reconnu");
            require(tokens[2].type == TokenType::VIRGULE, "VIRGULE non reconnue");
            require(tokens[3].type == TokenType::FIN_DE_FICHIER, "fin de fichier absente");
        }},
        {"lexer : délimiteurs de collections", []()
        {
            std::vector<Token> tokens = to_tokens("liste dictionnaire tuple [ ] { : } valeurs.ajouter(1)");

            require(tokens[0].type == TokenType::TYPE_LISTE, "type liste non reconnu");
            require(tokens[1].type == TokenType::TYPE_DICTIONNAIRE, "type dictionnaire non reconnu");
            require(tokens[2].type == TokenType::TYPE_TUPLE, "type tuple non reconnu");
            require(tokens[3].type == TokenType::CROCHET_GAUCHE, "crochet ouvrant non reconnu");
            require(tokens[4].type == TokenType::CROCHET_DROITE, "crochet fermant non reconnu");
            require(tokens[6].type == TokenType::DEUX_POINTS, "deux-points non reconnu");
            require(tokens[9].type == TokenType::POINT, "point d'accès méthode non reconnu");
        }},
        {"erreur lexicale", []()
        {
            try
            {
                (void)to_tokens("texte message = \"non fermé;");
            }
            catch (const LexicalError&)
            {
                return;
            }
            throw std::runtime_error("LexicalError attendu");
        }},
        {"erreur syntaxique", []()
        {
            require_error("nombre x = 1", ExpectedError::syntax);
        }},
        {"variable inconnue", []()
        {
            require_error("afficher(inconnue);", ExpectedError::runtime);
        }},
        {"type incompatible", []()
        {
            require_error("nombre x = \"texte\";", ExpectedError::runtime);
            require_error("liste valeurs = (1, 2);", ExpectedError::runtime);
            require_error("afficher(-[1]);", ExpectedError::runtime);
        }},
        {"erreurs de méthodes de collection", []()
        {
            require_error("liste valeurs = []; valeurs.retirer(0);", ExpectedError::runtime);
            require_error("tuple coordonnees = (1, 2); coordonnees.modifier(0, 3);", ExpectedError::runtime);
            require_error("dictionnaire profil = {}; profil.modifier(\"absent\", 1);", ExpectedError::runtime);
        }},
        {"importer : syntaxe invalide", []()
        {
            require_error("importer 123;", ExpectedError::syntax);
            require_error("importer;", ExpectedError::syntax);
            require_error("importer \"\";", ExpectedError::syntax);
            require_error("importer outils", ExpectedError::syntax);
            require_error("si (vrai) { importer outils; }", ExpectedError::syntax);
        }},
        {"importer : par nom, par chemin et extension", []()
        {
            std::string output = execute_project({
                {"projet/outils.bgt", "afficher(\"chargement\"); nombre valeur = 42;"},
                {"projet/main.bgt", "importer outils; importer \"./outils\"; importer \"./outils.bgt\"; afficher(valeur);"}},
                "projet/main.bgt");
            require(output == "chargement\n42\n", "sortie obtenue \"" + output + "\"");
        }},
        {"importer : sous-dossier, ../ et pile", []()
        {
            std::string output = execute_project({
                {"projet/outils.bgt", "nombre valeur = 21;"},
                {"projet/geometrie/formes.bgt", "importer \"../outils\"; fonction double(nombre x) { retourner x * 2; }"},
                {"projet/voisin.bgt", "afficher(\"voisin\");"},
                {"projet/main.bgt", "importer \"./geometrie/formes\"; importer voisin; afficher(double(valeur));"}},
                "projet/main.bgt");
            require(output == "voisin\n42\n", "sortie obtenue \"" + output + "\"");
        }},
        {"importer : nom accentue", []()
        {
            std::string output = execute_project({
                {"projet/mathématiques.bgt", "nombre deux = 2;"},
                {"projet/main.bgt", "importer mathématiques; afficher(deux);"}},
                "projet/main.bgt");
            require(output == "2\n", "sortie obtenue \"" + output + "\"");
        }},
        {"importer : erreurs", []()
        {
            require_project_error({{"projet/a.bgt", "importer b;"}, {"projet/b.bgt", "importer a;"}}, "projet/a.bgt", "import circulaire");
            require_project_error({{"projet/main.bgt", "importer inexistant;"}}, "projet/main.bgt", "module introuvable");
        }},
        {"importer : bibliotheques natives (libs)", []()
        {
            std::string output = execute_project({
                {"libs/base.bgt", "nombre BASE = 10;"},
                {"libs/maths.bgt", "importer base; fonction dix_fois(nombre x) { retourner x * BASE; }"},
                {"projet/main.bgt", "importer maths; afficher(dix_fois(3));"}},
                "projet/main.bgt");
            require(output == "30\n", "sortie obtenue \"" + output + "\"");

            output = execute_project({
                {"libs/maths.bgt", "afficher(\"libs\");"},
                {"projet/maths.bgt", "afficher(\"local\");"},
                {"projet/main.bgt", "importer maths;"}},
                "projet/main.bgt");
            require(output == "local\n", "le fichier local doit etre prioritaire, sortie obtenue \"" + output + "\"");

            require_project_error({{"libs/maths.bgt", ""}, {"projet/main.bgt", "importer \"./maths\";"}}, "projet/main.bgt", "module introuvable");
        }},
    };

    for (const NamedTest& test : tests)
    {
        std::cout << "[TEST] " << test.name << "... ";
        test.function();
        std::cout << "OK\n";
    }
}
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    try
    {
        run_output_tests();
        run_special_tests();
        std::cout << "Tous les tests unitaires ont reussi.\n";
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
        ++failures;
        std::cout << "ECHEC\n";
        std::cerr << "  " << error.what() << '\n';
        std::cerr << failures << " test(s) en échec.\n";
        return EXIT_FAILURE;
    }
}