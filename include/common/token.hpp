#pragma once
#include <string>
#include <vector>

enum class TokenType {

    // Types de données
    TYPE_NOMBRE, // Nombre
    TYPE_TEXTE, // Chaine de caractères
    TYPE_BOOLEEN, // Booléens
    TYPE_OBJET,

    TYPE_LISTE, // Listes
    TYPE_DICTIONNAIRE, // Dictionnaires
    TYPE_TUPLE, // Tuples

    // Données en mémoire
    NOMBRE,
    TEXTE,
    VRAI,
    FAUX,
    LISTE,
    DICTIONNAIRE,
    TUPLE,

    // Idenfitiants
    IDENTIFIANT,

    // Opérateurs de base
    A_POUR_VALEUR,
    PLUS,
    MOINS,
    FOIS,
    DIVISE,

    // Délimiteurs, parenthèses, etc.
    PARENTHESE_GAUCHE,
    PARENTHESE_DROITE,
    ACCOLADE_GAUCHE,
    ACCOLADE_DROITE,
    CROCHET_GAUCHE,
    CROCHET_DROITE,
    POINT,
    POINT_VIRGULE,
    VIRGULE,
    DEUX_POINTS,

    // Instructions conditionnelles
    SI,
    SINON,
    POUR,
    ALLANT,
    DE,
    A,
    DANS,
    TANT,
    QUE,

    // Instructions d'affichage
    AFFICHER,

    // Opérateurs booléens
    EST_EGAL_A,
    EST_INFERIEUR_A,
    EST_SUPERIEUR_A,
    NON,
    ET,
    OU,

    // Mots réservés pour les fonctions
    FONCTION,
    RETOURNER,

    // Mots réservés pour l'importation de fichiers
    IMPORTER,

    // Fin de fichier
    FIN_DE_FICHIER
};


struct Token
{
    TokenType type;
    std::string valeur;
    int line;
    int column;
};

std::string token_type_to_string(TokenType type);
void print_tokens(const std::vector<Token>& tokens);