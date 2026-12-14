#pragma once

#include "../expression.hpp"
#include <memory>
#include <vector>

struct TupleExpression : Expression
{
    TupleExpression() : Expression(ExpressionKind::Tuple) {}

    std::vector<std::unique_ptr<Expression>> elements;
};
