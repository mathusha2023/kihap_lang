#include "optimizer.h"
#include <assert.h>
#include <math.h>
#include "asm_generator.h"
#include "bin_tree.h"

static int get_perfect_sqrt(int x);
static int is_number(Node *node);
static int is_math_op(Node *node);
static int is_add(Node *node);
static int is_mul(Node *node);
static int is_leaf(Node *node);
static int are_leafs_numbers(Node *node_left, Node *node_right);
static int is_zero(Node *node);
static int is_one(Node *node);
static int is_call(Node *node);

Node *optimize_node(Node *node)
{
    assert(node);
    return fold_consts(node);
}

Node *fold_consts(Node *node)
{
    if (!node)
        return NULL;

    if (is_leaf(node))
        return copy_node(node);

    Node *node_left = fold_consts(node->left);
    Node *node_right = fold_consts(node->right);

    // перед проверкой на мат. оператор, тк иначе goto не сработает
    enum OperatorNodes op = NODE_IF_ELSE;

    // кибермув, кто прочитал тот гей
    if (!is_math_op(node))
        goto ret;

    op = (enum OperatorNodes)node->data;

    if (are_leafs_numbers(node_left, node_right))
    {
        return calculate_op(op, node_left->data, node_right ? node_right->data : 0);
    }

    if (op == NODE_ADD)
    {
        if (is_zero(node_left))
            return copy_node(node_right);
        if (is_zero(node_right))
            return copy_node(node_left);
    }
    else if (op == NODE_SUB)
    {
        if (is_zero(node_right))
            return copy_node(node_left);
    }
    else if (op == NODE_MUL)
    {
        if ((is_zero(node_left) && !is_call(node_right)) || (is_zero(node_right) && !is_call(node_left)))
            return make_number_node(0);
        if (is_one(node_left))
            return copy_node(node_right);
        if (is_one(node_right))
            return copy_node(node_left);
    }
    else if (op == NODE_DIV)
    {
        if (is_zero(node_left) && !is_call(node_right))
            return make_number_node(0);
        if (is_one(node_right))
            return copy_node(node_left);
    }

ret:
    return make_new_unique_node(node->type, node->data, node->unique_id, node_left, node_right);
}

Node *calculate_op(enum OperatorNodes op, int left, int right)
{
    switch (op)
    {
    case NODE_ADD:
        return make_number_node(left + right);

    case NODE_SUB:
        return make_number_node(left - right);

    case NODE_MUL:
        return make_number_node(left * right);

    case NODE_DIV:
        if (left % right == 0)
            return make_number_node(left / right);
        return make_new_node(DT_OP, (int)NODE_DIV, make_number_node(left), make_number_node(right));

    case NODE_SQRT:
    {
        int root = get_perfect_sqrt(left);
        if (root >= 0)
            return make_number_node(root);
        return make_new_node(DT_OP, (int)NODE_SQRT, make_number_node(left), NULL);
    }

    default:
        assert("HUIIIIIII" && 0);
        return NULL;
    }
}

// -1 if x is not perfect square
static int get_perfect_sqrt(int x)
{
    if (x < 0)
        return 0;
    int root = (int)llround(sqrt((double)x));
    return root * root == x ? root : -1;
}

static int is_math_op(Node *node)
{
    assert(node);

    if (node->type != DT_OP)
        return 0;
    enum OperatorNodes op = (enum OperatorNodes)node->data;
    return op == NODE_ADD || op == NODE_SUB || op == NODE_MUL || op == NODE_DIV || op == NODE_SQRT;
}

static int is_leaf(Node *node)
{
    assert(node);

    return node->left == NULL && node->right == NULL;
}

static int are_leafs_numbers(Node *node_left, Node *node_right)
{
    assert(node_left);

    if (!node_right)
        return node_left && node_left->type == DT_NUM;
    return node_left && node_left->type == DT_NUM && node_right->type == DT_NUM;
}

static int is_add(Node *node)
{
    if (!node)
        return 0;
    return node->type == DT_OP && node->data == (int)NODE_ADD;
}

static int is_mult(Node *node)
{
    if (!node)
        return 0;
    return node->type == DT_OP && node->data == (int)NODE_MUL;
}

static int is_number(Node *node)
{
    assert(node);
    return node->type == DT_NUM;
}

static int is_zero(Node *node)
{
    assert(node);

    if (!is_number(node))
        return 0;

    return node->data == 0;
}

static int is_one(Node *node)
{
    assert(node);

    if (!is_number(node))
        return 0;

    return node->data == 1;
}

static int is_call(Node *node)
{
    assert(node);

    if (node->type != DT_OP)
        return 0;

    return node->data == (int)NODE_CALL;
}
