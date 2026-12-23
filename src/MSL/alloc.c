#include <internal/alloc.h>
#include <internal/mem.h>
#include <runtime/GCN_mem_alloc.h>

// The names of the types, members and macros in this file are guesses, except
// for the functions and data that have symbols.
//
// The heap is a ring of blocks, and a block is cut into sub-blocks. A free
// sub-block has its size at its end too. Small allocations are pieces of a
// fixed-size sub-block.

#define NUM_FIX_POOLS 6
#define MAX_FIX_SIZE 68

typedef struct SubBlock {
    u32 size;              // at 0x0
    struct Block* block;   // at 0x4
    struct SubBlock* prev; // at 0x8
    struct SubBlock* next; // at 0xC
} SubBlock;

typedef struct Block {
    struct Block* prev; // at 0x0
    struct Block* next; // at 0x4
    u32 max_size;       // at 0x8
    u32 size;           // at 0xC
} Block;

typedef struct FixSubBlock {
    struct FixBlock* block;   // at 0x0
    struct FixSubBlock* next; // at 0x4
} FixSubBlock;

typedef struct FixBlock {
    struct FixBlock* prev;  // at 0x0
    struct FixBlock* next;  // at 0x4
    u32 client_size;        // at 0x8
    FixSubBlock* start;     // at 0xC
    u32 num_allocated;      // at 0x10
} FixBlock;

typedef struct FixPool {
    FixBlock* tail; // at 0x0
    FixBlock* head; // at 0x4
} FixPool;

typedef struct MemPool {
    Block* start;                 // at 0x0
    FixPool fixed[NUM_FIX_POOLS]; // at 0x4
} MemPool;

// The low three bits of a size hold flags
#define SIZE_FLAGS 0x7
#define THIS_ALLOC 0x2
#define PREV_ALLOC 0x4

// Low bit of SubBlock::block: not a piece of a fixed-size sub-block
#define VAR_BLOCK 0x1

#define SUBBLOCK_HEADER_SIZE 8

#define SUBBLOCK_SIZE(sub) ((sub)->size & ~SIZE_FLAGS)
#define SUBBLOCK_IS_FREE(sub) (!((sub)->size & THIS_ALLOC))
#define SUBBLOCK_AT(sub, offset) ((SubBlock*)((char*)(sub) + (offset)))
#define SUBBLOCK_FOOTER(sub, size) (*(u32*)((char*)(sub) + (size) - sizeof(u32)))
#define SUBBLOCK_BLOCK(sub) ((Block*)((u32)(sub)->block & ~VAR_BLOCK))

#define SUBBLOCK_SET_SIZE(sub, new_size)                                       \
    (sub)->size &= SIZE_FLAGS;                                                 \
    (sub)->size |= (new_size) & ~SIZE_FLAGS;                                   \
    if (SUBBLOCK_IS_FREE(sub)) {                                               \
        SUBBLOCK_FOOTER(sub, new_size) = (new_size);                           \
    }

#define BLOCK_SIZE(block) ((block)->size & ~SIZE_FLAGS)

// The last word of a block points to its first free sub-block
#define BLOCK_START(block)                                                     \
    (*(SubBlock**)((char*)(block) + BLOCK_SIZE(block) - sizeof(u32)))

void SubBlock_merge_next(SubBlock* sub, SubBlock** start);

static const u32 fix_pool_sizes[NUM_FIX_POOLS] = {4, 12, 20, 36, 52, MAX_FIX_SIZE};

static inline SubBlock* SubBlock_merge_prev(SubBlock* sub, SubBlock** start) {
    u32 prevSize;
    SubBlock* prev;

    if (!(sub->size & PREV_ALLOC)) {
        prevSize = SUBBLOCK_FOOTER(sub, 0);

        if (prevSize & THIS_ALLOC) {
            return sub;
        }

        prev = SUBBLOCK_AT(sub, -prevSize);
        SUBBLOCK_SET_SIZE(prev, prevSize + SUBBLOCK_SIZE(sub));

        if (*start == sub) {
            *start = (*start)->next;
        }

        sub->next->prev = sub->prev;
        sub->next->prev->next = sub->next;
        return prev;
    }

    return sub;
}

void Block_link(Block* block, SubBlock* sub) {
    SubBlock** start;
    u32 size = SUBBLOCK_SIZE(sub);

    sub->size &= ~THIS_ALLOC;
    SUBBLOCK_AT(sub, size)->size &= ~PREV_ALLOC;
    SUBBLOCK_FOOTER(sub, size) = size;

    start = &BLOCK_START(block);

    if (*start != NULL) {
        sub->prev = (*start)->prev;
        sub->prev->next = sub;
        sub->next = *start;
        (*start)->prev = sub;
        *start = sub;
        *start = SubBlock_merge_prev(*start, start);
        SubBlock_merge_next(*start, start);
    } else {
        *start = sub;
        sub->prev = sub;
        sub->next = sub;
    }

    if (block->max_size < SUBBLOCK_SIZE(*start)) {
        block->max_size = SUBBLOCK_SIZE(*start);
    }
}

