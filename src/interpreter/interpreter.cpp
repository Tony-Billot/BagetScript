#include "interpreter/interpreter.hpp"
#include "ast/expressions/identifier_expression.hpp"
#include "ast/expressions/number_expression.hpp"
#include "ast/expressions/text_expression.hpp"
#include "ast/expressions/boolean_expression.hpp"
#include "ast/expressions/dictionnaire_expression.hpp"
#include "ast/expressions/list_expression.hpp"
#include "ast/expressions/tuple_expression.hpp"
#include "common/exceptions.hpp"
#include <charconv>
#include <fstream>
#include <iostream>
#include <iterator>
#include <cstdlib>
#include <stdexcept>
#include "ast/expressions/binary_expression.hpp"
#include "ast/expressions/unary_expression.hpp"
#include "ast/statements/if_statement.hpp"
#include "ast/statements/function.hpp"
#include "ast/expressions/function_call_expression.hpp"
#include <algorithm>
#include <vector>
#include "parser/parser.hpp"
#include "lexer/lexer.hpp"

static std::string en_texte(const Interpreter::Value& value);
static bool is_of_type(const Interpreter::Value& value, TokenType type, const std::string& class_name = "")
{
    switch (type)
    {
        case TokenType::TYPE_NOMBRE:
            return std::get_if<Fraction>(&value) != nullptr;
        case TokenType::TYPE_TEXTE:
            return std::get_if<std::string>(&value) != nullptr;
        case TokenType::TYPE_BOOLEEN:
            return std::get_if<bool>(&value) != nullptr;
        case TokenType::TYPE_LISTE:
            return std::get_if<std::shared_ptr<ListRuntimeValue>>(&value) != nullptr;
        case TokenType::TYPE_TUPLE:
            return std::get_if<std::shared_ptr<TupleRuntimeValue>>(&value) != nullptr;
        case TokenType::TYPE_DICTIONNAIRE:
            return std::get_if<std::shared_ptr<DictionnaireRuntimeValue>>(&value) != nullptr;
        case TokenType::TYPE_OBJET:
        {
            const auto* object = std::get_if<std::shared_ptr<NativeObject>>(&value);
            return object && *object && (class_name.empty() || (*object)->classe == class_name);
        }
        default:
            return false;
    }
}

static bool is_true(const Interpreter::Value& value)
{
    const auto* boolean = std::get_if<bool>(&value);
    return boolean && *boolean;
}

static bool is_valid_dictionary_key(const Interpreter::Value& value)
{
    if (std::get_if<Fraction>(&value) || std::get_if<std::string>(&value) || std::get_if<bool>(&value))
    {
        return true;
    }

    const auto* tuple = std::get_if<std::shared_ptr<TupleRuntimeValue>>(&value);
    if (!tuple)
        return false;

    if (!*tuple) {
        return false;
    }

    return std::all_of((*tuple)->elements.begin(), (*tuple)->elements.end(), is_valid_dictionary_key);
}

static bool dictionary_keys_equal(const Interpreter::Value& left, const Interpreter::Value& right)
{
    if (left.index() != right.index())
        return false;

    if (const auto* left_number = std::get_if<Fraction>(&left))
        return *left_number == *std::get_if<Fraction>(&right);
    if (const auto* left_text = std::get_if<std::string>(&left))
        return *left_text == *std::get_if<std::string>(&right);
    if (const auto* left_boolean = std::get_if<bool>(&left))
        return *left_boolean == *std::get_if<bool>(&right);
    if (const auto* left_tuple = std::get_if<std::shared_ptr<TupleRuntimeValue>>(&left))
    {
        const auto& right_tuple = *std::get_if<std::shared_ptr<TupleRuntimeValue>>(&right);
        if (!*left_tuple || !right_tuple)
            return *left_tuple == right_tuple;
        if ((*left_tuple)->elements.size() != right_tuple->elements.size())
            return false;
        for (size_t index = 0; index < (*left_tuple)->elements.size(); ++index)
        {
            if (!dictionary_keys_equal((*left_tuple)->elements[index], right_tuple->elements[index]))
                return false;
        }
        return true;
    }
    return false;
}

void Interpreter::execute(std::unique_ptr<Statement> statement)
{
    switch (statement->kind)
    {
        case StatementKind::Import:
            execute_import(*static_cast<const ImportStatement*>(statement.get()));
            return;
        case StatementKind::Function:
            execute(std::unique_ptr<FunctionStatement>(static_cast<FunctionStatement*>(statement.release())));
            return;
        case StatementKind::Return:
        {
            const auto* return_statement = static_cast<const ReturnStatement*>(statement.get());
            throw RuntimeError("instruction 'retourner' hors d'une fonction", return_statement->value->line, return_statement->value->column);
        }
        case StatementKind::Declaration:
        case StatementKind::Print:
        case StatementKind::Assignment:
        case StatementKind::If:
        case StatementKind::While:
        case StatementKind::For:
        case StatementKind::FunctionCall:
            break;
    }

    (void)execute_statement(*statement);
}

