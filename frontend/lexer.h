#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>
#include <stdint.h>
#include "my_string.h"

const size_t OPS_KEYWORDS_COUNT = 23;

static const char *LEXER_OPS_KEYWORDS[OPS_KEYWORDS_COUNT] = {
    "сурёнсэн",           // var x
    "соги",               // x = 10
    "ап-чаги",            // +
    "твит-чаги",          // -
    "хорео-чаги",         // '*'
    "нэрио-чаги",         // '/'
    "титура-хорео-чаги",  // sqrt
    "ольгуль-маки",       // '>'
    "аре-маки",           // '<'
    "момнтон-ан-маки",    // ==
    "момнтон-бакат-маки", // !=
    "сиджак",             // { - начало блока
    "кыман",              // } - конец блока
    "чаги",               // if
    "маки",               // else
    "керуги",             // while
    "кальё",              // break
    "пхумсэ",             // func ...
    "чумби",              // func f params a, b
    "паро",               // return
    "кихап",              // call f ...
    "чарёт",              // scanf
    "кюнэ",               // printf
};

const size_t NUMS_KEYWORDS_COUNT = 10;

static const char *LEXER_NUMS_KEYWORDS[NUMS_KEYWORDS_COUNT] = {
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

#define GENERATE_KEYWORDS_LENGTH_ARR()                                          \
    {                                                                           \
        static int was_kwl_arr_inited = 0;                                      \
        if (!was_kwl_arr_inited)                                                \
        {                                                                       \
            for (size_t i = 0; i < OPS_KEYWORDS_COUNT; i++)                     \
            {                                                                   \
                LEXER_OPS_KEYWORDS_LENGTH[i] = strlen(LEXER_OPS_KEYWORDS[i]);   \
            }                                                                   \
            for (size_t i = 0; i < NUMS_KEYWORDS_COUNT; i++)                    \
            {                                                                   \
                LEXER_NUMS_KEYWORDS_LENGTH[i] = strlen(LEXER_NUMS_KEYWORDS[i]); \
            }                                                                   \
            was_kwl_arr_inited = 1;                                             \
        }                                                                       \
    }

const char OPS_DEVIDER = ';';
const char ARGS_DEVIDER = ',';
const char LEFT_BRACKET = '<';
const char RIGHT_BRACKET = '>';

enum LexerOperators
{
    OP_VAR,
    OP_ASSIGN,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_SQRT,
    OP_GT,
    OP_LT,
    OP_EQ,
    OP_NEQ,
    OP_START_BLOCK,
    OP_END_BLOCK,
    OP_IF,
    OP_ELSE,
    OP_WHILE,
    OP_BREAK,
    OP_FUNC,
    OP_FUNC_ARGS,
    OP_RET,
    OP_CALL,
    OP_INPUT,
    OP_OUTPUT,
    OP_DEVIDER,
    OP_ARGS_DEVIDER,
    OP_LEFT_BRACKET,
    OP_RIGHT_BRACKET,
    OP_END,
};

static const char *STR_OPERATORS[] = {
    "var",
    "=",
    "+",
    "-",
    "*",
    "/",
    "sqrt",
    ">",
    "<",
    "==",
    "!=",
    "{",
    "}",
    "if",
    "else",
    "while",
    "break",
    "func",
    "args",
    "return",
    "call",
    "input",
    "output",
    ";",
    ",",
    "(",
    ")",
    "$",
};

enum TokenTypes
{
    TT_NUM,
    TT_ID,
    TT_OP,
};

static const char *STR_TOKEN_TYPES[] = {
    "TT_NUM",
    "TT_ID",
    "TT_OP",
};

enum LexerErrorTypes
{
    LE_OK,
    LE_UNDEFINED_SYMB,
    LE_UNDEFINED_OP,
    LE_MEMORY_ALLOCATION_ERROR,
};

static const char *STR_LEXER_ERRORS[] = {
    "LE_OK",
    "LE_UNDEFINED_SYMB",
    "LE_UNDEFINED_OP",
    "LE_MEMORY_ALLOCATION_ERROR",
};

struct LexerError
{
    unsigned line;
    unsigned pos;
    enum LexerErrorTypes error_type;
};

struct Token
{
    enum TokenTypes token_type;
    int data;
    unsigned line;
    unsigned pos;
};

struct Name
{
    const char *name;
    int id;
};

struct NamesTable
{
    struct Name *table;
    size_t length;
};

struct LexerData
{
    char *str;
    size_t length;
    struct String *string;
    struct Token *tokens_arr;
    size_t tokens_count;
    struct NamesTable *names_table;
    size_t ind;
    unsigned line;
    unsigned line_pos;
};

const size_t MAX_TOKENS_COUNT = 10000;
const size_t MAX_NAMES_COUNT = 500;

const uint32_t UTF8_UNKNOWN_SYMB = 0xFFFD;

struct Token *get_tokens(struct String *file_string, struct NamesTable *names_table, size_t *count,
                         struct LexerError *error);

struct Name get_name_by_id(struct NamesTable *names_table, int id);

void dump_tokens(struct LexerData *data);
void dump_token(struct LexerData *data, size_t index);

const char *get_str_operator(enum LexerOperators op);
const char *get_str_token_type(struct Token *token);
const char *get_str_lexer_error(struct LexerError *error);

#endif // LEXER_H
