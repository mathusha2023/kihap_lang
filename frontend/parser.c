#include "parser.h"
#include "parser_messages.h"
#include <assert.h>
#include "log.h"
#include "lexer.h"
#include "bin_tree.h"
#include "scopes.h"

static Node *block_body(struct ParserData *data);

Node *grammar(struct Token *tokens, size_t count, struct NamesTable *names_table, struct SymbolTable *symbol_table)
{
    assert(tokens);
    assert(names_table);
    assert(symbol_table);

    struct ParserData data = {
        .tokens = tokens,
        .count = count,
        .names_table = names_table,
        .symbol_table = symbol_table,
        .index = 0,
        .curr_func_frame_size = 0,
        .last_loop_id = 0, // 0 - вне цикла
        .next_if_id = 1,
        .next_loop_id = 1, // поэтому здесь начинаем с 1
    };

    Node *result = program(&data);
    if (!is_end || !result)
    {
        result = make_new_node(DT_ERROR, (int)data.index, NULL, NULL);
    }

    return result;
}

Node *program(struct ParserData *data)
{
    assert(data);

    Node *res = func(data);
    check_error(res);

    Node **additional_node = &res;

    Node *last_func = NULL;
    while (*additional_node)
    {
        (*additional_node)->right = func(data);
        last_func = *additional_node;
        additional_node = &((*additional_node)->right);
    }

    // func_stmt -> func -> func_header -> func_frame_info -> {func_arg}?
    if (last_func->left->left->right->right)
    {
        return NULL;
    }
    return res;
}

Node *func(struct ParserData *data)
{
    assert(data);

    if (!is_func)
        return NULL;
    data->index++;

    Node *func_name = id(data);
    check_error(func_name);

    if (is_dublicate(data->symbol_table, func_name->data))
    {
        dublicate_message(data, func_name->data);
        return NULL;
    }

    if (!is_func_args)
        return NULL;
    data->index++;

    struct Symbol *sym = add_function(data->symbol_table, func_name->data, 0);

    int param_count = 0;

    data->symbol_table->curr_depth++;
    Node *arg_node = func_params(data, &param_count);
    data->symbol_table->curr_depth--;

    data->curr_func_frame_size = (size_t)param_count;

    func_name->unique_id = sym->unique_id;
    sym->param_count = param_count;

    Node *func_body = block(data);
    check_error(func_body);

    Node *func_frame_info = make_new_node(DT_STMT, NODE_FUNC_FRAME_INFO,
                                          make_number_node((int)data->curr_func_frame_size), arg_node);
    Node *func_header = make_new_node(DT_STMT, NODE_FUNC_HEADER, func_name, func_frame_info);
    Node *func_node = make_new_node(DT_OP, NODE_FUNC, func_header, func_body);

    return make_new_node(DT_STMT, NODE_FUNC_STATEMENT, func_node, NULL);
}

Node *func_params(struct ParserData *data, int *param_count)
{
    assert(data);

    Node *first_param = id(data);
    check_error(first_param);

    struct Symbol *symb = add_variable(data->symbol_table, first_param->data);
    first_param->unique_id = symb->unique_id;

    (*param_count)++;
    Node *func_args_node = make_new_node(DT_STMT, (int)NODE_FUNC_ARG, first_param, NULL);

    if (is_args_devider)
    {
        data->index++;
        func_args_node->right = func_params(data, param_count);
    }
    return func_args_node;
}

Node *block(struct ParserData *data)
{
    assert(data);

    if (!is_block_start)
        return NULL;
    data->index++;

    next_scope(data->symbol_table);

    Node *res = block_body(data);
    Node **additional_node = &res;
    while (*additional_node)
    {
        (*additional_node)->right = block_body(data);
        additional_node = &((*additional_node)->right);
    }

    prev_scope(data->symbol_table);

    if (!is_block_end)
        return NULL;
    data->index++;

    return res;
}

