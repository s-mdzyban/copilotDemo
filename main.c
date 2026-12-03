/*
 * Simple Heap Manager
 * Supports:
 *   - heap_init()
 *   - heap_alloc()
 *   - heap_free()
 *
 * Uses a fixed-size memory pool.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define HEAP_SIZE (1024 * 1024) /* 1 MB */

typedef struct BlockHeader {
    size_t size;
    int free;
    struct BlockHeader *next;
} BlockHeader;

static uint8_t heap[HEAP_SIZE];
static BlockHeader *free_list = NULL;

void heap_init(void)
{
    free_list = (BlockHeader *)heap;

    free_list->size = HEAP_SIZE - sizeof(BlockHeader);
    free_list->free = 1;
    free_list->next = NULL;
}

static void split_block(BlockHeader *block, size_t size)
{
    if (block->size <= size + sizeof(BlockHeader))
        return;

    BlockHeader *new_block =
        (BlockHeader *)((uint8_t *)(block + 1) + size);

    new_block->size =
        block->size - size - sizeof(BlockHeader);
    new_block->free = 1;
    new_block->next = block->next;

    block->size = size;
    block->next = new_block;
}

void *heap_alloc(size_t size)
{
    if (size == 0)
        return NULL;

    BlockHeader *current = free_list;

    while (current)
    {
        if (current->free && current->size >= size)
        {
            split_block(current, size);

            current->free = 0;
            return (void *)(current + 1);
        }

        current = current->next;
    }

    return NULL; /* Out of memory */
}

static void coalesce(void)
{
    BlockHeader *current = free_list;

    while (current && current->next)
    {
        if (current->free && current->next->free)
        {
            current->size +=
                sizeof(BlockHeader) +
                current->next->size;

            current->next = current->next->next;
        }
        else
        {
            current = current->next;
        }
    }
}

void heap_free(void *ptr)
{
    if (!ptr)
        return;

    BlockHeader *block =
        ((BlockHeader *)ptr) - 1;

    block->free = 1;

    coalesce();
}

/* Debug helper */
void heap_dump(void)
{
    BlockHeader *current = free_list;
    size_t index = 0;

    printf("Heap layout:\n");

    while (current)
    {
        printf(
            "Block %zu: size=%zu free=%d\n",
            index++,
            current->size,
            current->free);

        current = current->next;
    }
}

int main(void)
{
    heap_init();

    void *a = heap_alloc(128);
    void *b = heap_alloc(256);

    heap_dump();

    heap_free(a);
    heap_free(b);

    printf("\nAfter free:\n");
    heap_dump();

    return 0;
}