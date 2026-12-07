#include "parser/parser.hpp"
#include "ast/expressions/identifier_expression.hpp"
#include "ast/expressions/number_expression.hpp"
#include "ast/expressions/text_expression.hpp"
#include "ast/expressions/boolean_expression.hpp"
#include "ast/expressions/dictionnaire_expression.hpp"
#include "ast/expressions/list_expression.hpp"
#include "ast/expressions/tuple_expression.hpp"
#include "common/exceptions.hpp"
#include <memory>
#include "ast/expressions/binary_expression.hpp"
#include "ast/expressions/unary_expression.hpp"

Parser::Parser(std::vector<Token> tokens)
{
    this->tokens = tokens;
}

std::vector<std::unique_ptr<Statement>> Parser::parse()
{
    std::vector<std::unique_ptr<Statement>> program;

    while (!is_current(TokenType::FIN_DE_FICHIER))
    {
        if (is_current(TokenType::IMPORTER))
        {
            program.push_back(parse_import());
        }
        else
        {
            program.push_back(parse_statement());
        }
    }
    return program;
}

Token Parser::current_token()
{
    return tokens[position];
}

Token Parser::consume(TokenType expected)
{
    if (current_token().type != expected)
    {
        throw SyntaxError(token_type_to_string(expected) + " attendu", current_token().line, current_token().column);
    }

    return tokens[position++];
}


Declaration Parser::parse_declaration()
{
    Declaration declaration;
    if (is_current(TokenType::IDENTIFIANT))
    {
        declaration.type = TokenType::TYPE_OBJET;
        declaration.class_name = consume(TokenType::IDENTIFIANT).valeur;
    }
    else
    {
        declaration.type = consume(current_token().type).type;
    }
    declaration.name = consume(TokenType::IDENTIFIANT).valeur;
    consume(TokenType::A_POUR_VALEUR);
    declaration.value = parse_expression();
    consume(TokenType::POINT_VIRGULE);
    return declaration;
}

PrintStatement Parser::parse_print_statement()
{
    PrintStatement statement;

    consume(TokenType::AFFICHER);
    consume(TokenType::PARENTHESE_GAUCHE);
    statement.expression = parse_expression();
    consume(TokenType::PARENTHESE_DROITE);
    consume(TokenType::POINT_VIRGULE);

    return statement;
}

Assignment Parser::parse_assignment()
{
    Assignment assignment;

    assignment.name = consume(TokenType::IDENTIFIANT).valeur;
    consume(TokenType::A_POUR_VALEUR);
    assignment.value = parse_expression();
    consume(TokenType::POINT_VIRGULE);
    return assignment;
}

std::unique_ptr<Statement> Parser::parse_statement()
{
    if (is_current(TokenType::AFFICHER))
    {
        return std::make_unique<PrintStatement>(parse_print_statement());
    }

    if (is_current(TokenType::SI))
    {
        return std::make_unique<IfStatement>(parse_if_statement());
    }

    if (is_current(TokenType::POUR))
        return parse_for_statement();

    if (is_current(TokenType::TANT))
        return parse_while_statement();

    if (is_current(TokenType::TYPE_NOMBRE) || is_current(TokenType::TYPE_TEXTE) || is_current(TokenType::TYPE_BOOLEEN) || is_current(TokenType::TYPE_LISTE) || is_current(TokenType::TYPE_DICTIONNAIRE) || is_current(TokenType::TYPE_TUPLE) || is_current(TokenType::TYPE_OBJET))    {
        return std::make_unique<Declaration>(parse_declaration());
    }

    if (is_current(TokenType::FONCTION))
    {
        return parse_function();
    }

    if (is_current(TokenType::RETOURNER))
    {
        return parse_return();
    }

    if (is_current(TokenType::IMPORTER))
    {
        Token token = current_token();
        throw SyntaxError("instruction 'importer' non autorisée ici", token.line, token.column);
    }

    if (is_current(TokenType::IDENTIFIANT))
    {
        if (has_class_declaration_syntax())
        {
            return std::make_unique<Declaration>(parse_declaration());
        }

        if (has_assignment_syntax())
        {
            return std::make_unique<Assignment>(parse_assignment());
        }

        if (has_function_call_syntax())
        {
            auto call = std::make_unique<FunctionCallStatement>();
            call->call = parse_function_call();
            return call;
        }
    }

    Token token = current_token();
    throw SyntaxError(
        "instruction attendue",
        token.line,
        token.column);
}