static Node *block_body(struct ParserData *data)
{
    assert(data);

    Node *res = NULL;

    if (is_block_start)
    {
        res = block(data);
    }
    else if (is_if)
    {
        res = if_else(data);
    }
    else if (is_while)
    {
        res = while_loop(data);
    }
    else
    {
        res = op(data);
    }
    check_error(res);

    return make_new_node(DT_STMT, NODE_STATEMENT, res, NULL);
}

Node *if_else(struct ParserData *data)
{
    assert(data);

    if (!is_if)
        return NULL;

    Node *if_node = make_node_by_token(&curr_token);
    data->index++;

    if_node->unique_id = data->next_if_id++;

    if (!is_left_bracket)
        return NULL;
    data->index++;

    Node *eq = bool_expression(data);
    check_error(eq);

    if (!is_right_bracket)
        return NULL;
    data->index++;

    Node *if_block = block(data);
    check_error(if_block);

    Node *else_block = NULL;

    if (is_else)
    {
        data->index++;
        else_block = block(data);
        check_error(else_block);
    }

    if_node->left = eq;
    if_node->right = make_new_unique_node(DT_OP, (enum OperatorNodes)NODE_IF_ELSE, if_node->unique_id, if_block, else_block);
    return if_node;
}

Node *while_loop(struct ParserData *data)
{
    assert(data);

    if (!is_while)
        return NULL;

    Node *while_op = make_node_by_token(&curr_token);
    data->index++;

    while_op->unique_id = data->next_loop_id++;

    if (!is_left_bracket)
        return NULL;
    data->index++;

    Node *eq = bool_expression(data);
    check_error(eq);

    if (!is_right_bracket)
        return NULL;
    data->index++;

    int prev_loop_id = data->last_loop_id;

    data->last_loop_id = while_op->unique_id;
    Node *wh_block_node = block(data);
    data->last_loop_id = prev_loop_id;
    check_error(wh_block_node);

    while_op->left = eq;
    while_op->right = wh_block_node;
    return while_op;
}

Node *op(struct ParserData *data)
{
    assert(data);

    Node *res = NULL;

    if (is_call)
    {
        res = call(data);
    }
    else if (is_init)
    {
        res = init(data);
    }
    else if (is_output)
    {
        res = output(data);
    }
    else if (is_ret)
    {
        res = ret(data);
    }
    else if (is_break)
    {
        res = break_loop(data);
    }
    else
    {
        res = assignation(data);
    }
    check_error(res);

    if (!is_devider)
        return NULL;
    data->index++;

    return res;
}

Node *assignation(struct ParserData *data)
{
    assert(data);

    Node *res1 = id(data);
    check_error(res1);

    if (!is_assignation)
        return NULL;

    Node *op = make_node_by_token(&curr_token);
    data->index++;

    Node *res2 = expression(data);
    check_error(res2);

    int variable_id = get_variable(data->symbol_table, res1->data);
    if (variable_id < 0)
    {
        var_not_found_message(data, res1->data);
        return NULL;
    }

    res1->unique_id = variable_id;

    op->left = res1;
    op->right = res2;
    return op;
}

Node *call(struct ParserData *data)
{
    assert(data);

    if (!is_call)
        return NULL;

    Node *call_node = make_node_by_token(&curr_token);
    data->index++;

    Node *id_node = id(data);
    check_error(id_node);

    if (!is_func_args)
        return NULL;
    data->index++;

    // нет проверки check_error, так как аргументов может и не быть
    int args_count = 0;
    Node *args_node = func_args(data, &args_count);

    int unique_id = get_function(data->symbol_table, id_node->data, args_count);
    if (unique_id < 0)
    {
        func_not_found_message(data, id_node->data, args_count);
        return NULL;
    }

    id_node->unique_id = unique_id;

    call_node->left = id_node;
    call_node->right = args_node;
    return call_node;
}

Node *func_args(struct ParserData *data, int *args_count)
{
    assert(data);

    Node *first_arg = expression(data);
    check_error(first_arg);

    (*args_count)++;
    Node *func_args_node = make_new_node(DT_STMT, (int)NODE_FUNC_ARG, first_arg, NULL);

    if (is_args_devider)
    {
        data->index++;
        func_args_node->right = func_args(data, args_count);
    }
    return func_args_node;
}

