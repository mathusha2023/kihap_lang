#include "generator_dsl.h"
#include <stdio.h>
#include <stdarg.h>
#include <assert.h>
#include "asm_generator.h"
#include "config.h"
#include "log.h"

static void __emit_msg(struct ASMGeneratorData *data, const char *message, va_list args);
static void __emit_cmd(struct ASMGeneratorData *data, const char *cmd,
                       const char *arguments, const char *comment, va_list args);

void emit_push(struct ASMGeneratorData *data, const char *argument, const char *comment, ...)
{
    assert(data);
    assert(data->file);
    assert(argument);
    assert(comment);

    va_list args = {};
    va_start(args, comment);
    __emit_cmd(data, "PUSH", argument, comment, args);
    va_end(args);
}

void emit_pop(struct ASMGeneratorData *data, const char *argument, const char *comment, ...)
{
    assert(data);
    assert(data->file);
    assert(argument);
    assert(comment);

    va_list args = {};
    va_start(args, comment);
    __emit_cmd(data, "POP", argument, comment, args);
    va_end(args);
}

void emit_ret(struct ASMGeneratorData *data, const char *argument, const char *comment, ...)
{
    assert(data);
    assert(data->file);
    assert(argument);
    assert(comment);

    va_list args = {};
    va_start(args, comment);
    __emit_cmd(data, "RET", argument, comment, args);
    va_end(args);
}

void emit_call(struct ASMGeneratorData *data, const char *argument, const char *comment, ...)
{
    assert(data);
    assert(data->file);
    assert(argument);
    assert(comment);

    va_list args = {};
    va_start(args, comment);
    __emit_cmd(data, "CALL", argument, comment, args);
    va_end(args);
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wswitch-enum"

// по умолчанию (если неизвестный тип оператора) создаст обычный JMP
void emit_jump(struct ASMGeneratorData *data, enum OperatorNodes type, const char *label, ...)
{
    assert(data);
    assert(data->file);
    assert(label);

    va_list args = {};
    va_start(args, label);

    switch (type)
    {
    case NODE_GT:
        __emit_cmd(data, "JA", label, "", args);
        break;
    case NODE_LT:
        __emit_cmd(data, "JB", label, "", args);
        break;
    case NODE_EQ:
        __emit_cmd(data, "JE", label, "", args);
        break;
    case NODE_NEQ:
        __emit_cmd(data, "JNE", label, "", args);
        break;
    default:
        __emit_cmd(data, "JMP", label, "", args);
    }

    va_end(args);
}

#pragma GCC diagnostic pop

void emit_msg(struct ASMGeneratorData *data, const char *message, ...)
{
    assert(data);
    assert(data->file);
    assert(message);

    va_list args = {};
    va_start(args, message);
    __emit_msg(data, message, args);
    va_end(args);
}

static void __emit_msg(struct ASMGeneratorData *data, const char *message, va_list args)
{
    assert(data);
    assert(data->file);
    assert(message);

    fprintf(data->file, "%*.s", OFFSET);
    vfprintf(data->file, message, args);
    fprintf(data->file, "\n");
}

static void __emit_cmd(struct ASMGeneratorData *data, const char *cmd,
                       const char *arguments, const char *comment, va_list args)
{
    assert(data);
    assert(data->file);
    assert(cmd);
    assert(arguments);
    assert(comment);

    char buff[MAX_ASM_LINE_LENGTH] = {};
    if (comment[0])
        snprintf(buff, MAX_ASM_LINE_LENGTH, "%s %s ; %s", cmd, arguments, comment);
    else
        snprintf(buff, MAX_ASM_LINE_LENGTH, "%s %s", cmd, arguments);

    __emit_msg(data, buff, args);
}
