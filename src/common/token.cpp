#include "common/token.hpp"
#include <iostream>

std::string token_type_to_string(TokenType type)
{
    switch (type)
    {
        case TokenType::TYPE_NOMBRE: return "type nombre";
        case TokenType::TYPE_TEXTE: return "type texte";
        case TokenType::TYPE_BOOLEEN: return "type booléen";
        case TokenType::TYPE_LISTE: return "type liste";
        case TokenType::TYPE_DICTIONNAIRE: return "type dictionnaire";
        case TokenType::TYPE_TUPLE: return "type tuple";
        case TokenType::TYPE_OBJET: return "type objet";
        case TokenType::NOMBRE: return "nombre";
        case TokenType::TEXTE: return "texte";
        case TokenType::VRAI: return "vrai";
        case TokenType::FAUX: return "faux";
        case TokenType::LISTE: return "liste";
        case TokenType::DICTIONNAIRE: return "dictionnaire";
        case TokenType::TUPLE: return "tuple";
        case TokenType::IDENTIFIANT: return "identifiant";
        case TokenType::A_POUR_VALEUR: return "'='";
        case TokenType::PLUS: return "'+'";
        case TokenType::MOINS: return "'-'";
        case TokenType::FOIS: return "'*'";
        case TokenType::DIVISE: return "'/'";
        case TokenType::EST_EGAL_A: return "'=='";
        case TokenType::EST_INFERIEUR_A: return "'<'";
        case TokenType::EST_SUPERIEUR_A: return "'>'";
        case TokenType::NON: return "'non'";
        case TokenType::ET: return "'et'";
        case TokenType::OU: return "'ou'";
        case TokenType::PARENTHESE_GAUCHE: return "'('";
        case TokenType::PARENTHESE_DROITE: return "')'";
        case TokenType::ACCOLADE_GAUCHE: return "'{'";
        case TokenType::ACCOLADE_DROITE: return "'}'";
        case TokenType::CROCHET_GAUCHE: return "'['";
        case TokenType::CROCHET_DROITE: return "']'";
        case TokenType::POINT: return "'.'";
        case TokenType::POINT_VIRGULE: return "';'";
        case TokenType::DEUX_POINTS: return "':'";
        case TokenType::AFFICHER: return "'afficher'";
        case TokenType::FONCTION: return "'fonction'";
        case TokenType::VIRGULE: return "','";
        case TokenType::RETOURNER: return "'retourner'";
        case TokenType::SI: return "'si'";
        case TokenType::SINON: return "'sinon'";
        case TokenType::POUR: return "'pour'";
        case TokenType::ALLANT: return "'allant'";
        case TokenType::DE: return "'de'";
        case TokenType::A: return "'à'";
        case TokenType::DANS: return "'dans'";
        case TokenType::TANT: return "'tant'";
        case TokenType::QUE: return "'que'";
        case TokenType::IMPORTER: return "'importer'";
        case TokenType::FIN_DE_FICHIER: return "fin du fichier";
    }

    return "token inconnu";
}

void print_tokens(const std::vector<Token>& tokens)
{
    for (const Token& token : tokens)
    {
        std::cout << token.line << ':' << token.column << ' ' << token_type_to_string(token.type);

        if (!token.valeur.empty())
        {
            std::cout << " \"" << token.valeur << '"';
        }

        std::cout << '\n';
    }
}