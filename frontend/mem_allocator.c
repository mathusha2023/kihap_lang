#include "mem_allocator.h"
#include <stdlib.h>

static void *buffer = NULL;
static void *p = NULL;
static size_t allocation_size = 0;
const static size_t ALIGNMENT = 8;

int init_allocator(void)
{
    buffer = malloc(START_ALLOCATION_SIZE);
    if (!buffer)
        return 1;

    p = buffer;
    allocation_size = START_ALLOCATION_SIZE;
    return 0;
}

void *allocate(size_t size)
{
    if (!buffer)
        return NULL;

    if ((size_t)p + size < (size_t)buffer + allocation_size)
    {
        size_t res = (size_t)p + ALIGNMENT - (size_t)p % ALIGNMENT;
        p = (void *)(res + size);
        return (void *)res;
    }

    size_t offset = (size_t)p - (size_t)buffer;
    allocation_size *= 2;

    buffer = realloc(buffer, allocation_size);
    if (!buffer)
        return NULL;

    p = (void *)((size_t)buffer + offset);
    return allocate(size);
}

void free_all(void)
{
    free(buffer);
    buffer = NULL;
    p = NULL;
    allocation_size = 0;
}