std::vector<std::unique_ptr<Statement>> Parser::parse_block()
{
    consume(TokenType::ACCOLADE_GAUCHE);
    std::vector<std::unique_ptr<Statement>> statements;

    while (!is_current(TokenType::ACCOLADE_DROITE))
    {
        statements.push_back(parse_statement());
    }

    consume(TokenType::ACCOLADE_DROITE);
    return statements;
}

IfStatement Parser::parse_if_statement()
{
    IfStatement statement;

    consume(TokenType::SI);
    consume(TokenType::PARENTHESE_GAUCHE);
    statement.condition = parse_expression();
    consume(TokenType::PARENTHESE_DROITE);
    statement.statements = parse_block();

    while (is_current(TokenType::SINON))
    {
        consume(TokenType::SINON);

        if (is_current(TokenType::SI))
        {
            consume(TokenType::SI);
            consume(TokenType::PARENTHESE_GAUCHE);

            ElseIfBranch branch;
            branch.condition = parse_expression();
            consume(TokenType::PARENTHESE_DROITE);
            branch.statements = parse_block();
            statement.else_if_branches.push_back(std::move(branch));
        }
        else
        {
            statement.else_statements = parse_block();
            break;
        }
    }

    return statement;
}

std::unique_ptr<ForStatement> Parser::parse_for_statement()
{
    Token token = consume(TokenType::POUR);
    consume(TokenType::PARENTHESE_GAUCHE);
    Token variable = consume(TokenType::IDENTIFIANT);
    auto statement = std::make_unique<ForStatement>();
    statement->line = token.line;
    statement->column = token.column;
    statement->variable = variable.valeur;

    if (is_current(TokenType::ALLANT))
    {
        statement->is_range = true;
        consume(TokenType::ALLANT);
        consume(TokenType::DE);
        statement->start = parse_expression();
        consume(TokenType::A);
        statement->end = parse_expression();
    }
    else
    {
        if (is_current(TokenType::VIRGULE))
        {
            consume(TokenType::VIRGULE);
            statement->second_variable = consume(TokenType::IDENTIFIANT).valeur;
        }
        consume(TokenType::DANS);
        statement->iterable = parse_expression();
    }

    consume(TokenType::PARENTHESE_DROITE);
    statement->statements = parse_block();
    return statement;
}

std::unique_ptr<WhileStatement> Parser::parse_while_statement()
{
    Token token = consume(TokenType::TANT);
    consume(TokenType::QUE);
    consume(TokenType::PARENTHESE_GAUCHE);
    auto statement = std::make_unique<WhileStatement>();
    statement->line = token.line;
    statement->column = token.column;
    statement->condition = parse_expression();
    consume(TokenType::PARENTHESE_DROITE);
    statement->statements = parse_block();
    return statement;
}

std::unique_ptr<Expression> Parser::operate(std::unique_ptr<Expression> left, Token operator_token, std::unique_ptr<Expression> right)
{
    auto operation = std::make_unique<BinaryExpression>();
    operation->left = std::move(left);
    operation->operation = operator_token.type;
    operation->right = std::move(right);
    operation->line = operator_token.line;
    operation->column = operator_token.column;
    return operation;
}

std::unique_ptr<Expression> Parser::parse_expression()
{
    return parse_logical_or();
}

std::unique_ptr<Expression> Parser::parse_logical_or()
{
    auto result = parse_logical_and();

    while (is_current(TokenType::OU))
    {
        Token operator_token = consume(TokenType::OU);
        auto right_side = parse_logical_and();
        result = operate(std::move(result), operator_token, std::move(right_side));
    }

    return result;
}