Interpreter::Value Interpreter::evaluate(const Expression& expression)
{
    switch (expression.kind)
    {
        case ExpressionKind::Number:
            return evaluate_number(static_cast<const NumberExpression&>(expression));
        case ExpressionKind::Text:
            return evaluate_text(static_cast<const TextExpression&>(expression));
        case ExpressionKind::Boolean:
            return evaluate_boolean(static_cast<const BooleanExpression&>(expression));
        case ExpressionKind::List:
            return evaluate_list(static_cast<const ListExpression&>(expression));
        case ExpressionKind::Tuple:
            return evaluate_tuple(static_cast<const TupleExpression&>(expression));
        case ExpressionKind::Dictionnaire:
            return evaluate_dictionary(static_cast<const DictionnaireExpression&>(expression));
        case ExpressionKind::Unary:
            return evaluate_unary(static_cast<const UnaryExpression&>(expression));
        case ExpressionKind::Binary:
            return evaluate_binary(static_cast<const BinaryExpression&>(expression));
        case ExpressionKind::Identifier:
            return evaluate_identifier(static_cast<const IdentifierExpression&>(expression));
        case ExpressionKind::FunctionCall:
            return evaluate_function_call(static_cast<const FunctionCallExpression&>(expression));
    }

    throw RuntimeError("expression inconnue", expression.line, expression.column);
}

Interpreter::Value Interpreter::evaluate_number(const NumberExpression& number)
{
    return number.value;
}

Interpreter::Value Interpreter::evaluate_text(const TextExpression& text)
{
    return text.value;
}

Interpreter::Value Interpreter::evaluate_boolean(const BooleanExpression& boolean)
{
    return boolean.value;
}

std::vector<Interpreter::Value> Interpreter::evaluate_elements(
    const std::vector<std::unique_ptr<Expression>>& elements)
{
    std::vector<Value> values;
    values.reserve(elements.size());
    for (const auto& element : elements)
        values.push_back(evaluate(*element));
    return values;
}

Interpreter::Value Interpreter::evaluate_list(const ListExpression& list)
{
    auto value = std::make_shared<ListRuntimeValue>();
    value->elements = evaluate_elements(list.elements);
    return value;
}

Interpreter::Value Interpreter::evaluate_tuple(const TupleExpression& tuple)
{
    auto value = std::make_shared<TupleRuntimeValue>();
    value->elements = evaluate_elements(tuple.elements);
    return value;
}

Interpreter::Value Interpreter::evaluate_dictionary(const DictionnaireExpression& dictionary)
{
    auto value = std::make_shared<DictionnaireRuntimeValue>();
    value->entries.reserve(dictionary.entries.size());
    for (const auto& entry : dictionary.entries)
    {
        Value key = evaluate(*entry.first);
        if (!is_valid_dictionary_key(key))
            throw RuntimeError("clé de dictionnaire non autorisée", entry.first->line, entry.first->column);

        Value item = evaluate(*entry.second);
        auto existing_entry = std::find_if(
            value->entries.begin(),
            value->entries.end(),
            [&](const auto& existing) { return dictionary_keys_equal(existing.first, key); });
        if (existing_entry == value->entries.end())
            value->entries.emplace_back(std::move(key), std::move(item));
        else
            existing_entry->second = std::move(item);
    }
    return value;
}

Interpreter::Value Interpreter::evaluate_unary(const UnaryExpression& unary)
{
    Value value = evaluate(*unary.value);

    if (unary.operation == TokenType::MOINS)
    {
        if (const auto* text = std::get_if<std::string>(&value))
        {
            std::string reversed = *text;
            std::reverse(reversed.begin(), reversed.end());
            return reversed;
        }
        if (const auto* number = std::get_if<Fraction>(&value))
            return -*number;
        throw RuntimeError("l'opérateur '-' attend un nombre ou un texte", unary.line, unary.column);
    }

    if (unary.operation == TokenType::NON)
    {
        const auto* boolean = std::get_if<bool>(&value);
        if (!boolean)
            throw RuntimeError("l'opérateur 'non' attend un booléen", unary.line, unary.column);
        return !*boolean;
    }

    throw RuntimeError("opérateur unaire inconnu", unary.line, unary.column);
}

Interpreter::Value Interpreter::evaluate_binary(const BinaryExpression& binary)
{
    Value left = evaluate(*binary.left);
    Value right = evaluate(*binary.right);

    const auto* left_text = std::get_if<std::string>(&left);
    const auto* right_text = std::get_if<std::string>(&right);
    if (binary.operation == TokenType::PLUS && (left_text || right_text))
        return en_texte(left) + en_texte(right);

    if (std::get_if<Fraction>(&left) && std::get_if<Fraction>(&right))
        return evaluate_binary_number(binary, left, right);
    if (left_text && right_text)
        return evaluate_binary_text(binary, left, right);
    if (std::get_if<bool>(&left) && std::get_if<bool>(&right))
        return evaluate_binary_boolean(binary, left, right);
    if (binary.operation == TokenType::PLUS
        && std::get_if<std::shared_ptr<ListRuntimeValue>>(&left)
        && std::get_if<std::shared_ptr<ListRuntimeValue>>(&right))
        return evaluate_binary_list(binary, left, right);

    throw RuntimeError("opérandes incompatibles pour l'opération binaire", binary.line, binary.column);
}

