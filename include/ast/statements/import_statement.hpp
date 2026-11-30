#pragma once

#include "../statement.hpp"
#include <string>

struct ImportStatement : Statement
{
    std::string module;
    bool is_path = false;
    int line = 0;
    int column = 0;
};