std::unique_ptr<Expression> Parser::parse_logical_and()
{
    auto result = parse_equality();

    while (is_current(TokenType::ET))
    {
        Token operator_token = consume(TokenType::ET);
        auto right_side = parse_equality();
        result = operate(std::move(result), operator_token, std::move(right_side));
    }

    return result;
}

std::unique_ptr<Expression> Parser::parse_equality()
{
    auto result = parse_addition();

    while (is_current(TokenType::EST_EGAL_A)|| is_current(TokenType::EST_INFERIEUR_A) || is_current(TokenType::EST_SUPERIEUR_A))
    {
        Token operator_token = consume(current_token().type);
        auto right_side = parse_addition();
        result = operate(std::move(result), operator_token, std::move(right_side));
    }

    return result;
}

std::unique_ptr<Expression> Parser::parse_addition()
{
    auto result = parse_multiplication();

    while (is_current(TokenType::PLUS) || is_current(TokenType::MOINS))
    {
        Token operator_token = consume(current_token().type);
        auto right_side = parse_multiplication();
        result = operate(std::move(result), operator_token, std::move(right_side));
    }

    return result;
}

std::unique_ptr<Expression> Parser::parse_multiplication()
{
    auto result = parse_unary();

    while (is_current(TokenType::FOIS) || is_current(TokenType::DIVISE))
    {
        Token operator_token = consume(current_token().type);
        auto right_side = parse_unary();
        result = operate(std::move(result), operator_token, std::move(right_side));
    }

    return result;
}

std::unique_ptr<Expression> Parser::parse_value()
{
    return parse_postfix(parse_primary_value());
}

std::unique_ptr<Expression> Parser::parse_postfix(std::unique_ptr<Expression> expression)
{
    while (is_current(TokenType::POINT))
    {
        consume(TokenType::POINT);
        Token method = consume(TokenType::IDENTIFIANT);
        consume(TokenType::PARENTHESE_GAUCHE);

        auto call = std::make_unique<FunctionCallExpression>();
        call->name = method.valeur;
        call->line = method.line;
        call->column = method.column;
        call->receiver = std::move(expression);

        if (!is_current(TokenType::PARENTHESE_DROITE))
        {
            while (true)
            {
                call->arguments.push_back(parse_expression());
                if (!is_current(TokenType::VIRGULE))
                    break;
                consume(TokenType::VIRGULE);
            }
        }

        consume(TokenType::PARENTHESE_DROITE);
        expression = std::move(call);
    }

    return expression;
}