Node *init(struct ParserData *data)
{
    assert(data);

    if (!is_init)
        return NULL;

    Node *var_node = make_node_by_token(&curr_token);
    data->index++;

    Node *id_node = id(data);
    check_error(id_node);

    Node *exp_node = NULL;

    if (is_assignation)
    {
        data->index++;
        exp_node = expression(data);
        check_error(exp_node);
    }

    if (is_dublicate(data->symbol_table, id_node->data))
    {
        dublicate_message(data, id_node->data);
        return NULL;
    }

    struct Symbol *symb = add_variable(data->symbol_table, id_node->data);
    id_node->unique_id = symb->unique_id;

    var_node->left = id_node;
    var_node->right = exp_node;
    data->curr_func_frame_size++;
    return var_node;
}

Node *input(struct ParserData *data)
{
    assert(data);

    if (!is_input)
        return NULL;

    Node *node = make_node_by_token(&curr_token);
    data->index++;

    return node;
}

Node *output(struct ParserData *data)
{
    assert(data);

    if (!is_output)
        return NULL;

    Node *op_node = make_node_by_token(&curr_token);
    data->index++;

    Node *expr_node = expression(data);
    check_error(expr_node);

    op_node->left = expr_node;
    return op_node;
}

Node *ret(struct ParserData *data)
{
    assert(data);

    if (!is_ret)
        return NULL;

    Node *op_node = make_node_by_token(&curr_token);
    data->index++;

    Node *expr_node = expression(data);

    op_node->left = expr_node;
    return op_node;
}

Node *break_loop(struct ParserData *data)
{
    assert(data);

    if (!is_break)
        return NULL;

    // 0 - вне цикла
    if (!data->last_loop_id)
        return NULL;

    Node *op_node = make_node_by_token(&curr_token);
    data->index++;
    op_node->unique_id = data->last_loop_id;

    return op_node;
}

Node *bool_expression(struct ParserData *data)
{
    assert(data);

    Node *left = expression(data);
    check_error(left);

    if (!is_comp)
        return NULL;

    Node *op = make_node_by_token(&curr_token);
    data->index++;

    Node *right = expression(data);
    check_error(right);

    op->left = left;
    op->right = right;
    return op;
}

Node *expression(struct ParserData *data)
{
    assert(data);

    Node *res1 = term(data);
    check_error(res1);
    while (is_add_sub)
    {
        Node *op = make_node_by_token(&curr_token);
        data->index++;
        Node *res2 = term(data);
        check_error(res2);
        op->left = res1;
        op->right = res2;
        res1 = op;
    }
    return res1;
}

Node *term(struct ParserData *data)
{
    assert(data);

    Node *res1 = factor(data);
    check_error(res1);
    while (is_mul_div)
    {
        Node *op = make_node_by_token(&curr_token);
        data->index++;
        Node *res2 = factor(data);
        check_error(res2);
        op->left = res1;
        op->right = res2;
        res1 = op;
    }
    return res1;
}

Node *factor(struct ParserData *data)
{
    assert(data);

    Node *res = NULL;

    if (is_left_bracket)
    {
        data->index++;

        res = expression(data);
        check_error(res);

        if (!is_right_bracket)
            return NULL;

        data->index++;
    }
    else if (is_call)
    {
        res = call(data);
    }
    else if (is_input)
    {
        res = input(data);
    }
    else if (is_id)
    {
        res = id(data);
        check_error(res);

        int unique_id = get_variable(data->symbol_table, res->data);
        if (unique_id < 0)
        {
            var_not_found_message(data, res->data);
            return NULL;
        }

        res->unique_id = unique_id;
    }
    else if (is_unary)
    {
        res = unary_op(data);
    }
    else
    {
        res = num(data);
    }

    return res;
}

