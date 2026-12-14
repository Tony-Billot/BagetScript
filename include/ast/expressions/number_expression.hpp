#pragma once

#include "../expression.hpp"
#include "../../common/fraction.hpp"

struct NumberExpression : Expression
{
    NumberExpression() : Expression(ExpressionKind::Number) {}

    Fraction value;
};