// newmem.c -- the game's own heap of 18 MB for samples and films, without gaps: when a block is freed, everything
// behind it moves down A block is known by the address of the pointer to it, so that the pointer can be corrected when
// the block moves. Sizes are rounded up to 16 bytes.

#include "common.h"

int last_returned = 0;
int *callback_to_mem = NULL;
int callback_size = 0;
int NMF_has_moved = 0;
NM_TYPE_COUNTERS nm_counters[4];
void *heap_base;
int heap_top;
NM_MEM nm_mem[5000];
void (*NMF_adjust_callback[10])();

/*
================
NMF_initialise_adjustment_callback
================
*/
void NMF_initialise_adjustment_callback(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        NMF_adjust_callback[i] = NULL;
    }
}

/*
================
NMF_add_pointer_adjustment_callback

Adds a function that corrects other pointers into the heap, with NMF_adjust_pointer, after each move
================
*/
void NMF_add_pointer_adjustment_callback(void (*NM_callback)())
{
    int i;

    for (i = 0; i < 10; i++) {
        if (!NMF_adjust_callback[i]) {
            NMF_adjust_callback[i] = NM_callback;
            break;
        }
    }
}

/*
================
NMF_process_callbacks
================
*/
void NMF_process_callbacks(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (NMF_adjust_callback[i]) {
            NMF_adjust_callback[i]();
        }
    }
}

/*
================
NMF_adjust_pointer

Where a pointer into the heap points after the latest move
================
*/
void *NMF_adjust_pointer(void *ptr)
{
    if (ptr >= callback_to_mem && ptr <= heap_base + 0x1200000) {
        return ptr - callback_size;
    }
    return ptr;
}

/*
================
NMF_find_free_block
================
*/
int NMF_find_free_block(void)
{
    int i;

    for (i = last_returned; i < 5000; i++) {
        if (nm_mem[i].type == 0) {
            last_returned = i;
            return i;
        }
    }

    for (i = last_returned; i >= 0; i--) {
        if (nm_mem[i].type == 0) {
            last_returned = i;
            return i;
        }
    }

    last_returned = 0;
    scePrintf("NO FREE NM_BLOCKS\n");
    return -1;
}

/*
================
NMF_update_ptr

Another variable takes over the pointer to a block
================
*/
void NMF_update_ptr(void *ptr, void *new)
{
    int i;

    for (i = 0; i < 5000; i++) {
        if (nm_mem[i].type != 0) {
            if (*(void **) nm_mem[i].address == ptr) {
                nm_mem[i].address = new;
                break;
            }
        }
    }
}

/*
================
NMF_alloc

Allocates a block of a type, for the counters. ptr is the address of the pointer that the caller is going to set.
Returns NULL if there is no room
================
*/
void *NMF_alloc(int size, int type, void *ptr)
{
    int block_nr;
    void *address;

    block_nr = NMF_find_free_block();
    if (block_nr < 0) {
        scePrintf("ALLOCATION FAILED AT LINE %d\n", 171);
        return NULL;
    }

    nm_mem[block_nr].size = size;
    nm_mem[block_nr].address = ptr;
    nm_mem[block_nr].type = type;

    if (heap_top + size < 0x1200000) {
        address = heap_base + heap_top;
        size += 15;
        size &= ~0xF;
        heap_top += size;

        nm_counters[type].used_mem += size;
    } else {
        scePrintf(" ALLOCATION FAILED, OUT OF MEMORY  TRYING TO ALLOCATE %d bytes\n", size);
        nm_mem[block_nr].type = 0;

        address = NULL;
    }

    return address;
}

/*
================
NMF_create_checksum
================
*/
void NMF_create_checksum(void)
{
}

/*
================
NMF_checksum
================
*/
void NMF_checksum(void)
{
}

/*
================
NMF_get_moved_status
================
*/
int NMF_get_moved_status(void)
{
    return NMF_has_moved;
}

/*
================
NMF_clear_moved_status
================
*/
void NMF_clear_moved_status(void)
{
    NMF_has_moved = 0;
}

/*
================
NMF_move_allocations

Moves everything behind ptr down by size, and corrects the pointers to the blocks and those that are in the blocks.
Interrupts are off meanwhile. Returns the number of bytes moved
================
*/
int NMF_move_allocations(void *ptr, int size)
{
    int move_size = 0;
    int i;
    int x;
    int *from_mem;
    int *to_mem;
    int irq;

    from_mem = NULL;
    to_mem = NULL;

    irq = GET_INTERRUPT_STATUS();

    DI2();

    to_mem = ptr;

    for (i = 0; i < 5000; i++) {
        if (nm_mem[i].type != 0) {
            if (nm_mem[i].address >= to_mem && nm_mem[i].address <= heap_base + 0x1200000) {
                nm_mem[i].address = nm_mem[i].address - size;
            }

            if ((int) *(void **) nm_mem[i].address >= (int) ptr) {
                from_mem = *(int **) nm_mem[i].address;
                for (x = i; x < 5000; x++) {
                    if (nm_mem[x].type != 0) {
                        int msize;

                        msize = 0;

                        msize = nm_mem[x].size;

                        msize += 15;
                        msize &= ~0xF;
                        move_size += msize;

                        *(int *) nm_mem[x].address -= size;

                        if (nm_mem[x].address >= to_mem && nm_mem[x].address <= heap_base + 0x1200000) {
                            nm_mem[x].address = nm_mem[x].address - size;
                        }
                    }
                }

                break;
            }
        }
    }

    if (from_mem && move_size > 0 && from_mem != to_mem) {
        if ((int) from_mem > 0x4000000) {
            scePrintf("STRANGE FROM MOVE!\n");
            BREAK();
        }

        callback_size = size;
        callback_to_mem = ptr;

        memmove(to_mem, from_mem, move_size);
        NMF_process_callbacks();

        NMF_has_moved = 1;
    } else {
        // nothing under this test in the release
    }

    if (irq == 1) {
        EI2();
    }
    return move_size;
}

