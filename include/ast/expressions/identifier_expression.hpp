#pragma once

#include "../expression.hpp"
#include <string>

struct IdentifierExpression : Expression
{
    IdentifierExpression() : Expression(ExpressionKind::Identifier) {}

    std::string name;
};