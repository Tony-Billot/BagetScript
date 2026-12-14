#pragma once

#include "ast_node.hpp"

enum class ExpressionKind
{
    Number,
    Text,
    Boolean,
    List,
    Tuple,
    Dictionnaire,
    Unary,
    Binary,
    Identifier,
    FunctionCall
};

struct Expression : ASTNode
{
    explicit Expression(ExpressionKind kind) : kind(kind) {}

    const ExpressionKind kind;
    int line = 0;
    int column = 0;
};