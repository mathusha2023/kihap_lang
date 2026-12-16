#include "parser_messages.h"
#include <assert.h>
#include "log.h"
#include "lexer.h"
#include "parser.h"

void dublicate_message(struct ParserData *data, int name_id)
{
    assert(data);

    LOG("Error: name %s already exists in this scope", get_name_by_id(data->names_table, name_id).name);
}

void var_not_found_message(struct ParserData *data, int name_id)
{
    name_not_found_message(data, "variable", name_id, -1);
}

void func_not_found_message(struct ParserData *data, int name_id, int args_count)
{
    name_not_found_message(data, "function", name_id, args_count);
}

void name_not_found_message(struct ParserData *data, const char *name, int name_id, int args_count)
{
    assert(data);

    if (args_count < 0)
        LOG("Error: %s '%s' not found", name, get_name_by_id(data->names_table, name_id).name);
    else
        LOG("Error: %s '%s' with %d args not found", name, get_name_by_id(data->names_table, name_id).name, args_count);
}

void main_function_cant_have_args()
{
    LOG("Error: last function will be using as an entry point to program and cant have any arguments!");
}
