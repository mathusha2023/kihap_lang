#include "code_generator.h"
#include <stdio.h>
#include <assert.h>
#include "log.h"
#include "bin_tree.h"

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

    fprintf(data->file, "%s %s %s ", get_output_str_operator((enum OperatorNodes)node->data),
            get_name_by_id(data->names_table, header->left->data).name, FUNC_ARGS);
    generate_func_params(data, header->right->right);
    fprintf(data->file, "\n");

    generate_block_body(data, node->right);
}

void generate_func_params(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    if (!node)
        return;

    fprintf(data->file, "%s%c ", get_name_by_id(data->names_table, node->left->data).name, ARGS_DEVIDER);
    generate_func_params(data, node->right);
}

void generate_block_body(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);

    LOG("TYPE = %s", tree_get_str_node_data_type(node->type));
    LOG("DATA = %s", get_str_statement_node((enum StatementNodes)node->data));

    assert(node->type == DT_STMT && node->data == (int)NODE_STATEMENT);

    fprintf(data->file, "%s\n", START_BLOCK);
    data->depth++;
    while (node)
    {
        generate_op(data, node->left);
        node = node->right;
    }
    data->depth--;
    fprintf(data->file, "%s\n", END_BLOCK);
}

void generate_op(struct CodeGeneratorData *data, Node *node)
{
    assert(data);

    assert(node);

    switch (node->type)
    {
    case DT_NUM:
        if (node->data <= 0 || node->data > (int)NUMBERS_COUNT)
            fprintf(data->file, " %d ", node->data);
        else
            fprintf(data->file, " %s ", OUTPUT_STR_NUMBERS[node->data - 1]);
        break;
    case DT_ID:
        fprintf(data->file, " %s ", get_name_by_id(data->names_table, node->data).name);
        break;
    case DT_OP:
    {
        const char *str_op = get_output_str_operator((enum OperatorNodes)node->data);

        switch ((enum OperatorNodes)node->data)
        {
        case NODE_VAR:
            fprintf(data->file, "%s %s", str_op, get_name_by_id(data->names_table, node->left->data).name);
            if (node->right)
            {
                fprintf(data->file, " %s ", get_output_str_operator(NODE_ASSIGNATION));
                generate_op(data, node->right);
            }
            fprintf(data->file, "%c\n", DEVIDER);
            break;

        case NODE_ASSIGNATION:
            fprintf(data->file, "%s %s ", get_name_by_id(data->names_table, node->left->data).name, str_op);
            generate_op(data, node->right);
            fprintf(data->file, "%c\n", DEVIDER);
            break;

        case NODE_ADD:
        case NODE_SUB:
        case NODE_MUL:
        case NODE_DIV:
            fprintf(data->file, "%c", LEFT_BRACKET);
            generate_op(data, node->left);
            fprintf(data->file, " %s ", str_op);
            generate_op(data, node->right);
            fprintf(data->file, "%c", RIGHT_BRACKET);
            break;

        case NODE_SQRT:
            fprintf(data->file, " %s%c", str_op, LEFT_BRACKET);
            generate_op(data, node->left);
            fprintf(data->file, "%c", RIGHT_BRACKET);
            break;

        case NODE_INPUT:
            fprintf(data->file, " %s ", str_op);
            break;

        case NODE_OUTPUT:
            fprintf(data->file, "%s ", str_op);
            generate_op(data, node->left);
            fprintf(data->file, "%c\n", DEVIDER);
            break;

        case NODE_IF:
            generate_if_op(data, node);
            break;

        case NODE_WHILE:
            generate_while_op(data, node);
            break;

        case NODE_BREAK:
            fprintf(data->file, "%s%c\n", str_op, DEVIDER);
            break;

        case NODE_RET:
            fprintf(data->file, "%s ", str_op);
            if (node->left)
                generate_op(data, node->left);
            fprintf(data->file, "%c\n", DEVIDER);
            break;

        case NODE_CALL:
            generate_call_op(data, node);
            break;

        default:
            LOG("TYFKGUYHILJOK:L");
            return;
        }
        break;
    }
    case DT_ERROR:
    case DT_STMT:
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

    fprintf(data->file, "%s %c", get_output_str_operator(NODE_IF), LEFT_BRACKET);

    generate_op(data, cond_node->left);
    fprintf(data->file, " %s ", get_output_str_operator((enum OperatorNodes)cond_node->data));
    generate_op(data, cond_node->right);

    fprintf(data->file, "%c\n", RIGHT_BRACKET);

    Node *if_else_node = node->right;

    generate_block_body(data, if_else_node->left);

    if (if_else_node->right)
    {
        fprintf(data->file, "%s\n", get_output_str_operator(NODE_IF_ELSE));
        generate_block_body(data, if_else_node->right);
    }
}

void generate_while_op(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_WHILE);

    Node *cond_node = node->left;

    fprintf(data->file, "%s %c", get_output_str_operator(NODE_WHILE), LEFT_BRACKET);

    generate_op(data, cond_node->left);
    fprintf(data->file, " %s ", get_output_str_operator((enum OperatorNodes)cond_node->data));
    generate_op(data, cond_node->right);

    fprintf(data->file, "%c\n", RIGHT_BRACKET);

    generate_block_body(data, node->right);
}

void generate_call_op(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_CALL);

    fprintf(data->file, "%c%s %s %s ", LEFT_BRACKET, get_output_str_operator(NODE_CALL),
            get_name_by_id(data->names_table, node->left->data).name, FUNC_ARGS);
    generate_func_args(data, node->right);
    fprintf(data->file, "%c\n", RIGHT_BRACKET);
}

void generate_func_args(struct CodeGeneratorData *data, Node *node)
{
    assert(data);
    if (!node)
        return;

    generate_op(data, node->left);
    fprintf(data->file, "%c ", ARGS_DEVIDER);
    generate_func_args(data, node->right);
}

const char *get_output_str_operator(enum OperatorNodes op)
{
    return OUTPUT_STR_OPERATORS[op];
}