Interpreter::Value Interpreter::evaluate_binary_number(const BinaryExpression& binary, const Value& left, const Value& right)
{
    const Fraction& left_number = *std::get_if<Fraction>(&left);
    const Fraction& right_number = *std::get_if<Fraction>(&right);

    switch (binary.operation)
    {
        case TokenType::PLUS:
            return left_number + right_number;
        case TokenType::MOINS:
            return left_number - right_number;
        case TokenType::FOIS:
            return left_number * right_number;
        case TokenType::DIVISE:
            if (right_number == Fraction(0))
                return Value(Fraction(12));
            return left_number / right_number;
        case TokenType::EST_EGAL_A:
            return left_number == right_number;
        case TokenType::EST_INFERIEUR_A:
            return left_number < right_number;
        case TokenType::EST_SUPERIEUR_A:
            return left_number > right_number;
        default:
            throw RuntimeError("opérateur inconnu pour les nombres", binary.line, binary.column);
    }
}

Interpreter::Value Interpreter::evaluate_binary_text(const BinaryExpression& binary, const Value& left, const Value& right)
{
    const std::string& left_text = *std::get_if<std::string>(&left);
    const std::string& right_text = *std::get_if<std::string>(&right);

    if (binary.operation == TokenType::PLUS)
        return left_text + right_text;
    if (binary.operation == TokenType::EST_EGAL_A)
        return left_text == right_text;
    throw RuntimeError("opérateur inconnu pour les textes", binary.line, binary.column);
}

Interpreter::Value Interpreter::evaluate_binary_boolean(const BinaryExpression& binary, const Value& left, const Value& right)
{
    const bool left_bool = *std::get_if<bool>(&left);
    const bool right_bool = *std::get_if<bool>(&right);

    if (binary.operation == TokenType::ET)
        return left_bool && right_bool;
    if (binary.operation == TokenType::OU)
        return left_bool || right_bool;
    if (binary.operation == TokenType::EST_EGAL_A)
        return left_bool == right_bool;
    throw RuntimeError("opérateur inconnu pour les booléens", binary.line, binary.column);
}

Interpreter::Value Interpreter::evaluate_binary_list(const BinaryExpression& binary, const Value& left, const Value& right)
{
    const auto& left_list = *std::get_if<std::shared_ptr<ListRuntimeValue>>(&left);
    const auto& right_list = *std::get_if<std::shared_ptr<ListRuntimeValue>>(&right);
    if (!left_list || !right_list)
        throw RuntimeError("liste invalide pour la concaténation", binary.line, binary.column);

    auto result = std::make_shared<ListRuntimeValue>();
    result->elements.reserve(left_list->elements.size() + right_list->elements.size());
    result->elements.insert(result->elements.end(), left_list->elements.begin(), left_list->elements.end());
    result->elements.insert(result->elements.end(), right_list->elements.begin(), right_list->elements.end());
    return result;
}

Interpreter::Value Interpreter::evaluate_identifier(const IdentifierExpression& identifier)
{
    const auto variable = variables.find(identifier.name);
    if (variable == variables.end())
        throw RuntimeError("variable inconnue '" + identifier.name + "'", identifier.line, identifier.column);
    return variable->second;
}

Interpreter::Value Interpreter::evaluate_function_call(const FunctionCallExpression& call)
{
    if (call.receiver)
    {
        Value receiver = evaluate(*call.receiver);
        return execute_collection_method(call, std::move(receiver));
    }
    return execute_function(call);
}

