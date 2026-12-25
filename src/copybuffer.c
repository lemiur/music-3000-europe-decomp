// copybuffer.c -- a copy buffer: a list of items with their place in the tracks, for cut, copy and paste

#include "common.h"

/*
================
create_copy_buffer

A new buffer. The two functions are told of each item that comes in and goes, so that it isn't deleted meanwhile
================
*/
COPY_BUFFER *create_copy_buffer(void (*increment_instance)(), void (*decrement_instance)())
{
    COPY_BUFFER *copy_buffer;
    int size;

    copy_buffer = memalign(64, sizeof(COPY_BUFFER));
    memset(copy_buffer, 0, sizeof(*copy_buffer));

    size = 10 * sizeof(COPY_BUFFER_ITEMS);
    copy_buffer->items = memalign(64, size);
    memset(copy_buffer->items, 0, size);

    copy_buffer->increment_instance = increment_instance;
    copy_buffer->decrement_instance = decrement_instance;

    return copy_buffer;
}

/*
================
destroy_copy_buffer
================
*/
int destroy_copy_buffer(COPY_BUFFER *copy_buffer)
{
    int i;

    for (i = 0; i < copy_buffer->total_nr_items; i++) {
        if (copy_buffer->decrement_instance) {
            copy_buffer->decrement_instance(copy_buffer->items[i].item_nr);
        }
    }

    free(copy_buffer->items);
    free(copy_buffer);

    return 0;
}

/*
================
add_item_to_copy_buffer

Adds an item. The memory grows by 10 items at a time
================
*/
int add_item_to_copy_buffer(COPY_BUFFER *copy_buffer, int offset, int track, int item_nr)
{
    COPY_BUFFER_ITEMS *items;

    copy_buffer->item_count++;

    if (copy_buffer->item_count == 10) {
        COPY_BUFFER_ITEMS *new_copy_buffer_items;
        int oldsize;
        int newsize;

        copy_buffer->nr_expansions++;

        oldsize = copy_buffer->nr_expansions * (10 * sizeof(COPY_BUFFER_ITEMS));
        newsize = (copy_buffer->nr_expansions + 1) * (10 * sizeof(COPY_BUFFER_ITEMS));

        new_copy_buffer_items = memalign(64, newsize);
        if (new_copy_buffer_items) {
            memset(new_copy_buffer_items, 0, newsize);
            memcpy(new_copy_buffer_items, copy_buffer->items, oldsize);
            free(copy_buffer->items);
            copy_buffer->items = new_copy_buffer_items;

            copy_buffer->item_count = 0;
        } else {
            // no memory: the item is left out
            copy_buffer->nr_expansions--;
            copy_buffer->item_count--;
            return 0;
        }
    }

    items = &copy_buffer->items[copy_buffer->total_nr_items];
    items->offset = offset;
    items->track = track;
    items->item_nr = item_nr;

    if (copy_buffer->increment_instance) {
        copy_buffer->increment_instance(item_nr);
    }

    copy_buffer->total_nr_items++;

    return 0;
}

/*
================
get_copy_buffer_nr_items
================
*/
int get_copy_buffer_nr_items(COPY_BUFFER *copy_buffer)
{
    if (copy_buffer) {
        return copy_buffer->total_nr_items;
    }
    return 0;
}

/*
================
get_copy_buffer_item

Hands out an item's place and number. Returns the number, or -1
================
*/
inline int get_copy_buffer_item(COPY_BUFFER *copy_buffer, int index_nr, int *offset, int *track, int *item_nr)
{
    if (copy_buffer->total_nr_items < index_nr) {
        return -1;
    }

    *offset = copy_buffer->items[index_nr].offset;
    *track = copy_buffer->items[index_nr].track;
    *item_nr = copy_buffer->items[index_nr].item_nr;
    return *item_nr;
}
