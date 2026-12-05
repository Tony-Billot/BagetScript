#pragma once

#include "../expression.hpp"
#include <memory>
#include <vector>

struct TupleExpression : Expression
{
    std::vector<std::unique_ptr<Expression>> elements;
};
