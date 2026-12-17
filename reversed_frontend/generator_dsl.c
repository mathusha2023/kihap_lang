#include "generator_dsl.h"
#include <stdio.h>
#include <stdarg.h>
#include <assert.h>
#include "code_generator.h"
#include "config.h"
#include "log.h"

void emit_msg(struct CodeGeneratorData *data, const char *message, ...)
{
    assert(data);
    assert(data->file);
    assert(message);

    va_list args = {};
    va_start(args, message);

    fprintf(data->file, "%*.s", OFFSET);
    vfprintf(data->file, message, args);

    va_end(args);
}

void emit_inline(struct CodeGeneratorData *data, const char *message, ...)
{
    assert(data);
    assert(data->file);
    assert(message);

    va_list args = {};
    va_start(args, message);

    vfprintf(data->file, message, args);

    va_end(args);
}