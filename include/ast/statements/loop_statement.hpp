#pragma once

#include "../statement.hpp"
#include "../expression.hpp"
#include <memory>
#include <string>
#include <vector>

struct ForStatement : Statement
{
    ForStatement() : Statement(StatementKind::For) {}

    int line = 1;
    int column = 1;
    bool is_range = false;
    std::string variable;
    std::string second_variable;
    std::unique_ptr<Expression> start;
    std::unique_ptr<Expression> end;
    std::unique_ptr<Expression> iterable;
    std::vector<std::unique_ptr<Statement>> statements;
};

struct WhileStatement : Statement
{
    WhileStatement() : Statement(StatementKind::While) {}

    int line = 1;
    int column = 1;
    std::unique_ptr<Expression> condition;
    std::vector<std::unique_ptr<Statement>> statements;
};
