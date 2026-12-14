#pragma once

#include "../expression.hpp"
#include <string>

struct TextExpression : Expression
{
    TextExpression() : Expression(ExpressionKind::Text) {}

    std::string value;
};