/*
================
NMF_qsort_compare

Order of the blocks in memory
================
*/
int NMF_qsort_compare(void *av, void *bv)
{
    NM_MEM *a = av;
    NM_MEM *b = bv;

    if (!a->address && b->address) {
        return 1;
    }
    if (a->address && !b->address) {
        return -1;
    }
    if (!a->address && !b->address) {
        return 0;
    }

    if (*(int *) a->address == *(int *) b->address) {
        return 0;
    }
    if (*(int *) a->address < *(int *) b->address) {
        return -1;
    }
    if (*(int *) a->address > *(int *) b->address) {
        return 1;
    }

    return 0;
}

/*
================
NMF_free
================
*/
int NMF_free(void *ptr)
{
    int i;

    qsort(nm_mem, 5000, sizeof(NM_MEM), NMF_qsort_compare);

    for (i = 0; i < 5000; i++) {
        if (nm_mem[i].type != 0) {
            if (*(void **) nm_mem[i].address == ptr) {
                int size;

                size = nm_mem[i].size;
                size += 15;
                size &= ~0xF;
                heap_top -= size;

                nm_counters[nm_mem[i].type].used_mem -= size;

                nm_mem[i].type = 0;

                NMF_move_allocations(ptr, size);

                memset(&nm_mem[i], 0, sizeof(nm_mem[i]));
                return 0;
            }
        }
    }

    return -1;
}

/*
================
NM_get_alloc_size
================
*/
int NM_get_alloc_size(void *ptr)
{
    int i;

    for (i = 0; i < 5000; i++) {
        if (nm_mem[i].type != 0) {
            if (*(void **) nm_mem[i].address == ptr) {
                int size;

                size = nm_mem[i].size;
                size += 15;
                size &= ~0xF;

                return size;
            }
        }
    }
    return 0;
}

/*
================
NM_get_alloc_type_size
================
*/
int NM_get_alloc_type_size(int type)
{
    return nm_counters[type].used_mem;
}

/*
================
NMF_resize_mem

Makes a block smaller. Returns the number of bytes that moved
================
*/
int NMF_resize_mem(void *ptr, int new_size)
{
    int i;
    int x;
    int size;

    qsort(nm_mem, 5000, sizeof(NM_MEM), NMF_qsort_compare);

    for (i = 0; i < 5000; i++) {
        if (nm_mem[i].type != 0) {
            if (*(void **) nm_mem[i].address == ptr) {
                if (new_size > (int) nm_mem[i].size) {
                    scePrintf("ERROR RESIZING BLOCK MUST BE SMALLER THAN CURRENT ALLOCATION IN %s %d\n",
                            "newmem.c", 518);
                    BREAK();
                } else {
                    int move_amount;

                    memset(ptr + new_size, 0xBA, nm_mem[i].size - new_size);
                    new_size += 15;
                    new_size &= ~0xF;

                    move_amount = nm_mem[i].size;
                    move_amount += 15;
                    move_amount &= ~0xF;
                    move_amount -= new_size;

                    heap_top -= move_amount;

                    nm_mem[i].size = new_size;
                    nm_counters[nm_mem[i].type].used_mem -= move_amount;

                    x = nm_mem[i].type;
                    nm_mem[i].type = 0;
                    size = NMF_move_allocations(ptr + new_size, move_amount);
                    nm_mem[i].type = x;

                    return size;
                }
            }
        }
    }

    return 0;
}

/*
================
NMF_newmem_zap_allocations
================
*/
void NMF_newmem_zap_allocations(void)
{
    heap_top = 0;
    last_returned = 0;

    memset(nm_mem, 0, sizeof(nm_mem));

    memset(nm_counters, 0, sizeof(nm_counters));
}

/*
================
NM_get_free_ram_size
================
*/
int NM_get_free_ram_size(void)
{
    return 0x1200000 - heap_top;
}

/*
================
NMF_init_new_mem
================
*/
int NMF_init_new_mem(void)
{
    scePrintf("size of block %d\n", sizeof(NM_MEM));

    heap_top = 0;
    last_returned = 0;
    NMF_has_moved = 0;

    heap_base = memalign(128, 0x1200000);

    if (!heap_base) {
        scePrintf("NO ROOM FOR HEAP BASE\n");
        return -1;
    } else {
        scePrintf("%d bytes allocated for heap\n", 0x1200000);
    }

    memset(nm_mem, 0, sizeof(nm_mem));

    memset(nm_counters, 0, sizeof(nm_counters));

    NMF_initialise_adjustment_callback();

    return 0;
}
