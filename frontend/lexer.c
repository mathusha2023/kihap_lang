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

static void skip_spaces(struct LexerData *data);
static void skip_comment(struct LexerData *data);
static void skip_fignya(struct LexerData *data);
static int handle_number(struct LexerData *data);
static int make_fine_if_need(int x);
static void add_op_token(struct LexerData *data, enum LexerOperators op_type);
static enum LexerErrorTypes handle_keyword(struct LexerData *data);
static enum LexerErrorTypes handle_operator(struct LexerData *data, struct Token *token, size_t start_ind, size_t kw_length);
static uint32_t next_utf8(struct String *string, size_t *ind);
static int check_utf8_char(uint32_t c);
static int get_variable_id(const char *s, struct NamesTable *names_table);
static void fine_user_callback(void);

struct Token *get_tokens(struct String *file_string, struct NamesTable *names_table, size_t *count, struct LexerError *error)
{
    assert(file_string);
    assert(file_string->p);
    assert(names_table);
    assert(count);
    assert(error);

    struct Token tokens_arr[MAX_TOKENS_COUNT] = {};
    struct LexerData data = {
        .str = file_string->p,
        .length = file_string->length,
        .string = file_string,
        .tokens_arr = tokens_arr,
        .tokens_count = 0,
        .names_table = names_table,
        .ind = 0,
        .line = 1,
        .line_pos = 1,
    };

    while (data.ind < data.length)
    {
        skip_fignya(&data);
        if (data.ind == data.length)
            break;

        if (handle_number(&data))
            continue;

        switch (data.str[data.ind])
        {
        case OPS_DEVIDER:
            add_op_token(&data, OP_DEVIDER);
            break;
        case ARGS_DEVIDER:
            add_op_token(&data, OP_ARGS_DEVIDER);
            break;
        case LEFT_BRACKET:
            add_op_token(&data, OP_LEFT_BRACKET);
            break;
        case RIGHT_BRACKET:
            add_op_token(&data, OP_RIGHT_BRACKET);
            break;
        default:
        {
            enum LexerErrorTypes error_type = handle_keyword(&data);

            if (error_type != LE_OK)
            {
                LOG("Error while parsing at line %u, pos %u", data.line, data.line_pos);
                error->error_type = error_type;
                error->line = data.line;
                error->pos = data.line_pos;
                return NULL;
            }
        }
        }
    }

    struct Token end_token = {
        .token_type = TT_OP,
        .data = (int)OP_END,
        .line = data.line,
        .pos = ++data.line_pos,
    };
    data.tokens_arr[data.tokens_count++] = end_token;

    dump_tokens(&data);

    struct Token *p = (struct Token *)calloc(data.tokens_count, sizeof(struct Token));
    if (!p)
    {
        LOG("ERROR while allocating memory for tokens array!!!");
        error->error_type = LE_MEMORY_ALLOCATION_ERROR;
        return NULL;
    }
    *count = data.tokens_count;

    return (struct Token *)memcpy(p, tokens_arr, sizeof(struct Token) * data.tokens_count);
}

void dump_tokens(struct LexerData *data)
{
    assert(data);
    assert(data->str);

    FLOG("<b><u>Tokens list:</u></b>");
    flog_non_formatted("[\n");

    for (size_t i = 0; i < data->tokens_count; i++)
    {
        flog_non_formatted("    ");
        dump_token(data, i);
        flog_non_formatted("\n");
    }

    flog_non_formatted("]\n\n");
}

