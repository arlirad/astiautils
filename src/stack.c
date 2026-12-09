#include <astia/utils/stack.h>

#include <stdlib.h>
#include <string.h>

void cu_stack_init(cu_stack* stack, size_t item_size) {
    stack->items     = 0;
    stack->count     = 0;
    stack->capacity  = 0;
    stack->item_size = item_size;
}

void cu_stack_destroy(cu_stack* stack) {
    free(stack->items);

    stack->items    = 0;
    stack->count    = 0;
    stack->capacity = 0;
}

void* cu_stack_top(const cu_stack* stack) {
    if (stack->count == 0)
        return 0;

    return stack->items + (stack->count - 1) * stack->item_size;
}

int cu_stack_push(cu_stack* stack, const void* item) {
    if (stack->count == stack->capacity) {
        size_t next_capacity = stack->capacity == 0 ? 8 : stack->capacity * 2;

        unsigned char* grown = realloc(stack->items, next_capacity * stack->item_size);

        if (grown == 0)
            return -1;

        stack->items    = grown;
        stack->capacity = next_capacity;
    }

    memcpy(stack->items + stack->count * stack->item_size, item, stack->item_size);
    ++stack->count;

    return 0;
}

void cu_stack_pop(cu_stack* stack) {
    if (stack->count != 0)
        --stack->count;
}