Interpreter::Value Interpreter::execute_collection_method(const FunctionCallExpression& call, Value receiver)
{
    auto require_argument_count = [&](size_t expected)
    {
        if (call.arguments.size() != expected)
        {
            throw RuntimeError(
                "nombre d'arguments incorrect pour la méthode '" + call.name + "'",
                call.line,
                call.column);
        }
    };

    if (const auto* object = std::get_if<std::shared_ptr<NativeObject>>(&receiver))
    {
        const auto method = native_methods.find((*object)->classe + "." + call.name);
        if (method == native_methods.end())
        {
            throw RuntimeError("méthode inconnue '" + call.name + "' pour un objet " + (*object)->classe, call.line, call.column);
        }
        return call_native(method->second, call, &receiver);
    }

    if (call.name == "taille")
    {
        require_argument_count(0);
        if (const auto* list = std::get_if<std::shared_ptr<ListRuntimeValue>>(&receiver))
        {
            if (!*list)
                throw RuntimeError("liste invalide", call.line, call.column);
            return Fraction(static_cast<double>((*list)->elements.size()));
        }
        if (const auto* tuple = std::get_if<std::shared_ptr<TupleRuntimeValue>>(&receiver))
        {
            if (!*tuple)
                throw RuntimeError("tuple invalide", call.line, call.column);
            return Fraction(static_cast<double>((*tuple)->elements.size()));
        }
        if (const auto* dictionary = std::get_if<std::shared_ptr<DictionnaireRuntimeValue>>(&receiver))
        {
            if (!*dictionary)
                throw RuntimeError("dictionnaire invalide", call.line, call.column);
            return Fraction(static_cast<double>((*dictionary)->entries.size()));
        }
        throw RuntimeError("méthode 'taille' réservée aux collections", call.line, call.column);
    }

    
    if (call.name == "obtenir")
    {
        require_argument_count(1);
        Value key = evaluate(*call.arguments[0]);

        if (const auto* dictionary = std::get_if<std::shared_ptr<DictionnaireRuntimeValue>>(&receiver))
        {
            for (const auto& entry : (*dictionary)->entries)
            {
                if (dictionary_keys_equal(entry.first, key))
                    return entry.second;
            }
            throw RuntimeError("clé de dictionnaire introuvable", call.arguments[0]->line, call.arguments[0]->column);
        }

        const std::vector<Value>* elements = nullptr;
        if (const auto* list = std::get_if<std::shared_ptr<ListRuntimeValue>>(&receiver))
            elements = &(*list)->elements;
        else if (const auto* tuple = std::get_if<std::shared_ptr<TupleRuntimeValue>>(&receiver))
            elements = &(*tuple)->elements;
        else
            throw RuntimeError("méthode 'obtenir' réservée aux collections", call.line, call.column);

        const auto* index = std::get_if<Fraction>(&key);
        if (!index || index->den != 1 || index->num < 0 || index->num >= static_cast<long long>(elements->size()))
        {
            throw RuntimeError("indice hors limites", call.arguments[0]->line, call.arguments[0]->column);
        }
        return (*elements)[static_cast<size_t>(index->num)];
    }

    if (const auto* list_value = std::get_if<std::shared_ptr<ListRuntimeValue>>(&receiver))
    {
        const auto& list = *list_value;
        if (!list)
            throw RuntimeError("liste invalide", call.line, call.column);

        if (call.name == "ajouter")
        {
            require_argument_count(1);
            list->elements.push_back(evaluate(*call.arguments[0]));
            return list;
        }

        if (call.name == "retirer" || call.name == "modifier")
        {
            require_argument_count(call.name == "retirer" ? 1 : 2);
            Value index_value = evaluate(*call.arguments[0]);
            const auto* index_number = std::get_if<Fraction>(&index_value);
            if (!index_number)
            {
                throw RuntimeError("l'indice doit être un nombre entier", call.line, call.column);
            }

            Fraction numeric_index = *index_number;
            if (numeric_index.den != 1 || numeric_index.num < 0 || numeric_index.num >= static_cast<long long>(list->elements.size()))
            {
                throw RuntimeError("indice de liste hors limites", call.line, call.column);
            }

            size_t index = static_cast<size_t>(numeric_index.num);
            if (call.name == "retirer")
            {
                list->elements.erase(list->elements.begin() + index);
                return list;
            }

            list->elements[index] = evaluate(*call.arguments[1]);
            return list;
        }

        throw RuntimeError("méthode de liste inconnue '" + call.name + "'", call.line, call.column);
    }

    if (const auto* dictionary_value = std::get_if<std::shared_ptr<DictionnaireRuntimeValue>>(&receiver))
    {
        const auto& dictionary = *dictionary_value;
        if (!dictionary)
            throw RuntimeError("dictionnaire invalide", call.line, call.column);

        auto find_entry = [&](const Value& key)
        {
            return std::find_if(
                dictionary->entries.begin(),
                dictionary->entries.end(),
                [&](const auto& entry) { return dictionary_keys_equal(entry.first, key); });
        };

        if (call.name == "ajouter" || call.name == "modifier")
        {
            require_argument_count(2);
            Value key = evaluate(*call.arguments[0]);
            if (!is_valid_dictionary_key(key))
            {
                throw RuntimeError("clé de dictionnaire non autorisée", call.arguments[0]->line, call.arguments[0]->column);
            }
            Value value = evaluate(*call.arguments[1]);
            auto entry = find_entry(key);

            if (call.name == "modifier" && entry == dictionary->entries.end())
            {
                throw RuntimeError("clé de dictionnaire introuvable", call.arguments[0]->line, call.arguments[0]->column);
            }
            if (entry == dictionary->entries.end())
                dictionary->entries.emplace_back(std::move(key), std::move(value));
            else
                entry->second = std::move(value);
            return dictionary;
        }

        if (call.name == "retirer")
        {
            require_argument_count(1);
            Value key = evaluate(*call.arguments[0]);
            if (!is_valid_dictionary_key(key))
            {
                throw RuntimeError("clé de dictionnaire non autorisée", call.arguments[0]->line, call.arguments[0]->column);
            }
            auto entry = find_entry(key);
            if (entry == dictionary->entries.end())
            {
                throw RuntimeError("clé de dictionnaire introuvable", call.arguments[0]->line, call.arguments[0]->column);
            }
            dictionary->entries.erase(entry);
            return dictionary;
        }

        throw RuntimeError("méthode de dictionnaire inconnue '" + call.name + "'", call.line, call.column);
    }

    if (const auto* tuple = std::get_if<std::shared_ptr<TupleRuntimeValue>>(&receiver))
    {
        if (!*tuple)
            throw RuntimeError("tuple invalide", call.line, call.column);
        throw RuntimeError("les tuples sont immuables et ne prennent en charge que 'taille'", call.line, call.column);
    }

    throw RuntimeError("méthode réservée aux collections", call.line, call.column);
}

