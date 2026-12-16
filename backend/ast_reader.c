#include "ast_reader.h"
#include <assert.h>
#include <stddef.h>
#include <ctype.h>
#include "bin_tree.h"
#include "my_string.h"
#include "log.h"
#include "string.h"
#include "mem_allocator.h"

static void skip_comments(struct ReaderData *data);
static void skip_spaces(struct ReaderData *data);
static int compare_keyword(struct ReaderData *data, const char *kw);

Node *grammar(struct String *string, struct NamesTable *names_table)
{
    assert(string);
    assert(string->p);
    assert(names_table);
    assert(names_table->table);

    struct ReaderData data = {
        .string = string,
        .str = string->p,
        .length = string->length,
        .index = 0,
        .table = names_table,
    };

    skip_comments(&data);
    skip_spaces(&data);

    if (names(&data))
    {
        LOG("ERROR: incorrect format, should be names block");
        return NULL;
    }

    skip_spaces(&data);

    if (data.str[data.index] != '(')
    {
        LOG("ERROR: incorrect format, should be '(");
        return NULL;
    }
    data.index++;

    Node *root = op(&data);
    if (!root)
    {
        LOG("ERROR: cant parse AST");
        free_all();
        return NULL;
    }

    if (data.str[data.index] != ')')
    {
        LOG("ERROR: there is should be ')' after operators block");
        free_all();
        return NULL;
    }
    data.index++;

    if (data.str[data.index] != '$')
    {
        LOG("ERROR: there is should be '$' in the end of AST file");
        free_all();
        return NULL;
    }

    return root;
}

// 0 - OK, 1 - NOT OK
int names(struct ReaderData *data)
{
    assert(data);

    if (data->str[data->index] != '(')
    {
        LOG("ERROR: should be a '(' symbol!");
        return 1;
    }
    data->index++;

    if (compare_keyword(data, "NAMES"))
        return 1;

    struct Name name_obj = {.name = "ALLAH"};

    while (name_obj.name)
    {
        skip_spaces(data);
        name_obj = name(data);
        if (name_obj.name)
        {
            data->table->table[data->table->length++] = name_obj;
            FLOG("Name %d = %s", name_obj.id, name_obj.name);
        }
    }

    if (data->str[data->index] != ')')
    {
        LOG("ERROR: there is should be ') after names");
        return 1;
    }
    data->index++;

    return 0;
}

struct Name name(struct ReaderData *data)
{
    assert(data);

    if (data->str[data->index] != '(')
    {
        return (struct Name){};
    }
    data->index++;

    size_t old_ind = data->index;
    int num = string_to_num(data->string, &data->index);

    if (old_ind == data->index)
    {
        LOG("Error: get sth else instead of number!");
        return (struct Name){};
    }

    skip_spaces(data);

    old_ind = data->index;
    while (data->index < data->length && data->str[data->index] != ')')
        data->index++;

    if (old_ind == data->index)
    {
        LOG("ERROR: the name of variable was skipped");
        return (struct Name){};
    }
    if (data->index == data->length)
    {
        LOG("ERROR: string can not ends without ')'");
        return (struct Name){};
    }

    void *p = allocate(sizeof(char) * (data->index - old_ind + 1));
    if (!p)
    {
        LOG("ERROR: can not allocate memory for name in table");
        return (struct Name){};
    }

    memcpy(p, data->str + old_ind, data->index - old_ind);
    ((char *)p)[data->index - old_ind] = '\0';

    data->index++;

    return (struct Name){.name = (char *)p, .id = num};
}

Node *op(struct ReaderData *data)
{
    assert(data);

    Node *op_node = op_type(data);
    if (!op_node)
        return NULL;

    skip_spaces(data);

    size_t old_ind = data->index;
    int unique_id = string_to_num(data->string, &data->index);

    if (old_ind != data->index)
    {
        skip_spaces(data);
        op_node->unique_id = unique_id;
    }

    Node *child_left = child(data);

    skip_spaces(data);

    Node *child_right = child(data);

    op_node->left = child_left;
    op_node->right = child_right;
    return op_node;
}

Node *child(struct ReaderData *data)
{
    assert(data);

    if (!compare_keyword(data, "NIL"))
        return NULL;

    if (data->str[data->index] != '(')
    {
        LOG("NET SKOBKI(: '%c'", data->str[data->index]);
        return NULL;
    }
    data->index++;

    Node *res = NULL;

    res = number(data);

    if (!res)
        res = id(data);

    if (!res)
        res = op(data);

    if (!res)
    {
        LOG("ERROR: UNKNOWN op name");
        return NULL;
    }

    if (data->str[data->index] != ')')
    {
        LOG("NET SKOBKI)");
        return NULL;
    }
    data->index++;
    return res;
}

Node *op_type(struct ReaderData *data)
{
    assert(data);

    size_t old_ind = data->index;
    for (size_t i = 0; i < STATEMENT_NODES_COUNT; i++)
    {
        if (!compare_keyword(data, STR_STATEMENT_NODES[i]))
            return make_new_node(DT_STMT, (enum StatementNodes)i, NULL, NULL);
        data->index = old_ind;
    }
    for (size_t i = 0; i < OPERATOR_NODES_COUNT; i++)
    {
        if (!compare_keyword(data, STR_OPERATOR_NODES[i]))
            return make_new_node(DT_OP, (enum OperatorNodes)i, NULL, NULL);
        data->index = old_ind;
    }
    return NULL;
}

Node *id(struct ReaderData *data)
{
    assert(data);

    if (compare_keyword(data, "ID"))
        return NULL;

    size_t old_ind = data->index;
    int name_id = string_to_num(data->string, &data->index);

    if (old_ind == data->index)
    {
        LOG("Error: get sth else instead of number!");
        return NULL;
    }

    old_ind = data->index;
    int unique_id = string_to_num(data->string, &data->index);

    if (old_ind == data->index)
    {
        LOG("Error: get sth else instead of number!");
        return NULL;
    }

    return make_id_node(name_id, unique_id);
}

Node *number(struct ReaderData *data)
{
    assert(data);

    if (compare_keyword(data, "NUM"))
        return NULL;

    size_t old_ind = data->index;
    int num = string_to_num(data->string, &data->index);

    if (old_ind == data->index)
    {
        LOG("Error: get sth else instead of number!");
        return NULL;
    }
    return make_number_node(num);
}

static void skip_comments(struct ReaderData *data)
{
    assert(data);

    while (data->index < data->length && data->str[data->index] == '#')
    {
        while (data->index < data->length && data->str[data->index] != '\n')
            data->index++;
        data->index++;
    }
}

static void skip_spaces(struct ReaderData *data)
{
    assert(data);

    while (data->index < data->length && isspace(data->str[data->index]))
        data->index++;
}

// 0 - OK, 1 - NOT OK
static int compare_keyword(struct ReaderData *data, const char *kw)
{
    assert(data);
    assert(kw);

    size_t old_ind = data->index;
    size_t i = 0;

    while (old_ind + i < data->length && kw[i] && data->str[old_ind + i] == kw[i])
        i++;

    if (kw[i] != '\0')
        return 1;

    char next = data->str[old_ind + i];
    if (!isspace(next) && next != ')')
        return 1;

    data->index = old_ind + i;
    return 0;
}

struct Name get_name_by_id(struct NamesTable *names_table, int id)
{
    assert(names_table);
    assert(0 <= id && id < (int)names_table->length);
    return names_table->table[id];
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
