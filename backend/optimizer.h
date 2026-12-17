#ifndef OPTIMIZER_C
#define OPTIMIZER_C

#include <stddef.h>
#include "bin_tree.h"
#include "asm_generator.h"

Node *optimize_node(Node *node);

Node *fold_consts(Node *node);
Node *calculate_op(enum OperatorNodes op, int left, int right);

#endif // OPTIMIZER_C