static std::string format_number(double value)
{
    char buffer[400];
    auto result = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::fixed);
    return std::string(buffer, result.ptr);
}

static std::string format_number(Fraction value)
{
    return format_number(static_cast<double>(value));
}

template <typename Range, typename FormatElement>
static std::string join(const Range& values, FormatElement format_element)
{
    std::string result;
    bool first = true;
    for (const auto& value : values)
    {
        if (!first)
            result += ", ";
        result += format_element(value);
        first = false;
    }
    return result;
}

static std::string format_value(const Interpreter::Value& value)
{
    if (const auto* number = std::get_if<Fraction>(&value))
        return format_number(*number);
    if (const auto* text = std::get_if<std::string>(&value))
    {
        std::string formatted = "\"";
        for (char character : *text)
        {
            if (character == '\\' || character == '"')
                formatted += '\\';
            formatted += character;
        }
        return formatted + '"';
    }
    if (const auto* boolean = std::get_if<bool>(&value))
        return *boolean ? "vrai" : "faux";
    if (const auto* list = std::get_if<std::shared_ptr<ListRuntimeValue>>(&value))
        return "[" + join((*list)->elements, [](const auto& element) { return format_value(element); }) + "]";
    if (const auto* tuple = std::get_if<std::shared_ptr<TupleRuntimeValue>>(&value))
    {
        const auto& elements = (*tuple)->elements;
        std::string formatted = "(" + join(elements, [](const auto& element) { return format_value(element); });
        if (elements.size() == 1)
            formatted += ',';
        return formatted + ")";
    }
    if (const auto* dictionary = std::get_if<std::shared_ptr<DictionnaireRuntimeValue>>(&value))
        return "{" + join((*dictionary)->entries, [](const auto& entry) {
            return format_value(entry.first) + ": " + format_value(entry.second);
        }) + "}";
    if (const auto* object = std::get_if<std::shared_ptr<NativeObject>>(&value))
    {
        return "<" + (*object)->classe + ">";
    }
    throw std::logic_error("type de valeur inconnu pour l'affichage");
}

static std::string en_texte(const Interpreter::Value& value)
{
    if (const auto* text = std::get_if<std::string>(&value))
        return *text;
    return format_value(value);
}

void Interpreter::execute(const Declaration& declaration)
{
    Value value = evaluate(*declaration.value);

    if (!is_of_type(value, declaration.type, declaration.class_name))
    {
        throw RuntimeError("type de valeur incompatible pour la déclaration de '" + declaration.name + "'", declaration.value->line, declaration.value->column);
    }
    variables[declaration.name] = value;
}

void Interpreter::execute(const Assignment& assignment)
{
    if (variables.find(assignment.name) == variables.end())
    {
        throw RuntimeError("variable inconnue '" + assignment.name + "'", assignment.value->line, assignment.value->column);
    }

    Value value = evaluate(*assignment.value);
    auto variable = variables.find(assignment.name);
    if (variable == variables.end())
    {
        throw RuntimeError("variable inconnue '" + assignment.name + "'", assignment.value->line, assignment.value->column);
    }

    if (variable->second.index() != value.index())
    {
        throw RuntimeError("type de valeur incompatible pour la variable '" + assignment.name + "'", assignment.value->line, assignment.value->column);
    }

    const auto* existing_object = std::get_if<std::shared_ptr<NativeObject>>(&variable->second);
    const auto* assigned_object = std::get_if<std::shared_ptr<NativeObject>>(&value);
    if (existing_object && assigned_object && *existing_object && *assigned_object
        && (*existing_object)->classe != (*assigned_object)->classe)
    {
        throw RuntimeError("type de valeur incompatible pour la variable '" + assignment.name + "'", assignment.value->line, assignment.value->column);
    }

    variable->second = value;
}

std::optional<Interpreter::Value> Interpreter::execute_statement(const Statement& statement)
{
    switch (statement.kind)
    {
        case StatementKind::Declaration:
            execute(static_cast<const Declaration&>(statement));
            return std::nullopt;
        case StatementKind::Print:
            execute(static_cast<const PrintStatement&>(statement));
            return std::nullopt;
        case StatementKind::Assignment:
            execute(static_cast<const Assignment&>(statement));
            return std::nullopt;
        case StatementKind::If:
            return execute_if(static_cast<const IfStatement&>(statement));
        case StatementKind::While:
            return execute_while(static_cast<const WhileStatement&>(statement));
        case StatementKind::For:
            return execute_for(static_cast<const ForStatement&>(statement));
        case StatementKind::Return:
            return execute_return(static_cast<const ReturnStatement&>(statement));
        case StatementKind::FunctionCall:
            return execute_function_call(static_cast<const FunctionCallStatement&>(statement));
        case StatementKind::Function:
        case StatementKind::Import:
            break;
    }

    throw RuntimeError("instruction inconnue", 1, 1);
}

std::optional<Interpreter::Value> Interpreter::execute_if(const IfStatement& conditional)
{
    if (is_true(evaluate(*conditional.condition)))
        return execute_block(conditional.statements);
    for (const ElseIfBranch& branch : conditional.else_if_branches)
    {
        if (is_true(evaluate(*branch.condition)))
            return execute_block(branch.statements);
    }
    return execute_block(conditional.else_statements);
}

