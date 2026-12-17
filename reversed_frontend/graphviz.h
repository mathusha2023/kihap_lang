#ifndef GRAPHVIZ_H
#define GRAPHVIZ_H

#include "bin_tree.h"

static const char *NUM_FILL_COLOR = "#E3F2FD";
static const char *NUM_COLOR = "#1E88E5";

static const char *ID_FILL_COLOR = "#f3fde3";
static const char *ID_COLOR = "#39e51e";

static const char *STMT_FILL_COLOR = "#e1efee";
static const char *STMT_COLOR = "#1ee5e5";

static const char *OP_FILL_COLOR = "#fce3fd";
static const char *OP_COLOR = "#c71ee5";

static const char *FUNC_CAPTION_FILL_COLOR = "#f2e6c2";
static const char *FUNC_CAPTION_COLOR = "#f5e213";

static const char *ERROR_FILL_COLOR = "#fde3e3";
static const char *ERROR_COLOR = "#e51e1e";

static const char *NODE_FONT_COLOR = "#011a31";

const int NODE_FONT_SIZE = 16;
const int ARROW_HINT_FONT_SIZE = 14;

static const char *LEFT_EDGE_COLOR = "#c87d2c";
static const char *RIGHT_EDGE_COLOR = "#44a1ff";

int write_graph(struct BinTree *tree, const char *filename, struct NamesTable *names_table);
int generate_graph_file(struct BinTree *tree, struct NamesTable *names_table);

#endif // GRAPHVIZ_H
