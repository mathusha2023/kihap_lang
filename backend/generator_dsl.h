#ifndef GENERATOR_DSL_H
#define GENERATOR_DSL_H

#include "asm_generator.h"

const int BLOCK_OFFSET = 4;

#define OFFSET data->depth *BLOCK_OFFSET, ""

#define NAME(id) get_name_by_id(data->names_table, id).name

#define IF_LABEL ":if%zu", if_ind
#define ENDIF_LABEL ":endif%zu", if_ind

#define WHILE_LABEL ":while%zu", while_ind
#define WHILE_BODY_LABEL ":while%zu_body", while_ind
#define WHILE_END_LABEL ":while%zu_end", while_ind

#define EMIT_MSG(text, ...) emit_msg(data, text, ##__VA_ARGS__)
#define BLANK_LINE() EMIT_MSG("")

#define HEADER_SPACE() EMIT_MSG("%*.s\n", (int)MAX_HEADER_LENGTH, "")

#define EMIT_PUSH(arg, comment, ...) emit_push(data, arg, comment, ##__VA_ARGS__)
#define EMIT_POP(arg, comment, ...) emit_pop(data, arg, comment, ##__VA_ARGS__)
#define EMIT_RET(arg, comment, ...) emit_ret(data, arg, comment, ##__VA_ARGS__)

#define EMIT_AUTO_RET()                                                                     \
    {                                                                                       \
        EMIT_PUSH("0", "func %s auto-ret with default value 0", data->curr_func_name.name); \
        EMIT_POP("AX", "func %s auto-ret with default value 0", data->curr_func_name.name); \
        EMIT_RET("", "func %s auto-ret with default value 0", data->curr_func_name.name);   \
    }

#define EMIT_ADD() EMIT_MSG("ADD")
#define EMIT_SUB() EMIT_MSG("SUB")
#define EMIT_MUL() EMIT_MSG("MUL")
#define EMIT_DIV() EMIT_MSG("DIV")
#define EMIT_SQRT() EMIT_MSG("SQRT")

#define EMIT_IN() EMIT_MSG("IN");
#define EMIT_OUT() EMIT_MSG("OUT")

#define EMIT_FUNC() EMIT_MSG(":func%d ; %s\n", header->left->unique_id, NAME(header->left->data))

#define EMIT_FRAME_OFFSET(node)                                              \
    {                                                                        \
        EMIT_PUSH("DX", "Base offset");                                      \
        EMIT_PUSH("%d", "Var %s offset", node->unique_id, NAME(node->data)); \
        EMIT_ADD();                                                          \
        EMIT_POP("CX", "");                                                  \
    }

#define EMIT_PUSH_FRAME()                                               \
    {                                                                   \
        EMIT_PUSH("DX", "");                                            \
        EMIT_PUSH("%d", "func frame size", data->curr_func_frame_size); \
        EMIT_ADD();                                                     \
        EMIT_POP("DX", "Move DX to the start of new frame");            \
    }

#define EMIT_POP_FRAME()                                                \
    {                                                                   \
        EMIT_PUSH("DX", "");                                            \
        EMIT_PUSH("%d", "func frame size", data->curr_func_frame_size); \
        EMIT_SUB();                                                     \
        EMIT_POP("DX", "Move DX to the start of prev frame");           \
    }

#define EMIT_CALL() emit_call(data, ":func%d", "%s", node->left->unique_id, NAME(node->left->data))
#define EMIT_CALL_MAIN() emit_call(data, ":func%d", "CALL main func", last_func_id)

#define PUSH_NUM_NODE() EMIT_PUSH("%d", "", node->data)
#define PUSH_VAR_NODE()                            \
    {                                              \
        EMIT_FRAME_OFFSET(node);                   \
        EMIT_PUSH("[CX]", "%s", NAME(node->data)); \
    }

#define EMIT_PUSH_ARG(ind)         \
    {                              \
        EMIT_PUSH("DX", "");       \
        EMIT_PUSH("%zu", "", ind); \
        EMIT_ADD();                \
        EMIT_POP("CX", "");        \
        EMIT_POP("[CX]", "");      \
    }

#define ASSIGN()                                        \
    {                                                   \
        generate_op(data, node->right);                 \
        EMIT_FRAME_OFFSET(node->left);                  \
        EMIT_POP("[CX]", "%s", NAME(node->left->data)); \
    }

#define EMIT_JUMP(type, label, ...) emit_jump(data, type, label, ##__VA_ARGS__)
#define EMIT_JMP(label, ...) emit_jump(data, NODE_CALL, label, ##__VA_ARGS__)

#define EMIT_LABEL(label, ...) EMIT_MSG(label, ##__VA_ARGS__)

#define EMIT_BREAK()                     \
    {                                    \
        int while_ind = node->unique_id; \
        EMIT_JMP(WHILE_END_LABEL);       \
    }

#define EMIT_HLT() EMIT_MSG("HLT ; End programm")

void emit_msg(struct ASMGeneratorData *data, const char *message, ...);
void emit_push(struct ASMGeneratorData *data, const char *argument, const char *comment, ...);
void emit_pop(struct ASMGeneratorData *data, const char *argument, const char *comment, ...);
void emit_ret(struct ASMGeneratorData *data, const char *argument, const char *comment, ...);
void emit_call(struct ASMGeneratorData *data, const char *argument, const char *comment, ...);
void emit_jump(struct ASMGeneratorData *data, enum OperatorNodes type, const char *label, ...);

#endif // GENERATOR_DSL_H