std::unique_ptr<Expression> Parser::parse_primary_value()
{
    Token token = current_token();

    if (is_current(TokenType::NOMBRE))
    {
        consume(TokenType::NOMBRE);
        auto number = std::make_unique<NumberExpression>();
        number->value = std::stod(token.valeur);
        number->line = token.line;
        number->column = token.column;
        return number;
    }

    if (is_current(TokenType::TEXTE))
    {
        consume(TokenType::TEXTE);
        auto text = std::make_unique<TextExpression>();
        text->value = token.valeur;
        text->line = token.line;
        text->column = token.column;
        return text;
    }

    if (is_current(TokenType::VRAI) || is_current(TokenType::FAUX))
    {
        Token token = consume(current_token().type);
        auto boolean = std::make_unique<BooleanExpression>();
        boolean->value = token.type == TokenType::VRAI;
        boolean->line = token.line;
        boolean->column = token.column;
        return boolean;
    }

    if (is_current(TokenType::NON))
    {
        Token operator_token = consume(TokenType::NON);

        auto non = std::make_unique<UnaryExpression>();
        non->operation = operator_token.type;
        non->value = parse_unary();
        non->line = operator_token.line;
        non->column = operator_token.column;

        return non;
    }

    if (is_current(TokenType::IDENTIFIANT))
    {
        if (position + 1 < static_cast<int>(tokens.size())
            && tokens[position + 1].type == TokenType::PARENTHESE_GAUCHE)
        {
            return parse_function_call_expression();
        }

        consume(TokenType::IDENTIFIANT);
        auto variable = std::make_unique<IdentifierExpression>();
        variable->name = token.valeur;
        variable->line = token.line;
        variable->column = token.column;
        return variable;
    }

    if (is_current(TokenType::CROCHET_GAUCHE))
    {
        consume(TokenType::CROCHET_GAUCHE);
        auto list = std::make_unique<ListExpression>();
        list->line = token.line;
        list->column = token.column;

        if (!is_current(TokenType::CROCHET_DROITE))
        {
            while (true)
            {
                list->elements.push_back(parse_expression());
                if (!is_current(TokenType::VIRGULE))
                    break;

                consume(TokenType::VIRGULE);
                if (is_current(TokenType::CROCHET_DROITE))
                    break;
            }
        }

        consume(TokenType::CROCHET_DROITE);
        return list;
    }

    if (is_current(TokenType::ACCOLADE_GAUCHE))
    {
        consume(TokenType::ACCOLADE_GAUCHE);
        auto dictionary = std::make_unique<DictionnaireExpression>();
        dictionary->line = token.line;
        dictionary->column = token.column;

        if (!is_current(TokenType::ACCOLADE_DROITE))
        {
            while (true)
            {
                auto key = parse_expression();
                consume(TokenType::DEUX_POINTS);
                auto value = parse_expression();
                dictionary->entries.emplace_back(std::move(key), std::move(value));

                if (!is_current(TokenType::VIRGULE))
                    break;

                consume(TokenType::VIRGULE);
                if (is_current(TokenType::ACCOLADE_DROITE))
                    break;
            }
        }

        consume(TokenType::ACCOLADE_DROITE);
        return dictionary;
    }

    if (is_current(TokenType::PARENTHESE_GAUCHE))
    {
        consume(TokenType::PARENTHESE_GAUCHE);
        if (is_current(TokenType::PARENTHESE_DROITE))
        {
            consume(TokenType::PARENTHESE_DROITE);
            auto tuple = std::make_unique<TupleExpression>();
            tuple->line = token.line;
            tuple->column = token.column;
            return tuple;
        }

        auto first = parse_expression();
        if (!is_current(TokenType::VIRGULE))
        {
            consume(TokenType::PARENTHESE_DROITE);
            return first;
        }

        auto tuple = std::make_unique<TupleExpression>();
        tuple->line = token.line;
        tuple->column = token.column;
        tuple->elements.push_back(std::move(first));
        while (is_current(TokenType::VIRGULE))
        {
            consume(TokenType::VIRGULE);
            if (is_current(TokenType::PARENTHESE_DROITE))
                break;

            tuple->elements.push_back(parse_expression());
        }
        consume(TokenType::PARENTHESE_DROITE);
        return tuple;
    }

    throw SyntaxError("valeur, collection ou parenthèse attendue", token.line, token.column);
}


std::unique_ptr<Expression> Parser::parse_unary()
{
    if (is_current(TokenType::MOINS))
    {
        Token operator_token = consume(TokenType::MOINS);
        auto negative = std::make_unique<UnaryExpression>();
        negative->operation = operator_token.type;
        negative->value = parse_unary();
        negative->line = operator_token.line;
        negative->column = operator_token.column;
        return negative;
    }

    return parse_value();
}


std::unique_ptr<FunctionStatement> Parser::parse_function()
{
    consume(TokenType::FONCTION);
    Token name = consume(TokenType::IDENTIFIANT);

    auto function = std::make_unique<FunctionStatement>();
    function->name = name.valeur;

    consume(TokenType::PARENTHESE_GAUCHE);

    if (!is_current(TokenType::PARENTHESE_DROITE))
    {
        while (true)
        {
            Token parameter_type = current_token();
            TokenType type = parameter_type.type;
            std::string class_name;
            if (parameter_type.type == TokenType::IDENTIFIANT)
            {
                type = TokenType::TYPE_OBJET;
                class_name = parameter_type.valeur;
            }
            else if (parameter_type.type != TokenType::TYPE_NOMBRE
                && parameter_type.type != TokenType::TYPE_TEXTE
                && parameter_type.type != TokenType::TYPE_BOOLEEN
                && parameter_type.type != TokenType::TYPE_OBJET
                && parameter_type.type != TokenType::TYPE_LISTE
                && parameter_type.type != TokenType::TYPE_DICTIONNAIRE
                && parameter_type.type != TokenType::TYPE_TUPLE)
            {
                throw SyntaxError("type de paramètre nombre, texte, booléen ou collection attendu", parameter_type.line, parameter_type.column);
            }
            consume(parameter_type.type);

            Token parameter_name = consume(TokenType::IDENTIFIANT);
            function->parameters.push_back({type, class_name, parameter_name.valeur});

            if (!is_current(TokenType::VIRGULE)) {
                break;
            }

            consume(TokenType::VIRGULE);
        }
    }

    consume(TokenType::PARENTHESE_DROITE);
    function->statements = parse_block();

    return function;
}

