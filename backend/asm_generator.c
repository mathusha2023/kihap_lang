#include "asm_generator.h"
#include <stdio.h>
#include <assert.h>
#include "bin_tree.h"
#include "ast_reader.h"
#include "log.h"
#include "generator_dsl.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wswitch-enum"

const static size_t MAX_HEADER_LENGTH = 100;

static void generate_if_op(struct ASMGeneratorData *data, Node *node);
static void generate_while_op(struct ASMGeneratorData *data, Node *node);
static void generate_ret_op(struct ASMGeneratorData *data, Node *node);
static void generate_call_op(struct ASMGeneratorData *data, Node *node);

int generate_asm_file(const char *asm_file_name, struct BinTree *ast, struct NamesTable *names_table)
{
    assert(asm_file_name);
    assert(ast);
    assert(names_table);

    FLOG("Starting ASM generation!");

    FILE *file = fopen(asm_file_name, "w");
    if (!file)
    {
        LOG("ERROR: can not open asm file %s to write", asm_file_name);
        return 1;
    }

    struct ASMGeneratorData data = {
        .file = file,
        .ast_root = ast->root,
        .names_table = names_table,
    };

    int res = generate_asm_by_root(&data, ast->root);
    fclose(file);

    FLOG("End generating asm. Status: %d", res);

    return res;
}

int generate_asm_by_root(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_STMT && node->data == (int)NODE_FUNC_STATEMENT);

    HEADER_SPACE(); // место для джампа на main

    int last_func_id = -1;
    while (node)
    {
        int unique_id = generate_func_asm(data, node->left);
        if (unique_id < 0)
        {
            LOG("ERROR: can not generate func asm (last successful func: id %d)", last_func_id);
            return 1;
        }
        last_func_id = unique_id;
        node = node->right;
    }

    rewind(data->file);
    EMIT_CALL_MAIN();
    EMIT_HLT();
    return 0;
}

// returns unique_id of function or < 0 if error
int generate_func_asm(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_FUNC);

    Node *header = node->left;
    Node *frame_info = header->right;
    assert(frame_info->left);

    data->curr_func_id = header->left->unique_id;
    data->curr_func_name = get_name_by_id(data->names_table, header->left->data);
    data->curr_func_frame_size = frame_info->left->data;

    EMIT_FUNC();

    generate_block_body(data, node->right);
    data->depth++; // увеличение для базового ретерна на том же уровне что и тело функции

    BLANK_LINE();
    EMIT_PUSH("0", "func %s auto-ret with default value 0", data->curr_func_name.name);
    EMIT_POP("AX", "func %s auto-ret with default value 0", data->curr_func_name.name);
    EMIT_RET("", "func %s auto-ret with default value 0", data->curr_func_name.name);
    BLANK_LINE();

    data->depth--;

    return header->left->unique_id;
}

void generate_block_body(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_STMT && node->data == (int)NODE_STATEMENT);

    data->depth++;
    while (node)
    {
        generate_op(data, node->left);
        node = node->right;
    }
    data->depth--;
}

