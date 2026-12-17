#include "bin_tree.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mem_allocator.h"
#include "log.h"
#include "config.h"
#include "graphviz.h"
#include "ast_reader.h"

Node *make_new_node(enum NodeDataType type, int data, Node *left, Node *right)
{
    return make_new_unique_node(type, data, -1, left, right);
}

Node *make_new_unique_node(enum NodeDataType type, int data, int unique_id, Node *left, Node *right)
{
    Node *new_node = (Node *)allocate(sizeof(Node));
    if (!new_node)
    {
        FLOG("Error while allocating memory for node with value %d", data);
        return NULL;
    }

    new_node->type = type;
    new_node->data = data;
    new_node->unique_id = unique_id;
    new_node->left = left;
    new_node->right = right;

    return new_node;
}

Node *make_number_node(int num)
{
    return make_new_node(DT_NUM, num, NULL, NULL);
}

Node *make_id_node(int name_id, int unique_id)
{
    Node *node = make_new_node(DT_ID, name_id, NULL, NULL);
    if (!node)
        return NULL;

    node->unique_id = unique_id;
    return node;
}

// глубокое копирование узла (т.е. также копируем все его подузлы)
Node *copy_node(Node *node)
{
    if (!node)
        return NULL;

    return make_new_unique_node(node->type, node->data, node->unique_id, copy_node(node->left), copy_node(node->right));
}

size_t count_tree_size(struct BinTree *tree)
{
    assert(tree);

    return count_nodes(tree->root);
}

size_t count_nodes(Node *node)
{
    if (!node)
        return 0;
    return count_nodes(node->left) + count_nodes(node->right) + 1;
}

void dump_node(Node *node)
{
    assert(node);

    switch (node->type)
    {
    case DT_NUM:
        return LOG("Node(DT_NUM, %d)", node->data);
    case DT_ID:
        return LOG("Node(DT_ID, %d)", node->data);
    case DT_OP:
        return LOG("Node(DT_OP, %s)", get_str_operator_node((enum OperatorNodes)node->data));
    case DT_STMT:
        return LOG("Node(DT_STMT, %s)", get_str_statement_node((enum StatementNodes)node->data));
    case DT_ERROR:
        return LOG("Node(DT_ERROR)");
    default:
        return LOG("AUSHKSHKDH");
    }
}

void tree_dump(struct BinTree *tree, struct NamesTable *names_table)
{
    assert(tree);

    FLOG("<h2>TREE [%p] DUMP:</h2>", tree);
    FLOG("tree->n_nodes = %zu", tree->n_nodes);
    FLOG("tree->root = %p", tree->root);

    // с учетом 2 по \0 в константах можно не делать +2, но так надежнее)
    char graph_dir_path[sizeof(LOG_DIRECTORY) + sizeof(GRAPH_DIRECTORY) + 2] = {};
    if (snprintf(graph_dir_path, sizeof(graph_dir_path), "%s/%s", LOG_DIRECTORY, GRAPH_DIRECTORY) < 0)
    {
        FLOG("Error: can not write graph_dir_path to buffer");
        return;
    }

    create_folder_if_not_exists(graph_dir_path);

    char filename[MAX_FILENAME_LENGTH] = {};

    struct timespec ts = {};
    timespec_get(&ts, TIME_UTC);
    struct tm *local_time = localtime(&ts.tv_sec);

    if (snprintf(filename, MAX_FILENAME_LENGTH, "%s/%s/%04d.%02d.%02d_%02d:%02d:%02d:%03ld.png", LOG_DIRECTORY, GRAPH_DIRECTORY,
                 local_time->tm_year + 1900, local_time->tm_mon + 1, local_time->tm_mday,
                 local_time->tm_hour, local_time->tm_min, local_time->tm_sec, ts.tv_nsec) < 0)
    {
        FLOG("Error: can not write graph filename to buf");
        return;
    }

    if (write_graph(tree, filename, names_table))
    {
        FLOG("Error: cant write write graph to file %s", filename);
        return;
    }

    flog_non_formatted("\n\n");
    flog_non_formatted("<img src = \"%s\" alt = \"Здесь должен быть граф связного списка((\">",
                       filename + strlen(LOG_DIRECTORY) + 1);
    flog_non_formatted("\n\n\n\n");
}

const char *tree_get_str_error(enum BinTreeError error)
{
    return STR_BIN_TREE_ERRORS[error];
}

const char *tree_get_str_child_type(enum ChildType child_type)
{
    return STR_BIN_TREE_CHILD_TYPES[child_type];
}

const char *tree_get_str_node_data_type(enum NodeDataType data_type)
{
    return STR_BIN_TREE_NODE_DATA_TYPES[data_type];
}
