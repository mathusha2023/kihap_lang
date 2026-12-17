#include "reversed_frontend.h"
#include <assert.h>
#include "config.h"
#include "log.h"
#include "ast_reader.h"
#include "bin_tree.h"
#include "files.h"
#include "my_string.h"
#include "code_generator.h"

int run_reversed_frontend(const char *input_filename, const char *output_filename)
{
    assert(input_filename);
    assert(output_filename);

    struct Name names_arr[MAX_NAMES_COUNT] = {};
    struct NamesTable names_table = {.table = names_arr};
    struct String ast_string = {};

    int res = read_file_to_string(input_filename, &ast_string);
    if (res)
    {
        LOG("ERROR: can not read data from file %s", input_filename);
        return 1;
    }

    Node *ast = grammar(&ast_string, &names_table);
    if (!ast)
    {
        LOG("ERROR: cant parse AST from file %s", input_filename);
        return 1;
    }

    struct BinTree tree = {};
    tree.root = ast;
    tree.n_nodes = count_nodes(tree.root);

    tree_dump(&tree, &names_table);

    res = generate_tkd_file(output_filename, &tree, &names_table);
    if (res)
    {
        LOG("ERROR whilw generating code: %d", res);
        return res;
    }

    FLOG("Successful generated code!");

    return res;
}
