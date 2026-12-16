#include "scopes.h"
#include <assert.h>

static int get_symbol(struct SymbolTable *st, int name_id, enum SymbolTypes type, int param_count);

// добавляет функцию в таблицу имен и обнуляет счетчик уникальный айди переменных
struct Symbol *add_function(struct SymbolTable *st, int name_id, int param_count)
{
    assert(st);

    struct Symbol symb = {
        .name_id = name_id,
        .unique_id = st->next_unique_func_id++,
        .type = ST_FUNC,
        .param_count = param_count,
        .scope_depth = st->curr_depth,
    };
    st->next_unique_arg_id = 0;

    st->table[st->sym_count] = symb;
    return st->table + st->sym_count++;
}

struct Symbol *add_variable(struct SymbolTable *st, int name_id)
{
    assert(st);

    struct Symbol symb = {
        .name_id = name_id,
        .unique_id = st->next_unique_arg_id++,
        .type = ST_VAR,
        .scope_depth = st->curr_depth,
    };

    st->table[st->sym_count] = symb;
    return st->table + st->sym_count++;
}

// возвращает уникальный айди переменной если нашлась, а иначе -1
int get_variable(struct SymbolTable *st, int name_id)
{
    assert(st);
    return get_symbol(st, name_id, ST_VAR, 0);
}

// возвращает уникальный айди переменной если нашлась, а иначе -1
int get_function(struct SymbolTable *st, int name_id, int param_count)
{
    assert(st);
    return get_symbol(st, name_id, ST_FUNC, param_count);
}

// проверка что в текущей области нет такого имени переменной/функции
int is_dublicate(struct SymbolTable *st, int name_id)
{
    assert(st);

    // long long i, так как i может стать отрицательной
    for (long long i = (long long)st->sym_count - 1; i >= 0 && st->table[i].scope_depth == st->curr_depth; i--)
    {
        if (st->table[i].name_id == name_id)
            return 1;
    }
    return 0;
}

void next_scope(struct SymbolTable *st)
{
    assert(st);
    st->curr_depth++;
}

void prev_scope(struct SymbolTable *st)
{
    assert(st);

    while (st->sym_count > 0 && st->table[st->sym_count - 1].scope_depth == st->curr_depth)
    {
        st->table[--(st->sym_count)] = (struct Symbol){};
    }
    st->curr_depth--;
}

const char *get_str_symbol_type(enum SymbolTypes type)
{
    return STR_SYMBOL_TYPES[type];
}

static int get_symbol(struct SymbolTable *st, int name_id, enum SymbolTypes type, int param_count)
{
    assert(st);

    for (long long i = (long long)st->sym_count - 1; i >= 0; i--)
    {
        struct Symbol s = st->table[i];
        if (s.name_id == name_id && s.type == type && s.param_count == param_count)
            return s.unique_id;
    }
    return -1;
}
