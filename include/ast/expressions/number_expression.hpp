#pragma once

#include "../expression.hpp"
#include "../../common/fraction.hpp"

struct NumberExpression : Expression
{
    Fraction value;
};