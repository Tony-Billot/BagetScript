#pragma once

#include "../expression.hpp"

struct BooleanExpression : Expression
{
    BooleanExpression() : Expression(ExpressionKind::Boolean) {}

    bool value;
};