Node *unary_op(struct ParserData *data)
{
    assert(data);

    if (!is_unary)
        return NULL;

    Node *res = make_node_by_token(&curr_token);

    data->index++;
    if (!is_left_bracket)
        return NULL;
    data->index++;

    Node *arg = expression(data);
    check_error(arg);

    if (!is_right_bracket)
        return NULL;
    data->index++;

    res->left = arg;
    return res;
}

Node *num(struct ParserData *data)
{
    assert(data);

    if (is_num)
    {
        Node *res = make_node_by_token(&curr_token);
        data->index++;
        return res;
    }
    else
        return NULL;
}

Node *id(struct ParserData *data)
{
    assert(data);

    if (is_id)
    {
        Node *res = make_node_by_token(&curr_token);
        data->index++;
        return res;
    }
    else
        return NULL;
}

Node *make_node_by_token(struct Token *token)
{
    assert(token);

    switch (token->token_type)
    {
    case TT_NUM:
        return make_new_node(DT_NUM, token->data, NULL, NULL);
    case TT_ID:
        return make_new_node(DT_ID, token->data, NULL, NULL);
    case TT_OP:
        switch ((enum LexerOperators)token->data)
        {
        case OP_VAR:
            return make_new_node(DT_OP, (int)NODE_VAR, NULL, NULL);
        case OP_ASSIGN:
            return make_new_node(DT_OP, (int)NODE_ASSIGNATION, NULL, NULL);
        case OP_ADD:
            return make_new_node(DT_OP, (int)NODE_ADD, NULL, NULL);
        case OP_SUB:
            return make_new_node(DT_OP, (int)NODE_SUB, NULL, NULL);
        case OP_MUL:
            return make_new_node(DT_OP, (int)NODE_MUL, NULL, NULL);
        case OP_DIV:
            return make_new_node(DT_OP, (int)NODE_DIV, NULL, NULL);
        case OP_SQRT:
            return make_new_node(DT_OP, (int)NODE_SQRT, NULL, NULL);
        case OP_GT:
            return make_new_node(DT_OP, (int)NODE_GT, NULL, NULL);
        case OP_LT:
            return make_new_node(DT_OP, (int)NODE_LT, NULL, NULL);
        case OP_EQ:
            return make_new_node(DT_OP, (int)NODE_EQ, NULL, NULL);
        case OP_NEQ:
            return make_new_node(DT_OP, (int)NODE_NEQ, NULL, NULL);
        case OP_IF:
            return make_new_node(DT_OP, (int)NODE_IF, NULL, NULL);
        case OP_WHILE:
            return make_new_node(DT_OP, (int)NODE_WHILE, NULL, NULL);
        case OP_BREAK:
            return make_new_node(DT_OP, (int)NODE_BREAK, NULL, NULL);
        case OP_FUNC:
            return make_new_node(DT_OP, (int)NODE_FUNC, NULL, NULL);
        case OP_RET:
            return make_new_node(DT_OP, (int)NODE_RET, NULL, NULL);
        case OP_CALL:
            return make_new_node(DT_OP, (int)NODE_CALL, NULL, NULL);
        case OP_INPUT:
            return make_new_node(DT_OP, (int)NODE_INPUT, NULL, NULL);
        case OP_OUTPUT:
            return make_new_node(DT_OP, (int)NODE_OUTPUT, NULL, NULL);
        default:
            LOG("WARNING: incorrect token op type to make node, return NULL!");
            return NULL;
        }
    default:
        LOG("БЛЯЯЯЯЯ ЧЕ ЗА ХУЙНЯ Я ЕЕ МАМУ ЕБАЛ");
        return NULL;
    }
}

const char *get_str_statement_node(enum StatementNodes node)
{
    return STR_STATEMENT_NODES[node];
}

const char *get_str_operator_node(enum OperatorNodes node)
{
    return STR_OPERATOR_NODES[node];
}

int is_unique_id_operator(enum OperatorNodes op)
{
    return op == NODE_IF || op == NODE_IF_ELSE || op == NODE_WHILE || op == NODE_BREAK;
}