std::unique_ptr<FunctionCallExpression> Parser::parse_function_call_expression()
{
    Token name = consume(TokenType::IDENTIFIANT);
    consume(TokenType::PARENTHESE_GAUCHE);

    auto call = std::make_unique<FunctionCallExpression>();
    call->name = name.valeur;
    call->line = name.line;
    call->column = name.column;

    if (!is_current(TokenType::PARENTHESE_DROITE))
    {
        while (true)
        {
            call->arguments.push_back(parse_expression());

            if (!is_current(TokenType::VIRGULE))
                break;

            consume(TokenType::VIRGULE);
        }
    }

    consume(TokenType::PARENTHESE_DROITE);
    return call;
}

std::unique_ptr<FunctionCallExpression> Parser::parse_function_call()
{
    auto expression = parse_expression();
    auto* function_call = dynamic_cast<FunctionCallExpression*>(expression.get());
    if (!function_call)
    {
        Token token = current_token();
        throw SyntaxError("appel de fonction ou méthode attendu", token.line, token.column);
    }

    expression.release();
    std::unique_ptr<FunctionCallExpression> call(function_call);
    consume(TokenType::POINT_VIRGULE);
    return call;
}

std::unique_ptr<ReturnStatement> Parser::parse_return()
{
    consume(TokenType::RETOURNER);

    auto statement = std::make_unique<ReturnStatement>();
    statement->value = parse_expression();
    consume(TokenType::POINT_VIRGULE);
    return statement;
}

std::unique_ptr<ImportStatement> Parser::parse_import()
{
    consume(TokenType::IMPORTER);

    Token module_token = current_token();

    if (!is_current(TokenType::IDENTIFIANT) && !is_current(TokenType::TEXTE))
    {
        throw SyntaxError("nom de module ou chemin attendu après 'importer'", module_token.line, module_token.column);
    }

    if (module_token.valeur.empty())
    {
        throw SyntaxError("chemin d'import vide", module_token.line, module_token.column);
    }

    consume(module_token.type);

    auto statement = std::make_unique<ImportStatement>();
    statement->module = module_token.valeur;
    statement->is_path = module_token.type == TokenType::TEXTE;
    statement->line = module_token.line;
    statement->column = module_token.column;

    consume(TokenType::POINT_VIRGULE);
    return statement;
}

bool Parser::has_function_call_syntax()
{
    return position + 1 < static_cast<int>(tokens.size())
        && tokens[position].type == TokenType::IDENTIFIANT
        && (tokens[position + 1].type == TokenType::PARENTHESE_GAUCHE
            || tokens[position + 1].type == TokenType::POINT);
}

bool Parser::has_class_declaration_syntax()
{
    return position + 2 < static_cast<int>(tokens.size())
        && tokens[position].type == TokenType::IDENTIFIANT
        && tokens[position + 1].type == TokenType::IDENTIFIANT
        && tokens[position + 2].type == TokenType::A_POUR_VALEUR;
}

bool Parser::is_current(TokenType type)
{
    return current_token().type == type;
}

bool Parser::has_assignment_syntax()
{
    return position + 1 < static_cast<int>(tokens.size())
        && tokens[position].type == TokenType::IDENTIFIANT
        && tokens[position + 1].type == TokenType::A_POUR_VALEUR;
}
