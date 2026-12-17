#ifndef GENERATOR_DSL_H
#define GENERATOR_DSL_H

#include "code_generator.h"

const int BLOCK_OFFSET = 4;

#define OFFSET data->depth *BLOCK_OFFSET, ""

#define NAME(id) get_name_by_id(data->names_table, id).name

#define EMIT_MSG(message, ...) emit_msg(data, message, ##__VA_ARGS__)
#define EMIT_INLN(message, ...) emit_inline(data, message, ##__VA_ARGS__)
#define NEW_LINE() EMIT_MSG("\n")

#define EMIT_DEVIDER() EMIT_INLN("%c\n", DEVIDER)

#define EMIT_FUNC_HEAD() EMIT_MSG("%s %s %s ", get_output_str_operator((enum OperatorNodes)node->data), \
                                  NAME(header->left->data), FUNC_ARGS)

#define EMIT_FUNC_PARAM()                        \
    {                                            \
        EMIT_INLN("%s", NAME(node->left->data)); \
        if (node->right)                         \
            EMIT_INLN("%c ", ARGS_DEVIDER);      \
    }

#define EMIT_START_BLOCK() EMIT_MSG("%s\n", START_BLOCK)
#define EMIT_END_BLOCK() EMIT_MSG("%s\n", END_BLOCK)

#define EMIT_NUMBER() EMIT_INLN("%d", node->data)
#define EMIT_STR_NUMBER() EMIT_INLN("%s", OUTPUT_STR_NUMBERS[node->data - 1])
#define EMIT_ID() EMIT_INLN("%s", NAME(node->data))

#define EMIT_LEFT_BRACKET() EMIT_INLN("%c", LEFT_BRACKET)
#define EMIT_RIGHT_BRACKET() EMIT_INLN("%c", RIGHT_BRACKET)

#define EMIT_STR_OP() EMIT_INLN(" %s ", str_op)

#define EMIT_VAR()                                                        \
    {                                                                     \
        EMIT_MSG("%s %s", str_op, NAME(node->left->data));                \
        if (node->right)                                                  \
        {                                                                 \
            EMIT_INLN(" %s ", get_output_str_operator(NODE_ASSIGNATION)); \
            generate_op(data, node->right);                               \
        }                                                                 \
        EMIT_DEVIDER();                                                   \
    }

#define EMIT_ASSIGNATION()                                  \
    {                                                       \
        EMIT_MSG("%s %s ", NAME(node->left->data), str_op); \
        generate_op(data, node->right);                     \
        EMIT_DEVIDER();                                     \
    }

#define EMIT_ARITHMETIC()               \
    {                                   \
        EMIT_LEFT_BRACKET();            \
        generate_op(data, node->left);  \
        EMIT_STR_OP();                  \
        generate_op(data, node->right); \
        EMIT_RIGHT_BRACKET();           \
    }

#define EMIT_UNARY_OP()                \
    {                                  \
        EMIT_INLN("%s", str_op);       \
        EMIT_LEFT_BRACKET();           \
        generate_op(data, node->left); \
        EMIT_RIGHT_BRACKET();          \
    }

#define EMIT_INPUT() EMIT_INLN("%s", str_op)

#define EMIT_OUTPUT()                  \
    {                                  \
        EMIT_MSG("%s ", str_op);       \
        generate_op(data, node->left); \
        EMIT_DEVIDER();                \
    }

#define EMIT_RET()                         \
    {                                      \
        EMIT_MSG("%s ", str_op);           \
        if (node->left)                    \
            generate_op(data, node->left); \
        EMIT_DEVIDER();                    \
    }

#define EMIT_BREAK() EMIT_MSG("%s%c\n", str_op, DEVIDER)

#define EMIT_BOOLEAN_OP() EMIT_INLN(" %s ", get_output_str_operator((enum OperatorNodes)cond_node->data))

#define EMIT_CONDITION_BLOCK()               \
    {                                        \
        EMIT_LEFT_BRACKET();                 \
        generate_op(data, cond_node->left);  \
        EMIT_BOOLEAN_OP();                   \
        generate_op(data, cond_node->right); \
        EMIT_RIGHT_BRACKET();                \
        NEW_LINE();                          \
    }

#define EMIT_IF_OP() EMIT_MSG("%s", get_output_str_operator(NODE_IF))
#define EMIT_ELSE_OP() EMIT_MSG("%s\n", get_output_str_operator(NODE_IF_ELSE));
#define EMIT_WHILE_OP() EMIT_MSG("%s", get_output_str_operator(NODE_WHILE))

#define EMIT_FUNC_ARG()                     \
    {                                       \
        generate_op(data, node->left);      \
        if (node->right)                    \
            EMIT_INLN("%c ", ARGS_DEVIDER); \
    }

#define EMIT_CALL()                                                                                    \
    {                                                                                                  \
        EMIT_LEFT_BRACKET();                                                                           \
        EMIT_INLN("%s %s %s ", get_output_str_operator(NODE_CALL), NAME(node->left->data), FUNC_ARGS); \
        generate_func_args(data, node->right);                                                         \
        EMIT_RIGHT_BRACKET();                                                                          \
    }

void emit_msg(struct CodeGeneratorData *data, const char *message, ...);
void emit_inline(struct CodeGeneratorData *data, const char *message, ...);

#endif // GENERATOR_DSL_H
