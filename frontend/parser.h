#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>
#include "bin_tree.h"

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

struct ParserData
{
    struct Token *tokens;
    size_t count;
    struct NamesTable *names_table;
    struct SymbolTable *symbol_table;
    size_t index;
    size_t curr_func_frame_size;
    int last_loop_id; // 0 - вне цикла
    int next_if_id;
    int next_loop_id; // поэтому здесь начинается с 1
};

#define check_error(node) \
    {                     \
        if (!node)        \
            return node;  \
    }

#define is_end (tokens[data.index].token_type == TT_OP && tokens[data.index].data == (int)OP_END)
#define curr_token (data->tokens[data->index])
#define is_id (curr_token.token_type == TT_ID)
#define is_num (curr_token.token_type == TT_NUM)
#define is_add_sub (curr_token.token_type == TT_OP && (curr_token.data == (int)OP_ADD || curr_token.data == (int)OP_SUB))
#define is_mul_div (curr_token.token_type == TT_OP && (curr_token.data == (int)OP_MUL || curr_token.data == (int)OP_DIV))
#define is_unary (curr_token.token_type == TT_OP && curr_token.data == (int)OP_SQRT)
#define is_left_bracket (curr_token.token_type == TT_OP && curr_token.data == (int)OP_LEFT_BRACKET)
#define is_right_bracket (curr_token.token_type == TT_OP && curr_token.data == (int)OP_RIGHT_BRACKET)
#define is_assignation (curr_token.token_type == TT_OP && curr_token.data == (int)OP_ASSIGN)
#define is_call (curr_token.token_type == TT_OP && curr_token.data == (int)OP_CALL)
#define is_func_args (curr_token.token_type == TT_OP && curr_token.data == (int)OP_FUNC_ARGS)
#define is_devider (curr_token.token_type == TT_OP && curr_token.data == (int)OP_DEVIDER)
#define is_init (curr_token.token_type == TT_OP && curr_token.data == (int)OP_VAR)
#define is_input (curr_token.token_type == TT_OP && curr_token.data == (int)OP_INPUT)
#define is_output (curr_token.token_type == TT_OP && curr_token.data == (int)OP_OUTPUT)
#define is_ret (curr_token.token_type == TT_OP && curr_token.data == (int)OP_RET)
#define is_comp (curr_token.token_type == TT_OP && (curr_token.data == (int)OP_GT || curr_token.data == (int)OP_LT || curr_token.data == (int)OP_EQ || curr_token.data == (int)OP_NEQ))
#define is_block_start (curr_token.token_type == TT_OP && curr_token.data == (int)OP_START_BLOCK)
#define is_block_end (curr_token.token_type == TT_OP && curr_token.data == (int)OP_END_BLOCK)
#define is_if (curr_token.token_type == TT_OP && curr_token.data == (int)OP_IF)
#define is_else (curr_token.token_type == TT_OP && curr_token.data == (int)OP_ELSE)
#define is_while (curr_token.token_type == TT_OP && curr_token.data == (int)OP_WHILE)
#define is_break (curr_token.token_type == TT_OP && curr_token.data == (int)OP_BREAK)
#define is_func (curr_token.token_type == TT_OP && curr_token.data == (int)OP_FUNC)
#define is_args_devider (curr_token.token_type == TT_OP && curr_token.data == (int)OP_ARGS_DEVIDER)

Node *grammar(struct Token *tokens, size_t count, struct NamesTable *names_table, struct SymbolTable *symbol_table);
Node *program(struct ParserData *data);
Node *func(struct ParserData *data);
Node *func_params(struct ParserData *data, int *param_count);
Node *block(struct ParserData *data);
Node *if_else(struct ParserData *data);
Node *while_loop(struct ParserData *data);
Node *op(struct ParserData *data);
Node *assignation(struct ParserData *data);
Node *call(struct ParserData *data);
Node *func_args(struct ParserData *data, int *args_count);
Node *init(struct ParserData *data);
Node *input(struct ParserData *data);
Node *output(struct ParserData *data);
Node *ret(struct ParserData *data);
Node *break_loop(struct ParserData *data);
Node *expression(struct ParserData *data);
Node *bool_expression(struct ParserData *data);
Node *term(struct ParserData *data);
Node *factor(struct ParserData *data);
Node *unary_op(struct ParserData *data);
Node *num(struct ParserData *data);
Node *id(struct ParserData *data);

Node *make_node_by_token(struct Token *token);

const char *get_str_statement_node(enum StatementNodes node);
const char *get_str_operator_node(enum OperatorNodes node);

int is_unique_id_operator(enum OperatorNodes op);

#endif // PARSER_H
