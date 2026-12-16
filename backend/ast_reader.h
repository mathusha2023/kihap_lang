#ifndef AST_READER_H
#define AST_READER_H

#include <stddef.h>
#include "bin_tree.h"

typedef struct Node Node;

const size_t STATEMENT_NODES_COUNT = 5;
const size_t OPERATOR_NODES_COUNT = 20;

enum StatementNodes
{
    NODE_STATEMENT,
    NODE_FUNC_STATEMENT,
    NODE_FUNC_HEADER,
    NODE_FUNC_FRAME_INFO,
    NODE_FUNC_ARG,
};

static const char *STR_STATEMENT_NODES[] = {
    "STMT",
    "FUNC_STMT",
    "FUNC_HEADER",
    "FUNC_FRAME_INFO",
    "FUNC_ARG",
};

enum OperatorNodes
{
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
};

static const char *STR_OPERATOR_NODES[] = {
    "VAR",
    "=",
    "+",
    "-",
    "*",
    "/",
    "SQRT",
    ">",
    "<",
    "==",
    "!=",
    "IF",
    "IF_ELSE",
    "WHILE",
    "BREAK",
    "FUNC",
    "RET",
    "CALL",
    "INPUT",
    "OUTPUT",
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

struct ReaderData
{
    struct String *string;
    const char *str;
    size_t length;
    size_t index;
    struct NamesTable *table;
};

Node *grammar(struct String *string, struct NamesTable *names_table);
int names(struct ReaderData *data);
struct Name name(struct ReaderData *data);
Node *op(struct ReaderData *data);
Node *child(struct ReaderData *data);
Node *op_type(struct ReaderData *data);
Node *id(struct ReaderData *data);
Node *number(struct ReaderData *data);

struct Name get_name_by_id(struct NamesTable *names_table, int id);

const char *get_str_statement_node(enum StatementNodes node);
const char *get_str_operator_node(enum OperatorNodes node);

int is_unique_id_operator(enum OperatorNodes op);

#endif // AST_READRE_H
