#ifndef CODE_GENERATOR_H
#define CODE_GENERATOR_H

#include <stdio.h>
#include "bin_tree.h"
#include "ast_reader.h"

/*
    NODE_VAR,
    NODE_ASSIGNATION,
    NODE_ADD,
    NODE_SUB,
    NODE_MUL,
    NODE_DIV,
    NODE_SQRT,
    NODE_GT,
    NODE_LT,
    NODE_EQ,
    NODE_NEQ,
    NODE_IF,
    NODE_IF_ELSE,
    NODE_WHILE,
    NODE_BREAK,
    NODE_FUNC,
    NODE_RET,
    NODE_CALL,
    NODE_INPUT,
    NODE_OUTPUT,
*/

static const char *OUTPUT_STR_OPERATORS[] = {
    "сурёнсэн",
    "соги",
    "ап-чаги",
    "твит-чаги",
    "хорео-чаги",
    "нэрио-чаги",
    "титура-хорео-чаги",
    "ольгуль-маки",
    "аре-маки",
    "момнтон-ан-маки",
    "момнтон-бакат-маки",
    "чаги",
    "маки",
    "керуги",
    "кальё",
    "пхумсэ",
    "паро",
    "кихап",
    "чарёт",
    "кюнэ",
};

const size_t NUMBERS_COUNT = 10;
static const char *OUTPUT_STR_NUMBERS[NUMBERS_COUNT] = {
    "хана",
    "туль",
    "сэт",
    "нэт",
    "тасот",
    "ёсот",
    "ильгоп",
    "ёдоль",
    "ахоп",
    "ёль",
};

static const char *FUNC_ARGS = "чумби";
static const char *START_BLOCK = "сиджак";
static const char *END_BLOCK = "кыман";

const char LEFT_BRACKET = '<';
const char RIGHT_BRACKET = '>';
const char DEVIDER = ';';
const char ARGS_DEVIDER = ',';

struct CodeGeneratorData
{
    FILE *file;
    Node *ast_root;
    struct NamesTable *names_table;
    int depth; // int для формата fprintf'a
};

int generate_tkd_file(const char *tkd_file_name, struct BinTree *ast, struct NamesTable *names_table);
void generate_tkd_by_root(struct CodeGeneratorData *data, Node *node);
void generate_func_code(struct CodeGeneratorData *data, Node *node);
void generate_func_params(struct CodeGeneratorData *data, Node *node);
void generate_block_body(struct CodeGeneratorData *data, Node *node);
void generate_op(struct CodeGeneratorData *data, Node *node);
void generate_if_op(struct CodeGeneratorData *data, Node *node);
void generate_while_op(struct CodeGeneratorData *data, Node *node);
void generate_call_op(struct CodeGeneratorData *data, Node *node);
void generate_func_args(struct CodeGeneratorData *data, Node *node);

const char *get_output_str_operator(enum OperatorNodes op);

#endif // CODE_GENERATOR_H