void dump_token(struct LexerData *data, size_t index)
{
    assert(data);
    assert(data->str);

    struct Token *token = data->tokens_arr + index;

    flog_non_formatted("{type = %-6s, ", get_str_token_type(token));

    switch (token->token_type)
    {
    case TT_NUM:
        flog_non_formatted("data = %d, ", token->data);
        break;
    case TT_ID:
        flog_non_formatted("data = \"%s\"(%d), ", data->names_table->table[token->data], token->data);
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

// 1 - считали число, 0 - не считали
static int handle_number(struct LexerData *data)
{
    assert(data);
    assert(data->str);

    size_t old_ind = data->ind;
    int res = string_to_num(data->string, &data->ind);

    if (data->ind != old_ind)
    {

        struct Token token = {
            .token_type = TT_NUM,
            .data = make_fine_if_need(res),
            .line = data->line,
            .pos = data->line_pos,
        };

        data->tokens_arr[data->tokens_count++] = token;
        FLOG("NUM: %d", res);
        data->line_pos += data->ind - old_ind;
        return 1;
    }
    return 0;
}

// да-да, сделать приятно если надо
static int make_fine_if_need(int x)
{
    static int decrement = 1;
    if (x <= 0 || x > (int)NUMS_KEYWORDS_COUNT)
        return x;
    fine_user_callback();
    return x - decrement++;
}

static void add_op_token(struct LexerData *data, enum LexerOperators op_type)
{
    assert(data);
    assert(data->str);

    struct Token token = {
        .token_type = TT_OP,
        .data = op_type,
        .line = data->line,
        .pos = data->line_pos,
    };

    data->tokens_arr[data->tokens_count++] = token;
    FLOG("OP: %s", get_str_operator(op_type));
    data->ind++;
    data->line_pos++;
}

static enum LexerErrorTypes handle_keyword(struct LexerData *data)
{
    assert(data);
    assert(data->str);

    struct Token token = {.line = data->line, .pos = data->line_pos};

    size_t start_ind = data->ind;
    size_t prev_ind = data->ind;
    uint32_t curr_symb = next_utf8(data->string, &data->ind);
    int first_was_correct = 0;

    while (data->ind < data->length && check_utf8_char(curr_symb))
    {
        data->line_pos++;
        first_was_correct = 1;
        prev_ind = data->ind;
        curr_symb = next_utf8(data->string, &data->ind);
    }

    if (!first_was_correct)
    {
        LOG("Error: incorrect symbol '%.*s' at line %zu, pos %zu",
            data->ind - start_ind, data->str + start_ind, data->line, data->line_pos);
        return LE_UNDEFINED_SYMB;
    }

    if (!check_utf8_char(curr_symb))
        data->ind = prev_ind;

    size_t keyword_length = data->ind - start_ind;
    enum LexerErrorTypes error = handle_operator(data, &token, start_ind, keyword_length);

    if (error != LE_UNDEFINED_OP)
        return error;

    char *s = copy_string_to_char_arr((struct String){.p = data->str + start_ind, .length = keyword_length});
    if (!s)
    {
        LOG("ERROR: can not allocate memory for variable %.*s in symb_table", keyword_length, data->str + start_ind);
        return LE_MEMORY_ALLOCATION_ERROR;
    }

    token.token_type = TT_ID;
    token.data = get_variable_id(s, data->names_table);
    data->tokens_arr[data->tokens_count++] = token;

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

static enum LexerErrorTypes handle_operator(struct LexerData *data, struct Token *token, size_t start_ind, size_t kw_length)
{
    assert(data);
    assert(data->str);

    // массив, в котором статически лежат длины всех ключевых слов для удобного поиска
    static size_t LEXER_OPS_KEYWORDS_LENGTH[OPS_KEYWORDS_COUNT] = {};
    static size_t LEXER_NUMS_KEYWORDS_LENGTH[NUMS_KEYWORDS_COUNT] = {};
    GENERATE_KEYWORDS_LENGTH_ARR();

    // пока что линейный поиск в массиве ключевых слов
    for (size_t i = 0; i < OPS_KEYWORDS_COUNT; i++)
    {
        if (kw_length == LEXER_OPS_KEYWORDS_LENGTH[i] && !memcmp(LEXER_OPS_KEYWORDS[i], data->str + start_ind, kw_length))
        {
            token->token_type = TT_OP;
            token->data = (enum LexerOperators)i;
            data->tokens_arr[data->tokens_count++] = *token;
            FLOG("Keyword: %s", LEXER_OPS_KEYWORDS[i]);
            return LE_OK;
        }
    }
    for (size_t i = 0; i < NUMS_KEYWORDS_COUNT; i++)
    {
        if (kw_length == LEXER_NUMS_KEYWORDS_LENGTH[i] && !memcmp(LEXER_NUMS_KEYWORDS[i], data->str + start_ind, kw_length))
        {
            token->token_type = TT_NUM;
            token->data = (int)i + 1;
            data->tokens_arr[data->tokens_count++] = *token;
            FLOG("Keyword: %s as number %d", LEXER_NUMS_KEYWORDS[i], i + 1);
            return LE_OK;
        }
    }
    return LE_UNDEFINED_OP;
}

static int get_variable_id(const char *s, struct NamesTable *names_table)
{
    assert(s);
    assert(names_table);

    for (size_t i = 0; i < names_table->length; i++)
    {
        struct Name name = names_table->table[i];
        if (!strcmp(s, name.name))
            return name.id;
    }

    struct Name new_tbl_symb = {.name = s, .id = (int)names_table->length};
    names_table->table[names_table->length++] = new_tbl_symb;
    return new_tbl_symb.id;
}

static void skip_spaces(struct LexerData *data)
{
    assert(data);
    assert(data->string);
    assert(data->str);

    while (data->ind < data->length && isspace(data->str[data->ind]))
    {
        if (data->str[data->ind] == '\n')
        {
            data->line++;
            data->line_pos = 1;
        }
        else
            data->line_pos++;

        data->ind++;
    }
}

static void skip_comment(struct LexerData *data)
{
    assert(data);
    assert(data->string);
    assert(data->str);

    if (data->ind == data->length)
        return;

    if (data->str[data->ind] != '#')
        return;

    while (data->ind < data->length && data->str[data->ind] != '\n')
        data->ind++;

    if (data->ind != data->length)
    {
        data->ind++;
        data->line++;
        data->line_pos = 1;
    }
}

// скип всех пробелов и комментариев
static void skip_fignya(struct LexerData *data)
{
    assert(data);
    assert(data->string);
    assert(data->str);

    size_t old_ind = 0;
    char first_iter = 1;
    while (old_ind != data->ind || first_iter)
    {
        old_ind = data->ind;
        skip_spaces(data);
        skip_comment(data);
        first_iter = 0;
    }
}

// штука срабатывающая каждый раз при получении пользователем гамнджона
static void fine_user_callback(void)
{
    LOG("You get gamjeom for using numbers in digits instead of corean language!");
    system("say -v 'Minsu' -r 220 '청! 감점!'");
}
