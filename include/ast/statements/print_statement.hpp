#pragma once

#include "../statement.hpp"
#include "../expression.hpp"
#include <memory>

struct PrintStatement : Statement
{
    PrintStatement() : Statement(StatementKind::Print) {}

    std::unique_ptr<Expression> expression;
};