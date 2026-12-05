#pragma once

#include "../expression.hpp"
#include <memory>
#include <vector>

struct ListExpression : Expression
{
    std::vector<std::unique_ptr<Expression>> elements;
};