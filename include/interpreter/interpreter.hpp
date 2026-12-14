#pragma once

#include "ast/statements/declaration.hpp"
#include "ast/statements/print_statement.hpp"
#include "ast/statements/assignment.hpp"
#include "ast/statements/if_statement.hpp"
#include "ast/statements/loop_statement.hpp"
#include "ast/statements/function.hpp"
#include "ast/expressions/function_call_expression.hpp"
#include "ast/statements/import_statement.hpp"
#include "interpreter/native_library.hpp"
#include "bagetscript.h"
#include <filesystem>
#include <set>
#include "common/fraction.hpp"

#include <string>
#include <unordered_map>
#include <variant>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

struct ListRuntimeValue;
struct TupleRuntimeValue;
struct DictionnaireRuntimeValue;
struct NativeObject;
struct NumberExpression;
struct TextExpression;
struct BooleanExpression;
struct ListExpression;
struct TupleExpression;
struct DictionnaireExpression;
struct UnaryExpression;
struct BinaryExpression;
struct IdentifierExpression;

using InterpreterValue = std::variant<Fraction, std::string, bool, std::shared_ptr<ListRuntimeValue>, std::shared_ptr<TupleRuntimeValue>, std::shared_ptr<DictionnaireRuntimeValue>, std::shared_ptr<NativeObject>>;

struct ListRuntimeValue
{
    std::vector<InterpreterValue> elements;
};

struct TupleRuntimeValue
{
    std::vector<InterpreterValue> elements;
};

struct DictionnaireRuntimeValue
{
    std::vector<std::pair<InterpreterValue, InterpreterValue>> entries;
};

struct NativeObject
{
    std::string classe;
    void* donnees = nullptr;
    BgtLiberer liberer = nullptr;

    NativeObject(std::string classe, void* donnees, BgtLiberer liberer) : classe(std::move(classe)), donnees(donnees), liberer(liberer) {}
    NativeObject(const NativeObject&) = delete;
    NativeObject& operator=(const NativeObject&) = delete;
    ~NativeObject()
    {
        if (liberer)
            liberer(donnees);
    }
};

class Interpreter
{
    public:
        using Value = InterpreterValue;
        ~Interpreter();
        std::vector<std::filesystem::path> files_in_progress;
        std::set<std::filesystem::path> loaded_files;
        std::unordered_map<std::string, Value> variables;

        void execute(std::unique_ptr<Statement> statement);
        void execute(const Declaration& declaration);
        void execute(const PrintStatement& statement);
        void execute(const Assignment& assignment);
        void execute(std::unique_ptr<FunctionStatement> statement);
        
        void run_source(const std::string& source);
        void run_file(const std::filesystem::path& file);
        void set_libs_directory(const std::filesystem::path& directory);


    private:
        struct NativeFunction { int arity; BgtNativeFn function;};

        std::unordered_map<std::string, std::unique_ptr<NativeLibrary>> native_libraries;
        std::unordered_map<std::string, NativeFunction> native_functions;
        std::unordered_map<std::string, NativeFunction> native_methods;
        std::unordered_map<std::string, std::unique_ptr<FunctionStatement>> functions;
        std::filesystem::path libs_directory = default_libs_directory();
        static std::filesystem::path default_libs_directory();
        Value evaluate(const Expression& expression);
        Value evaluate_number(const NumberExpression& number);
        Value evaluate_text(const TextExpression& text);
        Value evaluate_boolean(const BooleanExpression& boolean);
        std::vector<Value> evaluate_elements(const std::vector<std::unique_ptr<Expression>>& elements);
        Value evaluate_list(const ListExpression& list);
        Value evaluate_tuple(const TupleExpression& tuple);
        Value evaluate_dictionary(const DictionnaireExpression& dictionary);
        Value evaluate_unary(const UnaryExpression& unary);
        Value evaluate_binary(const BinaryExpression& binary);
        Value evaluate_binary_number(const BinaryExpression& binary, const Value& left, const Value& right);
        Value evaluate_binary_text(const BinaryExpression& binary, const Value& left, const Value& right);
        Value evaluate_binary_boolean(const BinaryExpression& binary, const Value& left, const Value& right);
        Value evaluate_binary_list(const BinaryExpression& binary, const Value& left, const Value& right);
        Value evaluate_identifier(const IdentifierExpression& identifier);
        Value evaluate_function_call(const FunctionCallExpression& call);
        Value execute_collection_method(const FunctionCallExpression& call, Value receiver);
        std::optional<Value> execute_statement(const Statement& statement);
        std::optional<Value> execute_if(const IfStatement& conditional);
        std::optional<Value> execute_while(const WhileStatement& loop);
        std::optional<Value> execute_for(const ForStatement& loop);
        std::optional<Value> execute_return(const ReturnStatement& statement);
        std::optional<Value> execute_function_call(const FunctionCallStatement& statement);
        std::optional<Value> execute_block(const std::vector<std::unique_ptr<Statement>>& statements);
        Value execute_function(const FunctionCallExpression& call);
        void execute_import(const ImportStatement& statement);
        std::filesystem::path resolve_module(const ImportStatement& statement);
        void load_native_module(const std::filesystem::path& path, const ImportStatement& statement);
        Value call_native(const NativeFunction& native, const FunctionCallExpression& call, const Value* receiver = nullptr);
        static void register_native_function(void* context, const char* name, int arity, BgtNativeFn function);
        static void register_native_method(void* context, const char* classe, const char* name, int arity, BgtNativeFn function);
        std::vector<std::unordered_map<std::string, Value>*> scopes;
        std::vector<std::set<std::string>> global_names;
};