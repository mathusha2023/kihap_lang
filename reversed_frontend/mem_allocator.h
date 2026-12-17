#ifndef MEM_ALLOCATOR_H
#define MEM_ALLOCATOR_H

#include <stddef.h>

const size_t START_ALLOCATION_SIZE = 32768; // bytes

int init_allocator(void);
void *allocate(size_t size);
void free_all(void);

#endif // MEM_ALLOCATOR_H
