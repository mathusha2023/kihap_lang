#include "code_generator.h"
#include <stdio.h>
#include <assert.h>
#include "log.h"
#include "bin_tree.h"
#include "generator_dsl.h"

int generate_tkd_file(const char *tkd_file_name, struct BinTree *ast, struct NamesTable *names_table)
{
    assert(tkd_file_name);
    assert(ast);
    assert(names_table);

    FLOG("Starting tkd file generation!");

    FILE *file = fopen(tkd_file_name, "w");
    if (!file)
    {
        LOG("ERROR: can not open asm file %s to write", tkd_file_name);
        return 1;
    }

    struct CodeGeneratorData data = {
        .file = file,
        .ast_root = ast->root,
        .names_table = names_table,
    };

    generate_tkd_by_root(&data, ast->root);
    fclose(file);

    FLOG("End generating tkd file!");

    return 0;
}

void generate_tkd_by_root(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_STMT && node->data == (int)NODE_FUNC_STATEMENT);

    while (node)
    {
        generate_func_code(data, node->left);
        node = node->right;
    }
}

void generate_func_code(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_FUNC);

    Node *header = node->left;

    EMIT_FUNC_HEAD();
    generate_func_params(data, header->right->right);
    NEW_LINE();

    generate_block_body(data, node->right);
    NEW_LINE();
}

void generate_func_params(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    if (!node)
        return;

    EMIT_FUNC_PARAM();
    generate_func_params(data, node->right);
}

void generate_block_body(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);

    assert(node->type == DT_STMT && node->data == (int)NODE_STATEMENT);

    EMIT_START_BLOCK();
    data->depth++;
    while (node)
    {
        generate_op(data, node->left);
        node = node->right;
    }
    data->depth--;
    EMIT_END_BLOCK();
}

void generate_op(struct CodeGeneratorData *data, Node *node)
{
    assert(data);

    assert(node);

    switch (node->type)
    {
    case DT_NUM:
        if (node->data <= 0 || node->data > (int)NUMBERS_COUNT)
            EMIT_NUMBER();
        else
            EMIT_STR_NUMBER();
        break;
    case DT_ID:
        EMIT_ID();
        break;
    case DT_OP:
    {
        const char *str_op = get_output_str_operator((enum OperatorNodes)node->data);

        switch ((enum OperatorNodes)node->data)
        {
        case NODE_VAR:
            EMIT_VAR();
            break;

        case NODE_ASSIGNATION:
            EMIT_ASSIGNATION();
            break;

        case NODE_ADD:
        case NODE_SUB:
        case NODE_MUL:
        case NODE_DIV:
            EMIT_ARITHMETIC();
            break;

        case NODE_SQRT:
            EMIT_UNARY_OP();
            break;

        case NODE_INPUT:
            EMIT_INPUT();
            break;

        case NODE_OUTPUT:
            EMIT_OUTPUT();
            break;

        case NODE_IF:
            generate_if_op(data, node);
            break;

        case NODE_WHILE:
            generate_while_op(data, node);
            break;

        case NODE_BREAK:
            EMIT_BREAK();
            break;

        case NODE_RET:
            EMIT_RET();
            break;

        case NODE_CALL:
            EMIT_CALL();
            break;

        default:
            LOG("TYFKGUYHILJOK:L");
            return;
        }
        break;
    }
    case DT_STMT:
        generate_block_body(data, node);
        break;
    case DT_ERROR:
    default:
        LOG("AAKJLHKJHD POLNAYA ZHOPA CHTOOOOOO");
        return;
    }
}

void generate_if_op(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_IF);

    Node *cond_node = node->left;

    EMIT_IF_OP();
    EMIT_CONDITION_BLOCK();

    Node *if_else_node = node->right;

    generate_block_body(data, if_else_node->left);

    if (if_else_node->right)
    {
        EMIT_ELSE_OP();
        generate_block_body(data, if_else_node->right);
    }
}

void generate_while_op(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_WHILE);

    Node *cond_node = node->left;

    EMIT_WHILE_OP();
    EMIT_CONDITION_BLOCK();

    generate_block_body(data, node->right);
}

void generate_func_args(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    if (!node)
        return;

    EMIT_FUNC_ARG();
    generate_func_args(data, node->right);
}

const char *get_output_str_operator(enum OperatorNodes op)
{
    return OUTPUT_STR_OPERATORS[op];
}
