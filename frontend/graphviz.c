#include "graphviz.h"
#include <stdio.h>
#include <assert.h>
#include "log.h"
#include "bin_tree.h"
#include "parser.h"
#include "lexer.h"
#include "config.h"

static void draw_node(Node *node, FILE *file, struct NamesTable *names_table);
static void print_op(FILE *file, Node *node);
static const char *graph_get_str_operator_node(enum OperatorNodes node);

int write_graph(struct BinTree *tree, const char *filename, struct NamesTable *names_table)
{
    assert(tree);
    assert(filename);

    if (generate_graph_file(tree, names_table))
    {
        FLOG("Error: can not generate graph");
        return 1;
    }

    char command[MAX_SYS_COMMAND_LENGTH] = {};
    if (snprintf(command, sizeof(command), "dot %s -Tpng -o %s", DOT_FILE_NAME, filename) < 0)
    {
        FLOG("Error: can not write sys command to buf");
        return 1;
    }

    system(command);
    return 0;
}

int generate_graph_file(struct BinTree *tree, struct NamesTable *names_table)
{
    assert(tree);

    FILE *file = fopen(DOT_FILE_NAME, "w");
    if (file == NULL)
    {
        FLOG("Can not open file %s", DOT_FILE_NAME);
        return 1;
    }

    fprintf(file, "digraph {\n");
    fprintf(file, "  rankdir = TB;\n  nodesep=0.6;\n  ranksep=1.0;\n  node [shape = Mrecord; style = filled;];\n\n");

    if (tree->root)
        draw_node(tree->root, file, names_table);

    fprintf(file, "}\n");
    fclose(file);

    return 0;
}

static void draw_node(Node *node, FILE *file, struct NamesTable *names_table)
{
    assert(node);
    assert(file);

    switch (node->type)
    {
    case DT_NUM:
        fprintf(file, "  V%p [fontsize=%d; fontcolor=\"%s\"; label = \"{type = %s | %d}\"; fillcolor=\"%s\"; color=\"%s\"]\n",
                node, NODE_FONT_SIZE, NODE_FONT_COLOR, tree_get_str_node_data_type(node->type), node->data, NUM_FILL_COLOR, NUM_COLOR);
        break;
    case DT_ID:
        fprintf(file, "  V%p [fontsize=%d; fontcolor=\"%s\"; label = \"{type = %s | name_id = %d | %s [%d] }\"; fillcolor=\"%s\"; color=\"%s\"]\n",
                node, NODE_FONT_SIZE, NODE_FONT_COLOR, tree_get_str_node_data_type(node->type), node->data, get_name_by_id(names_table, node->data).name, node->unique_id, ID_FILL_COLOR, ID_COLOR);
        break;
    case DT_STMT:
        fprintf(file, "  V%p [fontsize=%d; fontcolor=\"%s\"; label = \"{type = %s | %s}\"; fillcolor=\"%s\"; color=\"%s\"]\n",
                node, NODE_FONT_SIZE, NODE_FONT_COLOR, tree_get_str_node_data_type(node->type), get_str_statement_node((enum StatementNodes)node->data), STMT_FILL_COLOR, STMT_COLOR);
        break;
    case DT_OP:
        print_op(file, node);
        break;
    case DT_ERROR:
        fprintf(file, "  V%p [fontsize=%d; fontcolor=\"%s\"; label = \"{type = %s |%d}\"; fillcolor=\"%s\"; color=\"%s\"]\n",
                node, NODE_FONT_SIZE, NODE_FONT_COLOR, tree_get_str_node_data_type(node->type), node->data, ERROR_FILL_COLOR, ERROR_COLOR);
        break;
    default:
        fprintf(file, "  V%p [fontsize=%d; fontcolor=\"%s\"; label = \"%s\"; fillcolor=\"%s\"; color=\"%s\"]\n",
                node, NODE_FONT_SIZE, NODE_FONT_COLOR, "Пошел нахуй сын шлюхи", ERROR_FILL_COLOR, ERROR_COLOR);
    }

    if (node->left)
    {
        if (node->type == DT_STMT && node->data == (int)NODE_FUNC_HEADER)
            fprintf(file, "  V%p [fontsize=%d; fontcolor=\"%s\"; label = \"{type = %s | name_id = %d | %s [%d] }\"; fillcolor=\"%s\"; color=\"%s\"]\n",
                    node->left, NODE_FONT_SIZE, NODE_FONT_COLOR, tree_get_str_node_data_type(node->left->type), node->left->data, get_name_by_id(names_table, node->left->data).name, node->left->unique_id, FUNC_CAPTION_FILL_COLOR, FUNC_CAPTION_COLOR);
        else
            draw_node(node->left, file, names_table);
        fprintf(file, "  V%p -> V%p [fontsize=%d; fontcolor=\"%s\"; label=\"%s\"; color=\"%s\";]\n",
                node, node->left, ARROW_HINT_FONT_SIZE, LEFT_EDGE_COLOR, "L", LEFT_EDGE_COLOR);
    }

    if (node->right)
    {
        draw_node(node->right, file, names_table);
        fprintf(file, "  V%p -> V%p [fontsize=%d; fontcolor=\"%s\"; label=\"%s\"; color=\"%s\";]\n",
                node, node->right, ARROW_HINT_FONT_SIZE, RIGHT_EDGE_COLOR, "R", RIGHT_EDGE_COLOR);
    }
}

static void print_op(FILE *file, Node *node)
{
    assert(node->type == DT_OP);

    if (is_unique_id_operator((enum OperatorNodes)node->data))
    {
        fprintf(file, "  V%p [fontsize=%d; fontcolor=\"%s\"; label = \"{type = %s | %s [%d]}\"; fillcolor=\"%s\"; color=\"%s\"]\n",
                node, NODE_FONT_SIZE, NODE_FONT_COLOR, tree_get_str_node_data_type(node->type),
                graph_get_str_operator_node((enum OperatorNodes)node->data), node->unique_id, OP_FILL_COLOR, OP_COLOR);
    }
    else
    {
        fprintf(file, "  V%p [fontsize=%d; fontcolor=\"%s\"; label = \"{type = %s | %s}\"; fillcolor=\"%s\"; color=\"%s\"]\n",
                node, NODE_FONT_SIZE, NODE_FONT_COLOR, tree_get_str_node_data_type(node->type),
                graph_get_str_operator_node((enum OperatorNodes)node->data), OP_FILL_COLOR, OP_COLOR);
    }
}

static const char *graph_get_str_operator_node(enum OperatorNodes node)
{
    const char *s = get_str_operator_node(node);
    if (s[0] == '>')
        return "\\>";
    if (s[0] == '<')
        return "\\<";
    return s;
}
