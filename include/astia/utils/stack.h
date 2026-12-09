#pragma once

#include <stddef.h>

#include "export.h"

/* Growable LIFO of fixed-size items, used for directory walks. */
typedef struct {
    unsigned char* items;
    size_t         count;
    size_t         capacity;
    size_t         item_size;
} cu_stack;

ASTIA_UTILS_API void cu_stack_init(cu_stack* stack, size_t item_size);

ASTIA_UTILS_API void cu_stack_destroy(cu_stack* stack);

ASTIA_UTILS_API void* cu_stack_top(const cu_stack* stack);

ASTIA_UTILS_API int cu_stack_push(cu_stack* stack, const void* item);

ASTIA_UTILS_API void cu_stack_pop(cu_stack* stack);
