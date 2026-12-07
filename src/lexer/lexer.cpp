#include "lexer/lexer.hpp"
#include <cctype>
#include <map>
#include "common/exceptions.hpp"

static const std::map<char, TokenType> symboles = {
    {'+', TokenType::PLUS},
    {'-', TokenType::MOINS},
    {'*', TokenType::FOIS},
    {'/', TokenType::DIVISE},
    {'(', TokenType::PARENTHESE_GAUCHE},
    {')', TokenType::PARENTHESE_DROITE},
    {'{', TokenType::ACCOLADE_GAUCHE},
    {'}', TokenType::ACCOLADE_DROITE},
    {'[', TokenType::CROCHET_GAUCHE},
    {']', TokenType::CROCHET_DROITE},
    {'.', TokenType::POINT},
    {';', TokenType::POINT_VIRGULE},
    {',', TokenType::VIRGULE},
    {':', TokenType::DEUX_POINTS},
    {'<', TokenType::EST_INFERIEUR_A},
    {'>', TokenType::EST_SUPERIEUR_A}
};

static const std::map<std::string, TokenType> keywords = {
    {"nombre", TokenType::TYPE_NOMBRE},
    {"texte", TokenType::TYPE_TEXTE},
    {"booléen", TokenType::TYPE_BOOLEEN},
    {"liste", TokenType::TYPE_LISTE},
    {"dictionnaire", TokenType::TYPE_DICTIONNAIRE},
    {"tuple", TokenType::TYPE_TUPLE},
    {"objet", TokenType::TYPE_OBJET},
    {"vrai", TokenType::VRAI},
    {"faux", TokenType::FAUX},
    {"non", TokenType::NON},
    {"et", TokenType::ET},
    {"ou", TokenType::OU},
    {"afficher", TokenType::AFFICHER},
    {"si", TokenType::SI},
    {"sinon", TokenType::SINON},
    {"pour", TokenType::POUR},
    {"allant", TokenType::ALLANT},
    {"de", TokenType::DE},
    {"à", TokenType::A},
    {"dans", TokenType::DANS},
    {"tant", TokenType::TANT},
    {"que", TokenType::QUE},
    {"fonction", TokenType::FONCTION},
    {"retourner", TokenType::RETOURNER},
    {"importer", TokenType::IMPORTER}
};

std::vector<Token> to_tokens(const std::string& source)
{
    std::vector<Token> tokens;
    int position = 0;
    int line = 1;
    int column = 1;

    auto is_end = [&]() -> bool
    {
        return position >= static_cast<int>(source.size());
    };

    auto peek = [&]() -> unsigned char
    {
        return static_cast<unsigned char>(source[position]);
    };

    auto advance = [&]() -> char
    {
        char current_char = source[position];
        position++;

        if (current_char == '\n')
        {
            line++;
            column = 1;
        }
        else
        {
            column++;
        }

        return current_char;
    };

    auto is_letter = [](unsigned char c) -> bool
    {
        return std::isalpha(c) || c == '_' || c >= 128;
    };

    while (!is_end())
    {
        unsigned char current_char = peek();

        int start_line = line;
        int start_column = column;

        if (std::isspace(current_char))
        {
            advance();
        }

        
        else if (current_char == '/' && position + 1 < static_cast<int>(source.size()) && source[position + 1] == '/')
        {
            while (!is_end() && peek() != '\n')
            {
                advance();
            }
        }

        else if (current_char == '/' && position + 1 < static_cast<int>(source.size()) && source[position + 1] == '*')
        {
            advance();
            advance();
            while (!is_end() && !(peek() == '*' && position + 1 < static_cast<int>(source.size()) && source[position + 1] == '/'))
            {
                advance();
            }
            if (is_end())
            {
                throw SyntaxError("commentaire '/*' non fermé", start_line, start_column);
            }
            advance();
            advance();
        }

        else if (current_char == '=')
        {
            advance();
            if (peek() == '=')
            {
                advance();
                tokens.push_back({TokenType::EST_EGAL_A, "==", start_line, start_column});
            }
            else
                tokens.push_back({TokenType::A_POUR_VALEUR, "=", start_line, start_column});
        }

        else if (symboles.find(current_char) != symboles.end())
        {
            advance();
            tokens.push_back({symboles.at(current_char), std::string(1, current_char), start_line, start_column});
        }

        else if (is_letter(current_char))
        {
            std::string word;

            while (!is_end() && (is_letter(peek()) || std::isdigit(peek())))
            {
                word += advance();
            }

            auto keyword = keywords.find(word);
            TokenType type = (keyword != keywords.end()) ? keyword->second : TokenType::IDENTIFIANT;

            tokens.push_back({type, word, start_line, start_column});
        }

        else if (std::isdigit(current_char))
        {
            std::string nombre;
            bool has_dot = false;

            while (!is_end() && (std::isdigit(peek()) || (peek() == '.' && !has_dot)))
            {
                if (peek() == '.')
                {
                    has_dot = true;
                }

                nombre += advance();
            }

            tokens.push_back({TokenType::NOMBRE, nombre, start_line, start_column});
        }

        else if (current_char == '"')
        {
            advance();
            std::string texte;

            while (!is_end() && peek() != '"')
            {
                texte += advance();
            }

            if (is_end())
            {
                throw LexicalError("texte non fermé (guillemet manquant)", start_line, start_column);
            }

            advance();
            tokens.push_back({TokenType::TEXTE, texte, start_line, start_column});
        }

        else
        {
            throw LexicalError("caractère inattendu '" + std::string(1, current_char) + "'", start_line, start_column);
        }
    }

    tokens.push_back({TokenType::FIN_DE_FICHIER, "", line, column});
    return tokens;
}