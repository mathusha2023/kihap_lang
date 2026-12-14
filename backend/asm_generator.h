#ifndef ASM_GENERATOR_H
#define ASM_GENERATOR_H

#include <stdio.h>
#include "bin_tree.h"
#include "asm_generator.h"

struct ASMGeneratorData
{
    FILE *file;
    Node *ast_root;
    struct NamesTable *names_table;
    size_t next_if_ind;
    size_t next_while_ind;
    int depth; // int для формата fprintf'a
    int curr_func_id;
    struct Name curr_func_name;
    int curr_func_arg_id; // -1 если аргументов нет
};

int generate_asm_file(const char *asm_file_name, struct BinTree *ast, struct NamesTable *names_table);
int generate_asm_by_root(struct ASMGeneratorData *data, Node *node);
int generate_func_asm(struct ASMGeneratorData *data, Node *node);
void generate_block_body(struct ASMGeneratorData *data, Node *node);
void generate_op(struct ASMGeneratorData *data, Node *node);

#endif // ASM_GENERATOR_H