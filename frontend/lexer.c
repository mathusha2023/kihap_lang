#include "lexer.h"
#include <assert.h>
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "log.h"
#include "config.h"
#include "files.h"
#include "my_string.h"

static void skip_spaces(struct String *string, size_t *ind, unsigned *line, unsigned *line_pos);
static void skip_comment(struct String *string, size_t *ind, unsigned *line, unsigned *line_pos);
static void skip_fignya(struct String *string, size_t *ind, unsigned *line, unsigned *line_pos);
static enum LexerErrorTypes handle_keyword(struct String *string, size_t *ind,
                                           struct NamesTable *symb_table,
                                           struct Token *token, unsigned *line, unsigned *line_pos);
static uint32_t next_utf8(struct String *string, size_t *ind);
static int check_utf8_char(uint32_t c);
static int get_variable_id(const char *s, struct NamesTable *symb_table);

#define handle_number()                             \
    {                                               \
        size_t old_ind = ind;                       \
        int res = string_to_num(file_string, &ind); \
        if (ind != old_ind)                         \
        {                                           \
            token = (struct Token){                 \
                .token_type = TT_NUM,               \
                .data = res,                        \
                .line = line,                       \
                .pos = line_pos,                    \
            };                                      \
            tokens_arr[(*count)++] = token;         \
            FLOG("NUM: %d", res);                   \
            line_pos += ind - old_ind;              \
            continue;                               \
        }                                           \
    }

#define add_op_token(op_type)                      \
    {                                              \
        token = (struct Token){                    \
            .token_type = TT_OP,                   \
            .data = op_type,                       \
            .line = line,                          \
            .pos = line_pos,                       \
        };                                         \
        tokens_arr[(*count)++] = token;            \
        FLOG("OP: %s", get_str_operator(op_type)); \
        ind++;                                     \
        line_pos++;                                \
    }

struct Token *get_tokens(struct String *file_string, struct NamesTable *names_table, size_t *count, struct LexerError *error)
{
    assert(file_string);
    assert(names_table);
    assert(count);
    assert(error);

    struct Token tokens_arr[MAX_TOKENS_COUNT] = {};
    *count = 0;

    struct Token token = {};

    size_t ind = 0;
    unsigned line = 1, line_pos = 1;
    while (ind < file_string->length)
    {
        skip_fignya(file_string, &ind, &line, &line_pos);
        if (ind == file_string->length)
            break;

        handle_number();

        switch (file_string->p[ind])
        {
        case OPS_DEVIDER:
            add_op_token(OP_DEVIDER);
            break;
        case ARGS_DEVIDER:
            add_op_token(OP_ARGS_DEVIDER);
            break;
        case LEFT_BRACKET:
            add_op_token(OP_LEFT_BRACKET);
            break;
        case RIGHT_BRACKET:
            add_op_token(OP_RIGHT_BRACKET);
            break;
        default:
        {
            enum LexerErrorTypes error_type =
                handle_keyword(file_string, &ind, names_table, &token, &line, &line_pos);
            if (error_type != LE_OK)
            {
                LOG("Error while parsing at line %u, pos %u", line, line_pos);
                error->error_type = error_type;
                error->line = line;
                error->pos = line_pos;
                return NULL;
            }
            tokens_arr[(*count)++] = token;
        }
        }
    }

    token.token_type = TT_OP;
    token.data = (int)OP_END;
    token.line = line;
    token.pos = ++line_pos;
    tokens_arr[(*count)++] = token;

    dump_tokens(tokens_arr, *count, names_table);

    struct Token *p = (struct Token *)calloc(*count, sizeof(struct Token));
    if (!p)
    {
        LOG("ERROR while allocating memory for tokens array!!!");
        error->error_type = LE_MEMORY_ALLOCATION_ERROR;
        return NULL;
    }

    return (struct Token *)memcpy(p, tokens_arr, sizeof(struct Token) * *count);
}

