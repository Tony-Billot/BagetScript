#pragma once

#include "../statement.hpp"
#include "../expression.hpp"
#include "common/token.hpp"
#include <memory>
#include <string>

struct Declaration : Statement
{
    Declaration() : Statement(StatementKind::Declaration) {}

    TokenType type;
    std::string class_name;
    std::string name;
    std::unique_ptr<Expression> value;
};