void SubBlock_merge_next(SubBlock* sub, SubBlock** start) {
    SubBlock* next = SUBBLOCK_AT(sub, SUBBLOCK_SIZE(sub));
    u32 size;

    if (SUBBLOCK_IS_FREE(next)) {
        size = SUBBLOCK_SIZE(sub) + SUBBLOCK_SIZE(next);
        SUBBLOCK_SET_SIZE(sub, size);

        if (SUBBLOCK_IS_FREE(sub)) {
            SUBBLOCK_AT(sub, size)->size &= ~PREV_ALLOC;
        } else {
            SUBBLOCK_AT(sub, size)->size |= PREV_ALLOC;
        }

        if (*start == next) {
            *start = (*start)->next;
        }

        if (*start == next) {
            *start = NULL;
        }

        next->next->prev = next->prev;
        next->prev->next = next->next;
    }
}

static inline Block* unlink_block(MemPool* pool, Block* block) {
    Block* next = block->next;

    if (next == block) {
        next = NULL;
    }

    if (pool->start == block) {
        pool->start = next;
    }

    if (next != NULL) {
        next->prev = block->prev;
        next->prev->next = next;
    }

    block->next = NULL;
    block->prev = NULL;
    return next;
}

static inline int is_block_empty(Block* block) {
    SubBlock* sub = (SubBlock*)(block + 1);

    // One free sub-block between the header and the pointer at the end
    return SUBBLOCK_IS_FREE(sub) &&
           SUBBLOCK_SIZE(sub) ==
               BLOCK_SIZE(block) - sizeof(Block) - SUBBLOCK_HEADER_SIZE;
}

static inline void deallocate_from_var_pools(MemPool* pool, void* ptr) {
    SubBlock* sub = SUBBLOCK_AT(ptr, -SUBBLOCK_HEADER_SIZE);
    Block* block = SUBBLOCK_BLOCK(sub);

    Block_link(block, sub);

    if (is_block_empty(block)) {
        unlink_block(pool, block);
        __sys_free(block);
    }
}

void deallocate_from_fixed_pools(MemPool* pool, void* ptr, u32 size) {
    u32 i = 0;
    FixSubBlock* sub;
    FixBlock* block;
    FixPool* fixed;

    while (size > fix_pool_sizes[i]) {
        i++;
    }

    sub = (FixSubBlock*)((char*)ptr - sizeof(FixBlock*));
    block = sub->block;
    fixed = &pool->fixed[i];

    // A block that was full goes to the front
    if (block->start == NULL && fixed->head != block) {
        if (fixed->tail == block) {
            fixed->head = fixed->head->prev;
            fixed->tail = fixed->tail->prev;
        } else {
            block->prev->next = block->next;
            block->next->prev = block->prev;
            block->next = fixed->head;
            block->prev = block->next->prev;
            block->prev->next = block;
            block->next->prev = block;
            fixed->head = block;
        }
    }

    sub->next = block->start;
    block->start = sub;

    if (--block->num_allocated == 0) {
        if (fixed->head == block) {
            fixed->head = block->next;
        }

        if (fixed->tail == block) {
            fixed->tail = block->prev;
        }

        block->prev->next = block->next;
        block->next->prev = block->prev;

        if (fixed->head == block) {
            fixed->head = NULL;
        }

        if (fixed->tail == block) {
            fixed->tail = NULL;
        }

        deallocate_from_var_pools(pool, block);
    }
}

static inline u32 get_allocation_size(void* ptr) {
    FixSubBlock* sub = (FixSubBlock*)((char*)ptr - sizeof(FixBlock*));

    return !((u32)sub->block & VAR_BLOCK)
               ? sub->block->client_size
               : SUBBLOCK_SIZE(SUBBLOCK_AT(ptr, -SUBBLOCK_HEADER_SIZE)) -
                     SUBBLOCK_HEADER_SIZE;
}

void free(void* ptr) {
    static MemPool protopool;
    static u8 init;
    u32 size;
    MemPool* pool;

    if (!init) {
        memset(&protopool, 0, sizeof(MemPool));
        init = TRUE;
    }

    pool = &protopool;

    if (ptr == NULL) {
        return;
    }

    size = get_allocation_size(ptr);

    if (size <= MAX_FIX_SIZE) {
        deallocate_from_fixed_pools(pool, ptr, size);
    } else {
        deallocate_from_var_pools(pool, ptr);
    }
}