void generate_op(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);

    BLANK_LINE();

    switch (node->type)
    {
    case DT_NUM:
        EMIT_MSG("; Pushing number %d...", node->data);
        PUSH_NUM_NODE();
        break;
    case DT_ID:
        EMIT_MSG("; Pushing variable %s...", NAME(node->data));
        PUSH_VAR_NODE();
        break;
    case DT_OP:
    {
        EMIT_MSG("; Pushing op %s", get_str_operator_node((enum OperatorNodes)node->data));
        switch ((enum OperatorNodes)node->data)
        {
        case NODE_VAR:
            if (node->right)
                ASSIGN();
            break;

        case NODE_ASSIGNATION:
            ASSIGN();
            break;

        case NODE_ADD:
            generate_op(data, node->left);
            generate_op(data, node->right);
            EMIT_ADD();
            break;

        case NODE_SUB:
            generate_op(data, node->left);
            generate_op(data, node->right);
            EMIT_SUB();
            break;

        case NODE_MUL:
            generate_op(data, node->left);
            generate_op(data, node->right);
            EMIT_MUL();
            break;

        case NODE_DIV:
            generate_op(data, node->left);
            generate_op(data, node->right);
            EMIT_DIV();
            break;

        case NODE_SQRT:
            generate_op(data, node->left);
            EMIT_SQRT();
            break;

        case NODE_INPUT:
            EMIT_IN();
            break;

        case NODE_OUTPUT:
            generate_op(data, node->left);
            EMIT_OUT();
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
            generate_ret_op(data, node);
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
    case DT_STMT:
        generate_block_body(data, node);
        break;
    case DT_ERROR:
    default:
        LOG("AAKJLHKJHD POLNAYA ZHOPA lksfjnlk");
        return;
    }

    BLANK_LINE();
}

static void generate_if_op(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_IF);

    int if_ind = node->unique_id;

    BLANK_LINE();
    EMIT_MSG("; Starts %zu IF block", if_ind);
    BLANK_LINE();

    Node *cond_node = node->left;

    EMIT_MSG("; Left Condition");
    generate_op(data, cond_node->left);

    BLANK_LINE();

    EMIT_MSG("; Right Condition");
    generate_op(data, cond_node->right);

    BLANK_LINE();

    EMIT_JUMP((enum OperatorNodes)cond_node->data, IF_LABEL);

    Node *if_else_node = node->right;
    if (if_else_node->right) // если есть ELSE
    {
        EMIT_MSG("; ELSE %zu block body", if_ind);
        generate_block_body(data, if_else_node->right);
        EMIT_MSG("; ELSE %zu block body end\n", if_ind);
    }

    EMIT_JMP(ENDIF_LABEL);
    BLANK_LINE();

    EMIT_MSG("; IF %zu block body", if_ind);
    EMIT_LABEL(IF_LABEL);
    generate_block_body(data, if_else_node->left);
    EMIT_MSG("; IF %zu block body end", if_ind);

    BLANK_LINE();

    EMIT_LABEL(ENDIF_LABEL);
    BLANK_LINE();
    EMIT_MSG("; End %zu IF block\n", if_ind);
}

static void generate_while_op(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_WHILE);

    int while_ind = node->unique_id;

    BLANK_LINE();

    EMIT_MSG("; Starts %zu WHILE block\n", while_ind);
    EMIT_LABEL(WHILE_LABEL);

    data->depth++;
    Node *cond_node = node->left;

    BLANK_LINE();

    EMIT_MSG("; Left Condition");
    generate_op(data, cond_node->left);

    BLANK_LINE();

    EMIT_MSG("; Right Condition");
    generate_op(data, cond_node->right);

    BLANK_LINE();

    EMIT_JUMP((enum OperatorNodes)cond_node->data, WHILE_BODY_LABEL);

    BLANK_LINE();

    EMIT_MSG("; If condition false - end while");
    EMIT_JMP(WHILE_END_LABEL);

    BLANK_LINE();

    EMIT_LABEL(WHILE_BODY_LABEL);

    generate_block_body(data, node->right);
    EMIT_JMP(WHILE_LABEL);

    BLANK_LINE();

    data->depth--;
    EMIT_LABEL(WHILE_END_LABEL);

    BLANK_LINE();

    EMIT_MSG("; End %zu WHILE block\n", while_ind);
    while_ind++;
}

static void generate_ret_op(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_RET);

    BLANK_LINE();
    if (!node->left) // по умолчанию функции возвращают 0
        EMIT_PUSH("0", "default func %s return value", data->curr_func_name.name);
    else
        generate_op(data, node->left);

    EMIT_POP("AX", "");
    EMIT_RET("", "function %s", data->curr_func_name.name);
    BLANK_LINE();
}

static void generate_call_op(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_CALL);

    int args_count = 0;
    push_func_arg(data, node->right, &args_count);

    EMIT_PUSH_FRAME();

    for (size_t i = (size_t)args_count; i > 0; i--)
    {
        EMIT_PUSH_ARG(i - 1);
    }

    EMIT_CALL();

    EMIT_POP_FRAME();
    EMIT_PUSH("AX", "");
}

void push_func_arg(struct ASMGeneratorData *data, Node *node, int *args_count)
{
    assert(data);

    if (!node)
        return;

    assert(node->type == DT_STMT && node->data == (int)NODE_FUNC_ARG);

    (*args_count)++;

    generate_op(data, node->left);
    push_func_arg(data, node->right, args_count);
}

#pragma GCC diagnostic pop