std::optional<Interpreter::Value> Interpreter::execute_while(const WhileStatement& loop)
{
    while (is_true(evaluate(*loop.condition)))
    {
        if (auto returned = execute_block(loop.statements))
            return returned;
    }
    return std::nullopt;
}

std::optional<Interpreter::Value> Interpreter::execute_for(const ForStatement& loop)
{
    if (loop.is_range)
    {
        Value start_value = evaluate(*loop.start);
        Value end_value = evaluate(*loop.end);
        const auto* start_number = std::get_if<Fraction>(&start_value);
        const auto* end_number = std::get_if<Fraction>(&end_value);
        if (!start_number || !end_number)
            throw RuntimeError("les bornes de 'allant de' doivent être des nombres entiers", loop.line, loop.column);
        Fraction start = *start_number;
        Fraction end = *end_number;
        if (start.den != 1 || end.den != 1)
            throw RuntimeError("les bornes de 'allant de' doivent être des nombres entiers", loop.line, loop.column);
        for (Fraction value = start; value < end; value = value + Fraction(1))
        {
            Fraction next = value + Fraction(1);
            if (next == value)
                throw RuntimeError("plage trop grande pour être parcourue", loop.line, loop.column);
            variables[loop.variable] = value;
            if (auto returned = execute_block(loop.statements))
                return returned;
        }
    }
    else
    {
        Value iterable = evaluate(*loop.iterable);
        std::vector<Value> values;
        std::vector<std::pair<Value, Value>> entries;
        const auto* dictionary = std::get_if<std::shared_ptr<DictionnaireRuntimeValue>>(&iterable);
        bool is_dictionary = dictionary != nullptr;
        if (const auto* list = std::get_if<std::shared_ptr<ListRuntimeValue>>(&iterable))
            values = (*list)->elements;
        else if (const auto* tuple = std::get_if<std::shared_ptr<TupleRuntimeValue>>(&iterable))
            values = (*tuple)->elements;
        else if (dictionary)
            entries = (*dictionary)->entries;
        else
            throw RuntimeError("'dans' attend une liste, un tuple ou un dictionnaire", loop.line, loop.column);

        if (is_dictionary && loop.second_variable.empty())
            throw RuntimeError("un dictionnaire exige deux variables dans la boucle 'pour'", loop.line, loop.column);
        if (!is_dictionary && !loop.second_variable.empty())
            throw RuntimeError("deux variables sont réservées aux dictionnaires", loop.line, loop.column);
        if (!is_dictionary)
        {
            for (const Value& value : values)
            {
                variables[loop.variable] = value;
                if (auto returned = execute_block(loop.statements))
                    return returned;
            }
        }
        else
        {
            for (const auto& entry : entries)
            {
                variables[loop.variable] = entry.first;
                variables[loop.second_variable] = entry.second;
                if (auto returned = execute_block(loop.statements))
                    return returned;
            }
        }
    }
    return std::nullopt;
}

std::optional<Interpreter::Value> Interpreter::execute_return(const ReturnStatement& statement)
{
    return evaluate(*statement.value);
}

std::optional<Interpreter::Value> Interpreter::execute_function_call(const FunctionCallStatement& statement)
{
    (void)evaluate(*statement.call);
    return std::nullopt;
}

std::optional<Interpreter::Value> Interpreter::execute_block(const std::vector<std::unique_ptr<Statement>>& statements)
{
    for (const auto& statement : statements)
    {
        std::optional<Value> returned = execute_statement(*statement);
        if (returned.has_value())
        {
            return returned;
        }
    }
    return std::nullopt;
}

void Interpreter::execute(std::unique_ptr<FunctionStatement> statement)
{
    const std::string& name = statement->name;
    if (functions.find(name) != functions.end() || native_functions.find(name) != native_functions.end())
    {
        throw RuntimeError("fonction deja declaree '" + name + "'", 1, 1);
    }

    functions[name] = std::move(statement);
}

