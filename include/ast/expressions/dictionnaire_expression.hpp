#pragma once

#include "../expression.hpp"
#include <memory>
#include <utility>
#include <vector>

struct DictionnaireExpression : Expression
{
    DictionnaireExpression() : Expression(ExpressionKind::Dictionnaire) {}

    std::vector<std::pair<std::unique_ptr<Expression>, std::unique_ptr<Expression>>> entries;
};
