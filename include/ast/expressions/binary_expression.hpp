#pragma once

#include "../expression.hpp"
#include "common/token.hpp"
#include <memory>

struct BinaryExpression : Expression
{
    BinaryExpression() : Expression(ExpressionKind::Binary) {}

    std::unique_ptr<Expression> left;
    TokenType operation;
    std::unique_ptr<Expression> right;
};