Interpreter::Value Interpreter::execute_function(const FunctionCallExpression& call)
{

    if (call.name == "globale")
    {
        if (global_names.empty())
            throw RuntimeError("'globale' ne peut être utilisée que dans une fonction", call.line, call.column);

        for (const auto& argument : call.arguments)
        {
            if (argument->kind != ExpressionKind::Identifier)
                throw RuntimeError("'globale' attend des noms de variables", argument->line, argument->column);
            const auto* identifier = static_cast<const IdentifierExpression*>(argument.get());
            if (variables.find(identifier->name) == variables.end())
                throw RuntimeError("variable inconnue '" + identifier->name + "'", identifier->line, identifier->column);

            global_names.back().insert(identifier->name);
        }
        return Value(Fraction(0));
    }

    if (const auto native = native_functions.find(call.name); native != native_functions.end())
    {
        return call_native(native->second, call);
    }

    const auto function = functions.find(call.name);
    if (function == functions.end())
    {
        throw RuntimeError("fonction inconnue '" + call.name + "'", call.line, call.column);
    }

    if (call.arguments.size() != function->second->parameters.size())
    {
        throw RuntimeError(
            "nombre d'arguments incorrect pour la fonction '" + call.name + "'",
            call.line,
            call.column);
    }

    auto saved_variables = variables;
    auto scope = variables;

    for (size_t index = 0; index < call.arguments.size(); ++index)
    {
        Value argument = evaluate(*call.arguments[index]);
        const Parameter& parameter = function->second->parameters[index];

        if (!is_of_type(argument, parameter.type, parameter.class_name))
        {
            throw RuntimeError("type d'argument incompatible pour '" + parameter.name + "'", call.line, call.column);
        }

        scope[parameter.name] = argument;
    }

    variables = std::move(scope);
    scopes.push_back(&saved_variables);
    global_names.emplace_back();

    std::optional<Value> returned;
    try
    {
        returned = execute_block(function->second->statements);
    }
    catch (...)
    {
        scopes.pop_back();
        global_names.pop_back();
        variables = saved_variables;
        throw;
    }

    for (const std::string& name : global_names.back())
    {
        const Value& value = variables.at(name);
        for (auto* saved : scopes)
            (*saved)[name] = value;
    }

    scopes.pop_back();
    global_names.pop_back();
    variables = saved_variables;

    return returned.value_or(Value(Fraction(21)));
}

void Interpreter::execute(const PrintStatement& statement)
{
    Value value = evaluate(*statement.expression);

    if (const auto* number = std::get_if<Fraction>(&value))
        std::cout << format_number(*number) << '\n';
    else if (const auto* text = std::get_if<std::string>(&value))
        std::cout << *text << '\n';
    else if (const auto* boolean = std::get_if<bool>(&value))
        std::cout << (*boolean ? "vrai" : "faux") << '\n';
    else
        std::cout << format_value(value) << '\n';
}

