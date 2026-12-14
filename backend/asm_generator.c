#include "asm_generator.h"
#include <stdio.h>
#include <assert.h>
#include "bin_tree.h"
#include "ast_reader.h"
#include "log.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wswitch-enum"

const static size_t MAX_HEADER_LENGTH = 100;
const int BLOCK_OFFSET = 4;

#define OFFSET data->depth *BLOCK_OFFSET, ""

static void generate_if_op(struct ASMGeneratorData *data, Node *node);
static void generate_while_op(struct ASMGeneratorData *data, Node *node);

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

    fprintf(data->file, "%*.s\n\n", (int)MAX_HEADER_LENGTH, ""); // место для джампа на main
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
    fprintf(data->file, "CALL :func%d ; CALL main func\n", last_func_id);
    fprintf(data->file, "HLT ; End programm");
    return 0;
}

// returns unique_id of function or < 0 if error
int generate_func_asm(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_FUNC);

    Node *header = node->left;

    data->curr_func_id = header->left->unique_id;
    data->curr_func_name = get_name_by_id(data->names_table, header->left->data);
    data->curr_func_arg_id = header->right ? header->right->unique_id : -1;

    fprintf(data->file, ":func%d ; %s\n", header->left->unique_id,
            get_name_by_id(data->names_table, header->left->data).name);

    if (header->right)
    {
        fprintf(data->file, "    POP [%d] ; func variable %s\n",
                header->right->unique_id,
                get_name_by_id(data->names_table, header->right->data).name);
    }

    generate_block_body(data, node->right);
    data->depth++; // увеличение для базового ретерна на том же уровне что и тело функции

    fprintf(data->file, "\n%*.sPUSH 0 ; func %s auto-ret with default value 0\n",
            OFFSET, data->curr_func_name.name);
    fprintf(data->file, "%*.sPOP AX ; func %s auto-ret with default value 0\n",
            OFFSET, data->curr_func_name.name);
    fprintf(data->file, "%*.sRET ; func %s auto-ret with default value 0\n\n",
            OFFSET, data->curr_func_name.name);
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

#define assign()                                                                  \
    {                                                                             \
        generate_op(data, node->right);                                           \
        fprintf(data->file, "%*.sPOP [%d] ; %s\n", OFFSET, node->left->unique_id, \
                get_name_by_id(data->names_table, node->left->data).name);        \
    }

