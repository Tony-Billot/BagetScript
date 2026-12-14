#pragma once

#include "../expression.hpp"

#include <memory>
#include <string>
#include <vector>

struct FunctionCallExpression : Expression
{
    FunctionCallExpression() : Expression(ExpressionKind::FunctionCall) {}

    std::string name;
    std::vector<std::unique_ptr<Expression>> arguments;
    std::unique_ptr<Expression> receiver;
};
