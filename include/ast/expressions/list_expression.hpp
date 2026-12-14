#pragma once

#include "../expression.hpp"
#include <memory>
#include <vector>

struct ListExpression : Expression
{
    ListExpression() : Expression(ExpressionKind::List) {}

    std::vector<std::unique_ptr<Expression>> elements;
};