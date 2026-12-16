#ifndef SCOPES_H
#define SCOPES_H

#include <stddef.h>

enum SymbolTypes
{
    ST_VAR,
    ST_FUNC,
};

static const char *STR_SYMBOL_TYPES[] = {
    "ST_VAR",
    "ST_FUNC",
};

struct Symbol
{
    int name_id;
    int unique_id;
    enum SymbolTypes type;
    int param_count; // у функций
    unsigned scope_depth;
};

const size_t MAX_SYMBOLS_COUNT = 256;

struct SymbolTable
{
    struct Symbol table[MAX_SYMBOLS_COUNT];
    size_t sym_count;
    unsigned curr_depth;
    int next_unique_id;
    int unique_name_ids[MAX_SYMBOLS_COUNT];
};

struct Symbol *add_function(struct SymbolTable *st, int name_id, int param_count);
struct Symbol *add_variable(struct SymbolTable *st, int name_id);
int get_function(struct SymbolTable *st, int name_id, int param_count);
int get_variable(struct SymbolTable *st, int name_id);
void next_scope(struct SymbolTable *st);
void prev_scope(struct SymbolTable *st);
int is_dublicate(struct SymbolTable *st, int name_id);

const char *get_str_symbol_type(enum SymbolTypes type);

#endif // SCOPES_H
