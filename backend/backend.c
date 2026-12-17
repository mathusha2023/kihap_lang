#include "backend.h"
#include <assert.h>
#include "config.h"
#include "log.h"
#include "ast_reader.h"
#include "bin_tree.h"
#include "files.h"
#include "my_string.h"
#include "asm_generator.h"
#include "optimizer.h"

int run_compiler_backend(const char *input_filename, const char *output_filename)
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

    FLOG("TREE DUMP BEFORE OPTIMIZATIO");
    tree_dump(&tree, &names_table);

    tree.root = optimize_node(ast);
    tree.n_nodes = count_nodes(tree.root);

    FLOG("TREE DUMP AFTER OPTIMIZATIO");
    tree_dump(&tree, &names_table);

    res = generate_asm_file(output_filename, &tree, &names_table);
    FLOG("End generate asm");

    return res;
}