void dump_tokens(struct Token *tokens, size_t count, struct NamesTable *names_table)
{
    assert(tokens);

    FLOG("<b><u>Tokens list:</u></b>");
    flog_non_formatted("[\n");

    for (size_t i = 0; i < count; i++)
    {
        flog_non_formatted("    ");
        dump_token(tokens + i, names_table);
        flog_non_formatted("\n");
    }

    flog_non_formatted("]\n\n");
}

void dump_token(struct Token *token, struct NamesTable *names_table)
{
    assert(token);

    flog_non_formatted("{type = %-6s, ", get_str_token_type(token));

    switch (token->token_type)
    {
    case TT_NUM:
        flog_non_formatted("data = %d, ", token->data);
        break;
    case TT_ID:
        flog_non_formatted("data = \"%s\"(%d), ", names_table->table[token->data], token->data);
        break;
    case TT_OP:
        flog_non_formatted("data = \"%s\", ", get_str_operator((enum LexerOperators)token->data));
        break;
    default:
        LOG("POLNAYA ZHOPAAAAA!!!!");
        assert(0 && "PIZDEC");
    }

    flog_non_formatted("line = %d, pos = %d}", token->line, token->pos);
}

struct Name get_name_by_id(struct NamesTable *names_table, int id)
{
    assert(names_table);
    assert(0 <= id && id < (int)names_table->length);
    return names_table->table[id];
}

void free_names_table(struct NamesTable *symb_table)
{
    assert(symb_table);
    for (size_t i = 0; i < symb_table->length; i++)
        free((void *)symb_table->table[i].name);
}

const char *get_str_operator(enum LexerOperators op)
{
    return STR_OPERATORS[op];
}

const char *get_str_token_type(struct Token *token)
{
    assert(token);
    return STR_TOKEN_TYPES[token->token_type];
}

const char *get_str_lexer_error(struct LexerError *error)
{
    return STR_LEXER_ERRORS[error->error_type];
}

static enum LexerErrorTypes handle_keyword(struct String *string,
                                           size_t *ind,
                                           struct NamesTable *symb_table,
                                           struct Token *token,
                                           unsigned *line,
                                           unsigned *line_pos)
{
    assert(string);
    assert(ind);
    assert(symb_table);
    assert(string->length > *ind);
    assert(line);
    assert(line_pos);

    token->line = *line;
    token->pos = *line_pos;

    static size_t LEXER_OPS_KEYWORDS_LENGTH[KEYWORDS_COUNT] = {};
    GENERATE_OPS_KEYWORDS_LENGTH_ARR();

    size_t start_ind = *ind;
    size_t prev_ind = *ind;
    uint32_t curr_symb = next_utf8(string, ind);
    int first_was_correct = 0;

    while (*ind < string->length && check_utf8_char(curr_symb))
    {
        (*line_pos)++;
        first_was_correct = 1;
        prev_ind = *ind;
        curr_symb = next_utf8(string, ind);
    }

    if (!first_was_correct)
    {
        LOG("Error: incorrect symbol '%.*s' at line %d, pos %d", *ind - start_ind, string->p + start_ind, *line, *line_pos);
        return LE_UNDEFINED_SYMB;
    }

    if (!check_utf8_char(curr_symb))
        *ind = prev_ind;

    size_t keyword_length = *ind - start_ind;

    for (size_t i = 0; i < KEYWORDS_COUNT; i++)
    {
        if (keyword_length == LEXER_OPS_KEYWORDS_LENGTH[i] && !memcmp(LEXER_OPS_KEYWORDS[i], string->p + start_ind, keyword_length))
        {
            token->token_type = TT_OP;
            token->data = (enum LexerOperators)i;
            FLOG("Keyword: %s", LEXER_OPS_KEYWORDS[i]);
            return LE_OK;
        }
    }

    char *s = copy_string_to_char_arr((struct String){.p = string->p + start_ind, .length = keyword_length});
    if (!s)
    {
        LOG("ERROR: can not allocate memory for variable %.*s in symb_table", keyword_length, string->p + start_ind);
        return LE_MEMORY_ALLOCATION_ERROR;
    }

    token->token_type = TT_ID;
    token->data = get_variable_id(s, symb_table);

    FLOG("ID: %s", s);
    return LE_OK;
}