void generate_op(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);

    switch (node->type)
    {
    case DT_NUM:
        fprintf(data->file, "%*.sPUSH %d\n", OFFSET, node->data);
        break;
    case DT_ID:
        fprintf(data->file, "%*.sPUSH [%d] ; %s\n", OFFSET, node->unique_id,
                get_name_by_id(data->names_table, node->data).name);
        break;
    case DT_OP:
    {
        switch ((enum OperatorNodes)node->data)
        {
        case NODE_VAR:
            if (node->right)
                assign();
            break;

        case NODE_ASSIGNATION:
            assign();
            break;

        case NODE_ADD:
            generate_op(data, node->left);
            generate_op(data, node->right);
            fprintf(data->file, "%*.sADD\n", OFFSET);
            break;

        case NODE_SUB:
            generate_op(data, node->left);
            generate_op(data, node->right);
            fprintf(data->file, "%*.sSUB\n", OFFSET);
            break;

        case NODE_MUL:
            generate_op(data, node->left);
            generate_op(data, node->right);
            fprintf(data->file, "%*.sMUL\n", OFFSET);
            break;

        case NODE_DIV:
            generate_op(data, node->left);
            generate_op(data, node->right);
            fprintf(data->file, "%*.sDIV\n", OFFSET);
            break;

        case NODE_SQRT:
            generate_op(data, node->left);
            fprintf(data->file, "%*.sSQRT\n", OFFSET);
            break;

        case NODE_INPUT:
            fprintf(data->file, "%*.sIN\n", OFFSET);
            fprintf(data->file, "%*.sPOP [%d] ; %s\n", OFFSET, node->left->unique_id,
                    get_name_by_id(data->names_table, node->left->data).name);
            break;

        case NODE_OUTPUT:
            generate_op(data, node->left);
            fprintf(data->file, "%*.sOUT\n", OFFSET);
            break;

        case NODE_IF:
            generate_if_op(data, node);
            break;

        case NODE_WHILE:
            generate_while_op(data, node);
            break;

        case NODE_BREAK:
            LOG("Когда-нибудь здесь будет бреаке, но пока нит");
            break;

        case NODE_RET:
            if (!node->left) // по умолчанию функции возвращают 0
                fprintf(data->file, "%*.sPUSH 0 ; default func %s return value\n",
                        OFFSET, data->curr_func_name.name);
            else
                generate_op(data, node->left);

            fprintf(data->file, "%*.sPOP AX\n", OFFSET);
            fprintf(data->file, "%*.sRET ; function %s\n", OFFSET, data->curr_func_name.name);
            break;

        case NODE_CALL:

            if (data->curr_func_arg_id >= 0)
                fprintf(data->file,
                        "\n%*.sPUSH [%d] ; save function arg %s to stack for recursion working\n\n",
                        OFFSET, data->curr_func_arg_id, get_name_by_id(data->names_table, data->curr_func_arg_id).name);

            if (node->right) // если есть аргумент пушим его в стэк
            {
                generate_op(data, node->right);
            }
            fprintf(data->file, "%*.sCALL :func%d ; %s\n", OFFSET,
                    node->left->unique_id, get_name_by_id(data->names_table, node->left->data).name);

            if (data->curr_func_arg_id >= 0)
                fprintf(data->file, "\n%*.sPOP [%d] ; popping saved function arg %s\n\n",
                        OFFSET, data->curr_func_arg_id, get_name_by_id(data->names_table, data->curr_func_arg_id).name);

            fprintf(data->file, "%*.sPUSH AX\n", OFFSET);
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

static void generate_if_op(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_IF);

    fprintf(data->file, "\n%*.s; Starts %zu IF block\n", OFFSET, data->next_if_ind);

    Node *cond_node = node->left;

    fprintf(data->file, "%*.s; Left Condition\n", OFFSET);
    generate_op(data, cond_node->left);

    fprintf(data->file, "\n%*.s; Right Condition\n", OFFSET);
    generate_op(data, cond_node->right);

    fprintf(data->file, "\n");

    switch ((enum OperatorNodes)cond_node->data)
    {
    case NODE_GT:
        fprintf(data->file, "%*.sJU :if%zu\n", OFFSET, data->next_if_ind);
        break;
    case NODE_LT:
        fprintf(data->file, "%*.sJB :if%zu\n", OFFSET, data->next_if_ind);
        break;
    case NODE_EQ:
        fprintf(data->file, "%*.sJE :if%zu\n", OFFSET, data->next_if_ind);
        break;
    case NODE_NEQ:
        fprintf(data->file, "%*.sJNE :if%zu\n", OFFSET, data->next_if_ind);
        break;
    default:
        LOG("ERROR: UNDEFINED CONDITION NODE!!!");
        return;
    }

    Node *if_else_node = node->right;
    if (if_else_node->right)
    {
        fprintf(data->file, "\n%*.s; ELSE block body\n", OFFSET);
        generate_block_body(data, if_else_node->right);
        fprintf(data->file, "%*.s; ELSE block body end\n\n", OFFSET);
    }

    fprintf(data->file, "%*.sJMP :endif%zu\n\n", OFFSET, data->next_if_ind);

    fprintf(data->file, "%*.s; IF block body\n", OFFSET);
    fprintf(data->file, "%*.s:if%zu\n", OFFSET, data->next_if_ind);
    generate_block_body(data, if_else_node->left);
    fprintf(data->file, "%*.s; IF block body end\n\n", OFFSET);

    fprintf(data->file, "%*.s:endif%zu\n", OFFSET, data->next_if_ind);
    fprintf(data->file, "\n%*.s; End %zu IF block\n\n", OFFSET, data->next_if_ind);

    data->next_if_ind++;
}

static void generate_while_op(struct ASMGeneratorData *data, Node *node)
{
    assert(data);
    assert(node);
    assert(node->type == DT_OP && node->data == (int)NODE_WHILE);

    fprintf(data->file, "\n%*.s; Starts %zu WHILE block\n\n", OFFSET, data->next_while_ind);
    fprintf(data->file, "%*.s:while%zu\n", OFFSET, data->next_while_ind);

    data->depth++;
    Node *cond_node = node->left;

    fprintf(data->file, "%*.s; Left Condition\n", OFFSET);
    generate_op(data, cond_node->left);

    fprintf(data->file, "\n%*.s; Right Condition\n", OFFSET);
    generate_op(data, cond_node->right);

    fprintf(data->file, "\n");

    switch ((enum OperatorNodes)cond_node->data)
    {
    case NODE_GT:
        fprintf(data->file, "%*.sJU :while%zu_body\n", OFFSET, data->next_while_ind);
        break;
    case NODE_LT:
        fprintf(data->file, "%*.sJB :while%zu_body\n", OFFSET, data->next_while_ind);
        break;
    case NODE_EQ:
        fprintf(data->file, "%*.sJE :while%zu_body\n", OFFSET, data->next_while_ind);
        break;
    case NODE_NEQ:
        fprintf(data->file, "%*.sJNE :while%zu_body\n", OFFSET, data->next_while_ind);
        break;
    default:
        LOG("ERROR: UNDEFINED CONDITION NODE!!!");
        return;
    }

    fprintf(data->file, "\n%*.s; If condition false - end while\n", OFFSET);
    fprintf(data->file, "%*.sJMP :while%zu_end\n\n", OFFSET, data->next_while_ind);
    fprintf(data->file, "%*.s:while%zu_body\n", OFFSET, data->next_while_ind);

    generate_block_body(data, node->right);
    fprintf(data->file, "%*.sJMP :while%zu\n\n", OFFSET, data->next_while_ind);

    data->depth--;
    fprintf(data->file, "%*.s:while%zu_end\n", OFFSET, data->next_while_ind);

    fprintf(data->file, "\n%*.s; End %zu WHILE block\n\n", OFFSET, data->next_while_ind);

    data->next_while_ind++;
}

#pragma GCC diagnostic pop
