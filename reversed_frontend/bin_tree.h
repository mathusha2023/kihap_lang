#ifndef BIN_TREE_H
#define BIN_TREE_H

#include <stddef.h>
#include "ast_reader.h"

enum BinTreeError
{
    TREE_OK,
    TREE_MEMORY_ERROR,
    TREE_INCORRECT_CHILD_TYPE,
};

static const char *STR_BIN_TREE_ERRORS[] = {
    "TREE_OK",
    "TREE_MEMORY_ERROR",
    "TREE_INCORRECT_CHILD_TYPE",
};

enum ChildType
{
    ROOT_CHILD,
    LEFT_CHILD,
    RIGHT_CHILD,
};

static const char *STR_BIN_TREE_CHILD_TYPES[] = {
    "ROOT_CHILD",
    "LEFT_CHILD",
    "RIGHT_CHILD",
};

enum NodeDataType
{
    DT_NUM,
    DT_ID,
    DT_OP,
    DT_STMT,
    DT_ERROR,
};

static const char *STR_BIN_TREE_NODE_DATA_TYPES[] = {
    "DT_NUM",
    "DT_ID",
    "DT_OP",
    "DT_STMT",
    "DT_ERROR",
};

typedef struct Node
{
    enum NodeDataType type;
    int data;

    // для переменных - уникальный номер внутри данной функции, т.е. смещение внутри стэкового фрейма
    // для функций, условий, циклов - действительно уникальный по всей программе номер
    int unique_id;

    Node *left;
    Node *right;
} Node;

struct BinTree
{
    Node *root;
    size_t n_nodes;
};

Node *make_new_node(enum NodeDataType type, int data, Node *left, Node *right);
Node *make_new_unique_node(enum NodeDataType type, int data, int unique_id, Node *left, Node *right);
Node *make_number_node(int num);
Node *make_id_node(int name_id, int unique_id);
Node *copy_node(Node *node);

size_t count_tree_size(struct BinTree *tree);
size_t count_nodes(Node *node);

void dump_node(Node *node);
void tree_dump(struct BinTree *tree, struct NamesTable *names_table);

const char *tree_get_str_error(enum BinTreeError error);
const char *tree_get_str_child_type(enum ChildType child_type);
const char *tree_get_str_node_data_type(enum NodeDataType data_type);

#endif // BIN_TREE_H
