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
    int depth; // int для формата fprintf'a
    int curr_func_id;
    struct Name curr_func_name;
    int curr_func_frame_size;
};

int generate_asm_file(const char *asm_file_name, struct BinTree *ast, struct NamesTable *names_table);
int generate_asm_by_root(struct ASMGeneratorData *data, Node *node);
int generate_func_asm(struct ASMGeneratorData *data, Node *node);
void push_func_arg(struct ASMGeneratorData *data, Node *node, int *args_count);
void generate_block_body(struct ASMGeneratorData *data, Node *node);
void generate_op(struct ASMGeneratorData *data, Node *node);

#endif // ASM_GENERATOR_H