void Interpreter::run_file(const std::filesystem::path& file)
{
    std::filesystem::path normalized = std::filesystem::weakly_canonical(file);

    std::ifstream stream(normalized);
    if (!stream.is_open())
    {
        throw RuntimeError("impossible d'ouvrir '" + normalized.string() + "'", 1, 1);
    }
    std::string source((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    loaded_files.insert(normalized);
    files_in_progress.push_back(normalized);

    try
    {
        run_source(source);
    }
    catch (...)
    {
        files_in_progress.pop_back();
        throw;
    }

    files_in_progress.pop_back();
}

void Interpreter::run_source(const std::string& source)
{
    Parser parser(to_tokens(source));
    for (auto& statement : parser.parse())
        execute(std::move(statement));
}

std::filesystem::path Interpreter::resolve_module(const ImportStatement& statement)
{
    namespace fs = std::filesystem;

    fs::path base = files_in_progress.empty() ? fs::current_path() : files_in_progress.back().parent_path();

    fs::path module = fs::u8path(statement.module);
    if (!module.has_extension())
    {
        module += ".bgt";
    }

    fs::path candidate = base / module;
    if (fs::is_regular_file(candidate))
    {
        return fs::weakly_canonical(candidate);
    }

    if (!statement.is_path)
    {
        fs::path library = libs_directory / module;
        if (fs::is_regular_file(library))
        {
            return fs::weakly_canonical(library);
        }

        fs::path native = libs_directory / fs::u8path(statement.module + NativeLibrary::extension());
        if (fs::is_regular_file(native))
        {
            return fs::weakly_canonical(native);
        }
    }

    throw RuntimeError("module introuvable '" + statement.module + "'", statement.line, statement.column);
}

void Interpreter::execute_import(const ImportStatement& statement)
{
    std::filesystem::path resolved_path = resolve_module(statement);

    if (std::find(files_in_progress.begin(), files_in_progress.end(), resolved_path) != files_in_progress.end())
    {
        throw RuntimeError("import circulaire de '" + statement.module + "'", statement.line, statement.column);
    }

    if (loaded_files.find(resolved_path) != loaded_files.end())
    {
        return;
    }

    if (resolved_path.extension() == NativeLibrary::extension())
    {
        load_native_module(resolved_path, statement);
        return;
    }
    run_file(resolved_path);
}

void Interpreter::register_native_function(void* context, const char* name, int arity, BgtNativeFn function)
{
    auto* interpreter = static_cast<Interpreter*>(context);
    interpreter->native_functions[name] = NativeFunction{arity, function};
}

void Interpreter::load_native_module(const std::filesystem::path& path, const ImportStatement& statement)
{
    std::unique_ptr<NativeLibrary> library;
    try
    {
        library = std::make_unique<NativeLibrary>(path);
    }
    catch (const std::runtime_error& error)
    {
        throw RuntimeError("module natif '" + statement.module + "' : " + error.what(), statement.line, statement.column);
    }

    using ModuleInit = int (*)(const BgtApi*);
    auto init = reinterpret_cast<ModuleInit>(library->symbol("bgt_module_init"));
    if (!init)
    {
        throw RuntimeError("le module natif '" + statement.module + "' n'exporte pas bgt_module_init", statement.line, statement.column);
    }

    BgtApi api{BGT_API_VERSION, this, &Interpreter::register_native_function, &Interpreter::register_native_method};
    if (init(&api) != 0)
    {
        throw RuntimeError("échec de l'initialisation du module natif '" + statement.module + "'", statement.line, statement.column);
    }

    loaded_files.insert(path);
    native_libraries[path.string()] = std::move(library);
}

static BgtValue to_native_value(const Interpreter::Value& value, const FunctionCallExpression& call)
{
    if (const auto* number = std::get_if<Fraction>(&value))
        return bgt_nombre(*number);
    if (const auto* text = std::get_if<std::string>(&value))
        return bgt_texte(text->c_str());
    if (const auto* boolean = std::get_if<bool>(&value))
        return bgt_booleen(*boolean);
    if (const auto* object = std::get_if<std::shared_ptr<NativeObject>>(&value))
    {
        BgtValue native{};
        native.type = BGT_OBJET;
        native.objet = (*object)->donnees;
        native.classe = (*object)->classe.c_str();
        return native;
    }
    throw RuntimeError("les modules natifs n'acceptent pas encore les collections", call.line, call.column);
}

static Interpreter::Value from_native_value(const BgtValue& result, const FunctionCallExpression& call)
{
    switch (result.type)
    {
        case BGT_NOMBRE:
            return Fraction(result.nombre);
        case BGT_TEXTE:
            return std::string(result.texte ? result.texte : "");
        case BGT_BOOLEEN:
            return result.booleen != 0;
        case BGT_OBJET:
            if (!result.objet || !result.classe)
                throw RuntimeError("objet invalide renvoyé par '" + call.name + "'", call.line, call.column);
            return std::make_shared<NativeObject>(result.classe, result.objet, result.liberer);
        case BGT_LISTE:
        case BGT_TUPLE:
        case BGT_DICTIONNAIRE:
        {
            const int nombre_valeurs = result.type == BGT_DICTIONNAIRE ? result.taille * 2 : result.taille;
            if (result.taille < 0 || (result.taille > 0 && !result.elements))
                throw RuntimeError("collection invalide renvoyée par '" + call.name + "'", call.line, call.column);

            struct LibererElements
            {
                const BgtValue& collection;
                ~LibererElements() { if (collection.liberer) collection.liberer(const_cast<BgtValue*>(collection.elements)); }
            } liberer_elements{result};

            std::vector<Interpreter::Value> valeurs;
            for (int i = 0; i < nombre_valeurs; i++)
                valeurs.push_back(from_native_value(result.elements[i], call));

            if (result.type == BGT_LISTE)
            {
                auto list = std::make_shared<ListRuntimeValue>();
                list->elements = std::move(valeurs);
                return list;
            }
            if (result.type == BGT_TUPLE)
            {
                auto tuple = std::make_shared<TupleRuntimeValue>();
                tuple->elements = std::move(valeurs);
                return tuple;
            }
            auto dictionnaire = std::make_shared<DictionnaireRuntimeValue>();
            for (int i = 0; i < result.taille; i++)
                dictionnaire->entries.emplace_back(std::move(valeurs[2 * i]), std::move(valeurs[2 * i + 1]));
            return dictionnaire;
        }
        case BGT_ERREUR:
            throw RuntimeError(result.texte ? result.texte : "erreur dans le module natif", call.line, call.column);
    }
    throw RuntimeError("valeur de retour inconnue renvoyée par '" + call.name + "'", call.line, call.column);
}

Interpreter::Value Interpreter::call_native(const NativeFunction& native, const FunctionCallExpression& call, const Value* receiver)
{
    if (static_cast<int>(call.arguments.size()) != native.arity)
    {
        throw RuntimeError("nombre d'arguments incorrect pour '" + call.name + "'", call.line, call.column);
    }

    std::vector<Value> values;
    values.reserve(call.arguments.size() + 1);
    if (receiver)
        values.push_back(*receiver);
    for (const auto& argument : call.arguments)
    {
        values.push_back(evaluate(*argument));
    }

    std::vector<BgtValue> arguments;
    arguments.reserve(values.size());
    for (const Value& value : values)
    {
        arguments.push_back(to_native_value(value, call));
    }

    return from_native_value(native.function(arguments.data(), static_cast<int>(arguments.size())), call);
}

void Interpreter::register_native_method(void* context, const char* classe, const char* name, int arity, BgtNativeFn function)
{
    auto* interpreter = static_cast<Interpreter*>(context);
    interpreter->native_methods[std::string(classe) + "." + name] = NativeFunction{arity, function};
}

Interpreter::~Interpreter()
{
    variables.clear();
}

std::filesystem::path Interpreter::default_libs_directory()
{
    if (const char* from_environment = std::getenv("BAGETSCRIPT_LIBS"))
    {
        return std::filesystem::path(from_environment);
    }
        std::filesystem::path from_current_directory = std::filesystem::current_path() / "libs";
    #ifdef BGT_LIBS_DIR
        if (!std::filesystem::is_directory(from_current_directory))
        {
            return std::filesystem::u8path(BGT_LIBS_DIR);
        }
    #endif
        return from_current_directory;
}

void Interpreter::set_libs_directory(const std::filesystem::path& directory)
{
    libs_directory = directory;
}