#include "my_string.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <ctype.h>
#include "config.h"
#include "log.h"
#include "mem_allocator.h"

char *copy_string_to_char_arr(String string)
{
    assert(string.p);

    char *p = (char *)allocate((string.length + 1) * sizeof(char));
    if (!p)
        return NULL;

    size_t i = 0;
    for (i = 0; i < string.length; i++)
    {
        p[i] = string.p[i];
    }
    p[i] = '\0';

    return p;
}

char *stringchr(String string, char c)
{
    assert(string.p);

    for (size_t i = 0; i < string.length; i++)
    {
        if (string.p[i] == c)
            return string.p + i;
    }
    return NULL;
}

// своя функция вместо стандартного strtol, так как использую свои строки (без \0)
int string_to_num(struct String *string, size_t *ind_ptr)
{
    assert(string);

    while (*ind_ptr < string->length && isspace(string->p[*ind_ptr]))
        (*ind_ptr)++;

    if (*ind_ptr == string->length)
        return 0;

    int k = 1;
    if (string->p[*ind_ptr] == '-')
    {
        // если после минуса стоит число и строка не кончилась
        if (*ind_ptr + 1 == string->length || !isdigit(string->p[*ind_ptr + 1]))
            return 0;
        else
        {
            k = -1;
            (*ind_ptr)++;
        }
    }

    int res = 0;
    while (*ind_ptr < string->length && isdigit(string->p[*ind_ptr]))
    {
        char c = string->p[*ind_ptr];
        res = 10 * res + c - '0';
        (*ind_ptr)++;
    }

    return k * res;
}

char *get_str_num(double num)
{
    char buff[MAX_NODE_DATA_LENGTH] = {};

    int res = snprintf(buff, MAX_NODE_DATA_LENGTH, "%lg", num);

    if (res < 0)
        return NULL;

    char *p = strdup(buff);

    return p;
}

int nonregister_strcmp(const char *s1, const char *s2)
{
    assert(s1);
    assert(s2);

    size_t i = 0;
    for (i = 0; s1[i] && s2[i]; i++)
    {
        if (tolower(s1[i]) != tolower(s2[i]))
            break;
    }
    return tolower(s1[i]) - tolower(s2[i]);
}