// возвращает символо в utf-8 и смещает индекс на следующий символ
static uint32_t next_utf8(struct String *string, size_t *ind)
{
    assert(string);
    assert(ind);

    uint8_t b0 = (uint8_t)string->p[*ind];

    // 1 байт: ASCII (0xxxxxxx)
    if (b0 < 0x80)
    {
        (*ind) += 1;
        return (uint32_t)b0;
    }

    // 2 байта: Кириллица (110xxxxx + 10xxxxxx)
    if ((b0 & 0xE0) == 0xC0 && *ind + 1 < string->length) // проверка маски первого байта на 110xxxxx
    {
        uint8_t b1 = (uint8_t)string->p[*ind + 1];
        if ((b1 & 0xC0) == 0x80) // проверка маски второго байта на 10xxxxxx
        {
            (*ind) += 2;

            // оставляем только 5 значимых символов 1-го байта, освобождаем место
            // для 6 значимых второго байта и обьединяем
            return ((uint32_t)(b0 & 0x1F) << 6) | (b1 & 0x3F);
        }
    }

    return UTF8_UNKNOWN_SYMB; // ошибка - неизвестный символ
}

static int check_utf8_char(uint32_t c)
{
    int is_rus = (c >= 0x0410 && c <= 0x044F) || c == 0x0401 || c == 0x0451; // А-Я, а-я, Ё, ё
    int is_eng = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    int is_num = '0' <= c && c <= '9';
    return is_rus || is_eng || is_num || c == '_' || c == '-';
}

static int get_variable_id(const char *s, struct NamesTable *symb_table)
{
    assert(s);
    assert(symb_table);

    for (size_t i = 0; i < symb_table->length; i++)
    {
        struct Name symb = symb_table->table[i];
        if (!strcmp(s, symb.name))
            return symb.id;
    }

    struct Name new_tbl_symb = {.name = s, .id = (int)symb_table->length};
    symb_table->table[symb_table->length++] = new_tbl_symb;
    return new_tbl_symb.id;
}

static void skip_spaces(struct String *string, size_t *ind, unsigned *line, unsigned *line_pos)
{
    assert(string);
    assert(ind);
    assert(line);
    assert(line_pos);

    while (*ind < string->length && isspace(string->p[*ind]))
    {
        if (string->p[*ind] == '\n')
        {
            (*line)++;
            *line_pos = 1;
        }
        else
            (*line_pos)++;

        (*ind)++;
    }
}

static void skip_comment(struct String *string, size_t *ind, unsigned *line, unsigned *line_pos)
{
    assert(string);
    assert(ind);
    assert(line);
    assert(line_pos);

    if (*ind == string->length)
        return;

    if ((string->p[*ind]) != '#')
        return;

    // здесь не будет увеличения номера строки так как последний перевод строчки сьедается уже функцией
    // skip_spaces и следовательно строка будет успешно обновлена
    while (*ind < string->length && string->p[*ind] != '\n')
        (*ind)++;
}

// скип всех пробелов и комментариев
static void skip_fignya(struct String *string, size_t *ind, unsigned *line, unsigned *line_pos)
{
    assert(string);
    assert(ind);
    assert(*ind < string->length);

    size_t old_ind = 0;
    char first_iter = 1;
    while (old_ind != *ind || first_iter)
    {
        old_ind = *ind;
        skip_spaces(string, ind, line, line_pos);
        skip_comment(string, ind, line, line_pos);
        first_iter = 0;
    }
}
