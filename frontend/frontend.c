#include "frontend.h"
#include <assert.h>
#include <stdio.h>
#include "files.h"
#include "my_string.h"
#include "log.h"
#include "config.h"
#include "bin_tree.h"
#include "lexer.h"
#include "parser.h"
#include "scopes.h"

static void dump_node_to_file(FILE *file, Node *node);

int run_compiler_frontend(const char *input_filename, const char *output_file_name)
{
    assert(input_filename);
    assert(output_file_name);

    struct String file_string = {};
    int res = read_file_to_string(input_filename, &file_string);
    if (res)
    {
        LOG("ERROR while reading file %s", input_filename);
        return res;
    }

    struct Name names_arr[MAX_NAMES_COUNT] = {};
    struct NamesTable names_table = {.table = names_arr};

    size_t tokens_count = 0;
    struct LexerError lexer_error = {};

    struct Token *tokens = get_tokens(&file_string,
                                      &names_table,
                                      &tokens_count,
                                      &lexer_error);

    free_ptr(file_string.p);

    if (lexer_error.error_type != LE_OK || !tokens)
    {
        LOG("Error while parsing file %s: %s (line %u, pos %u)",
            input_filename, get_str_lexer_error(&lexer_error),
            lexer_error.line, lexer_error.pos);
        return lexer_error.error_type;
    }

    struct BinTree tree = {};
    struct SymbolTable symbol_table = {};
    Node *res_node = grammar(tokens, tokens_count, &names_table, &symbol_table);

    if (res_node->type == DT_ERROR)
    {
        struct Token error_token = tokens[res_node->data];
        LOG("Syntax error at line %u, pos %u", error_token.line, error_token.pos);
        return 1;
    }
    else
    {
        tree.root = res_node;
        tree.n_nodes = count_nodes(res_node);
        tree_dump(&tree, &names_table);
    }

    if (dump_ast_to_file(output_file_name, &tree, &names_table))
    {
        LOG("ERROR while writing AST to file %s", output_file_name);
        return 1;
    }

    // AST и таблица имен освобождается в main с помощью free_all()
    free_ptr(tokens);

    return 0;
}

int dump_ast_to_file(const char *filename,
                     struct BinTree *ast,
                     struct NamesTable *names_table)
{
    assert(filename);
    assert(ast);
    assert(names_table);

    FILE *file = fopen(filename, "w");
    if (!file)
    {
        LOG("Error: can not open file %s to write ast to");
        return 1;
    }

    fprintf(file, "### AST file, check format on https://github.com/mathusha2023/kihap_lang\n\n");
    fprintf(file, "(NAMES\n");
    for (size_t i = 0; i < names_table->length; i++)
    {
        struct Name name = names_table->table[i];
        fprintf(file, "    (%d %s)\n", name.id, name.name);
    }
    fprintf(file, ")\n\n");

    dump_node_to_file(file, ast->root);
    fprintf(file, "$");

    fclose(file);
    return 0;
}

static void dump_node_to_file(FILE *file, Node *node)
{
    assert(file);

    if (!node)
    {
        fprintf(file, "NIL");
        return;
    }

    fprintf(file, "(");

    switch (node->type)
    {
    case DT_NUM:
        fprintf(file, "NUM %d", node->data);
        break;
    case DT_ID:
        fprintf(file, "ID %d %d", node->data, node->unique_id);
        break;
    case DT_OP:
        fprintf(file, "%s ", get_str_operator_node((enum OperatorNodes)node->data));
        if (is_unique_id_operator((enum OperatorNodes)node->data))
            fprintf(file, "%d ", node->unique_id);
        break;
    case DT_STMT:
        fprintf(file, "%s ", get_str_statement_node((enum StatementNodes)node->data));
        break;
    case DT_ERROR:
        return LOG("ERROR WHILE DUMPIMG NODE TO FILE: ERROR NODE EXISTS!!!");
    default:
        return LOG("SUUUUKAAAAA CHTOOOOO BLYATTTTT");
    }

    if (node->type == DT_OP || node->type == DT_STMT)
    {
        dump_node_to_file(file, node->left);
        fprintf(file, " ");
        dump_node_to_file(file, node->right);
    }

    fprintf(file, ")");
}
