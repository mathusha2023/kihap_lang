#ifndef GENERATOR_DSL_H
#define GENERATOR_DSL_H

#include "asm_generator.h"

const int BLOCK_OFFSET = 4;

#define OFFSET data->depth *BLOCK_OFFSET, ""

#define EMIT_MSG(text, ...) emit_msg(data, text, ##__VA_ARGS__)
#define BLANK_LINE() EMIT_MSG("")

#define EMIT_PUSH(arg, comment, ...) emit_push(data, arg, comment, ##__VA_ARGS__)
#define EMIT_POP(arg, comment, ...) emit_pop(data, arg, comment, ##__VA_ARGS__)
#define EMIT_RET(arg, comment, ...) emit_ret(data, arg, comment, ##__VA_ARGS__)

#define EMIT_ADD() EMIT_MSG("ADD")
#define EMIT_SUB() EMIT_MSG("SUB")
#define EMIT_MUL() EMIT_MSG("MUL")
#define EMIT_DIV() EMIT_MSG("DIV")
#define EMIT_SQRT() EMIT_MSG("SQRT")

#define EMIT_IN() EMIT_MSG("IN");
#define EMIT_OUT() EMIT_MSG("OUT")

#define EMIT_BREAK() LOG("Когда-нибудь тут появится бриаке!")

#define PUSH_NUM_NODE() EMIT_PUSH("%d", "", node->data)
#define PUSH_VAR_NODE() EMIT_PUSH("[%d]", "%s", node->unique_id, get_name_by_id(data->names_table, node->data).name)

#define ASSIGN()                                                                                                 \
    {                                                                                                            \
        generate_op(data, node->right);                                                                          \
        EMIT_POP("[%d]", "%s", node->left->unique_id, get_name_by_id(data->names_table, node->left->data).name); \
    }

void emit_msg(struct ASMGeneratorData *data, const char *message, ...);
void emit_push(struct ASMGeneratorData *data, const char *argument, const char *comment, ...);
void emit_pop(struct ASMGeneratorData *data, const char *argument, const char *comment, ...);
void emit_ret(struct ASMGeneratorData *data, const char *argument, const char *comment, ...);

#endif // GENERATOR_DSL_H
