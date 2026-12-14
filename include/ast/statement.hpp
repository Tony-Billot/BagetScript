#pragma once

#include "ast_node.hpp"

enum class StatementKind
{
    Declaration,
    Print,
    Assignment,
    If,
    While,
    For,
    Function,
    Return,
    FunctionCall,
    Import
};

struct Statement : ASTNode
{
    explicit Statement(StatementKind kind) : kind(kind) {}

    const StatementKind kind;
};