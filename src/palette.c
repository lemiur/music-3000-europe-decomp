// palette.c -- the palettes: sorted lists of what the user has loaded (riffs, instruments, samples, videos), and the
// functions that delete what isn't used
//
// The memory of a list has room for 10 items more with each expansion, and 16 bytes to spare

#include "common.h"

/*
================
create_palette
================
*/
PALETTE *create_palette(void)
{
    PALETTE *palette;
    int size;

    palette = memalign(64, sizeof(PALETTE));
    memset(palette, 0, sizeof(*palette));

    size = 10 * sizeof(PALETTE_ITEMS) + 16;
    palette->items = memalign(64, size);
    memset(palette->items, 0, size);

    return palette;
}

/*
================
clear_palette
================
*/
int clear_palette(PALETTE *palette)
{
    int size;

    palette->item_count = 0;
    palette->total_nr_items = 0;
    palette->nr_expansions = 0;

    free(palette->items);
    size = 10 * sizeof(PALETTE_ITEMS) + 16;
    palette->items = memalign(64, size);
    memset(palette->items, 0, size);

    refresh_palette_list();

    return 0;
}

/*
================
add_item_to_palette

Adds an item at its place in the alphabet, unless it is there already; riffs and videos are sorted by category first.
Returns the place
================
*/
int add_item_to_palette(PALETTE *palette, char *nam, void *data_ptr)
{
    int slot;
    int cat1;
    int cat2;
    char *name1;
    char *name2;
    char name[128];

    if (check_for_dupes(palette, data_ptr)) {
        return 0;
    }
    strcpy(name, nam);

    palette->item_count++;
    if (palette->item_count == 10) {
        PALETTE_ITEMS *new_palette_items;
        int oldsize;
        int newsize;

        palette->nr_expansions++;

        oldsize = palette->nr_expansions * (10 * sizeof(PALETTE_ITEMS)) + 16;
        newsize = (palette->nr_expansions + 1) * (10 * sizeof(PALETTE_ITEMS)) + 16;
        new_palette_items = memalign(64, newsize);
        memset(new_palette_items, 0, newsize);
        memcpy(new_palette_items, palette->items, oldsize);
        free(palette->items);
        palette->items = new_palette_items;
        palette->item_count = 0;
    }

    if (palette == riff_palette) {
        for (slot = 0; slot < palette->total_nr_items; slot++) {
            cat1 = riff_ptr[(int) palette->items[slot].data]->category;
            name1 = riff_ptr[(int) palette->items[slot].data]->riff_name;

            cat2 = riff_ptr[(int) data_ptr]->category;
            name2 = riff_ptr[(int) data_ptr]->riff_name;

            if (cat1 > cat2 || (cat1 == cat2 && strcasecmp(name1, name2) > 0)) {
                memmove(&palette->items[slot + 1], &palette->items[slot], (palette->total_nr_items - slot) * 36);
                break;
            }
        }

        strcpy(name, riff_ptr[(int) data_ptr]->riff_name);
    } else if (palette == Video_riff_palette) {
        for (slot = 0; slot < palette->total_nr_items; slot++) {
            cat1 = vid_riff_ptr[(int) palette->items[slot].data]->type + 1;
            if (cat1 == 1 && vid_riff_ptr[(int) palette->items[slot].data]->nr_frames >= 2) {
                cat1 = 0;
            }
            name1 = vid_riff_ptr[(int) palette->items[slot].data]->riff_name;

            cat2 = vid_riff_ptr[(int) data_ptr]->type + 1;
            if (cat2 == 1 && vid_riff_ptr[(int) data_ptr]->nr_frames >= 2) {
                cat2 = 0;
            }
            name2 = vid_riff_ptr[(int) data_ptr]->riff_name;

            if (cat1 > cat2 || (cat1 == cat2 && strcasecmp(name1, name2) > 0)) {
                memmove(&palette->items[slot + 1], &palette->items[slot], (palette->total_nr_items - slot) * 36);
                break;
            }
        }

        strcpy(name, vid_riff_ptr[(int) data_ptr]->riff_name);
    } else {
        for (slot = 0; slot < palette->total_nr_items; slot++) {
            if (strcasecmp(palette->items[slot].name, name) > 0) {
                memmove(&palette->items[slot + 1], &palette->items[slot], (palette->total_nr_items - slot) * 36);
                break;
            }
        }
    }

    strncpy(palette->items[slot].name, name, 32);
    palette->items[slot].data = data_ptr;
    palette->total_nr_items++;

    refresh_palette_list();

    return slot;
}

/*
================
remove_item_from_palette
================
*/
int remove_item_from_palette(PALETTE *palette, int index)
{
    if (index < palette->total_nr_items) {
        // NOTE: moves one item more than there is, which is still inside the memory
        memmove(&palette->items[index], &palette->items[index + 1], (palette->total_nr_items - index) * 36);
        palette->total_nr_items--;
        if (palette->item_count > 0) {
            palette->item_count--;
        }
    }

    refresh_palette_list();

    return index;
}

/*
================
remove_data_from_palette

Removes all items with this content. Returns how many
================
*/
int remove_data_from_palette(PALETTE *palette, void *pData)
{
    int i;
    int j = 0;

    for (i = 0; i < palette->total_nr_items; i++) {
        if (palette->items[i].data == pData) {
            remove_item_from_palette(palette, i);
            j++;
        }
    }

    return j;
}

/*
================
find_palette_item_by_name

The place of the next item of that name, or -1
================
*/
int find_palette_item_by_name(PALETTE *palette, char *name, int start_index)
{
    int i;

    for (i = start_index; i < palette->total_nr_items; i++) {
        if (!strcmp(palette->items[i].name, name)) {
            return i;
        }
    }
    return -1;
}

/*
================
find_palette_item

The place of the item with this content, or -1
================
*/
int find_palette_item(PALETTE *palette, void *pData)
{
    int i;

    for (i = 0; i < palette->total_nr_items; i++) {
        if (palette->items[i].data == pData) {
            return i;
        }
    }
    return -1;
}

/*
================
get_palette_nr_items
================
*/
int get_palette_nr_items(PALETTE *palette)
{
    return palette->total_nr_items;
}

/*
================
get_palette_item_text
================
*/
char *get_palette_item_text(PALETTE *palette, int index_nr)
{
    return palette->items[index_nr].name;
}

/*
================
get_palette_item_data
================
*/
void *get_palette_item_data(PALETTE *palette, int index_nr)
{
    return palette->items[index_nr].data;
}

/*
================
change_palette_data

Exchanges a content for another one everywhere
================
*/
void change_palette_data(PALETTE *palette, void *pOldData, void *pNewData)
{
    int i;

    for (i = 0; i < palette->total_nr_items; i++) {
        if (palette->items[i].data == pOldData) {
            palette->items[i].data = pNewData;
        }
    }
}

/*
================
check_for_dupes

Is there an item with this content?
================
*/
int check_for_dupes(PALETTE *palette, void *data_ptr)
{
    int i;

    for (i = 0; i < palette->total_nr_items; i++) {
        if (data_ptr == palette->items[i].data) {
            return 1;
        }
    }
    return 0;
}

/*
================
Optimise_Video_Riff_Library

Deletes the video riffs that the video doesn't use
================
*/
void Optimise_Video_Riff_Library(void)
{
    int i;

    for (i = 0; i < LIB_VARS[3].palette->total_nr_items;) {
        int videoriff_nr = (int) LIB_VARS[3].palette->items[i].data;

        if (!VideoRiffUsed(videoriff_nr)) {
            delete_video_riff(videoriff_nr, 0);
            if (video_paste_riff == videoriff_nr) {
                video_paste_riff = 0;
            }

            remove_item_from_palette(LIB_VARS[3].palette, i);
            refresh_palette_list();
            i = 0;
        } else {
            i++;
        }
    }
}

/*
================
Optimise_Video_Library

Deletes the videos that no video riff uses
================
*/
void Optimise_Video_Library(void)
{
    int i;

    for (i = 0; i < LIB_VARS[4].palette->total_nr_items;) {
        int video_nr = (int) LIB_VARS[4].palette->items[i].data;

        if (!VideoUsed(video_nr, -1)) {
            delete_video(video_nr, 0);

            remove_item_from_palette(LIB_VARS[4].palette, i);
            refresh_palette_list();
            i = 0;
        } else {
            i++;
        }
    }
}

/*
================
add_item_list

Adds a number to a list, unless it is there already. Returns its place
================
*/
int add_item_list(ITEM_LIST *list, int item_nr)
{
    int i;

    for (i = 0; i < list->nr_items; i++) {
        if (list->item_list[i] == item_nr) {
            return i;
        }
    }
    list->item_list[list->nr_items] = item_nr;
    list->nr_items++;

    return list->nr_items - 1;
}

/*
================
Optimise_Riff

Deletes a riff, and its instruments and samples if nothing else uses them. The two lists are in the scratchpad
================
*/
void Optimise_Riff(int riff_nr)
{
    ITEM_LIST *inst_list = (ITEM_LIST *) 0x70000000;
    ITEM_LIST *samp_list = (ITEM_LIST *) (0x70000000 + sizeof(ITEM_LIST));
    int i;
    int x;
    RIFF *temp;

    if (riff_nr == pasting_riff_nr) {
        pasting_riff_nr = 0;
    }

    if (!riff_ptr[riff_nr]) {
        return;
    }

    work_riff->nr_notes = 0;
    work_riff = resize_riff(work_riff, 0);
    NMF_update_ptr(work_riff, &work_riff);

    temp = riff_ptr[riff_nr];
    NMF_update_ptr(riff_ptr[riff_nr], &temp);
    riff_ptr[riff_nr] = NULL;

    memset(inst_list, 0, sizeof(*inst_list));
    memset(samp_list, 0, sizeof(*samp_list));

    for (x = 0; x < temp->nr_notes; x++) {
        add_item_list(inst_list, note_ptr[temp->notes[x].note_nr]->instrument);
        add_item_list(samp_list, instrument_ptr[note_ptr[temp->notes[x].note_nr]->instrument]->key_assign.sample_nr);
    }

    riff_ptr[riff_nr] = temp;
    NMF_update_ptr(temp, &riff_ptr[riff_nr]);

    delete_riff(riff_nr, 0);

    for (i = 0; i < LIB_VARS[1].palette->total_nr_items; i++) {
        int instrument_nr = (int) LIB_VARS[1].palette->items[i].data;

        add_item_list(inst_list, instrument_nr);
        add_item_list(samp_list, instrument_ptr[instrument_nr]->key_assign.sample_nr);
    }

    for (i = 0; i < inst_list->nr_items; i++) {
        int instrument_nr = inst_list->item_list[i];

        if (!InstrumentUsed(instrument_nr)) {
            int palette_index;

            free_instrument(instrument_nr);

            palette_index = find_palette_item(LIB_VARS[1].palette, (void *) instrument_nr);
            if (palette_index != -1) {
                remove_item_from_palette(LIB_VARS[1].palette, palette_index);
            } else {
                scePrintf("ERROR ITEM NOT FOUND IN PALETTE LINE %s %d\n", "palette.c", 420);
            }
        }
    }

    for (i = 0; i < samp_list->nr_items; i++) {
        Optimise_Sample(samp_list->item_list[i]);
    }
    refresh_palette_list();
}

/*
================
Optimise_Instrument

Deletes an instrument, and its sample if nothing else uses it
================
*/
void Optimise_Instrument(int instrument_nr)
{
    int i;
    int palette_index;
    ITEM_LIST *samp_list = (ITEM_LIST *) (0x70000000 + sizeof(ITEM_LIST));

    if (!instrument_ptr[instrument_nr]) {
        return;
    }
    memset(samp_list, 0, sizeof(*samp_list));
    add_item_list(samp_list, instrument_ptr[instrument_nr]->key_assign.sample_nr);

    free_instrument(instrument_nr);

    palette_index = find_palette_item(LIB_VARS[1].palette, (void *) instrument_nr);
    if (palette_index != -1) {
        remove_item_from_palette(LIB_VARS[1].palette, palette_index);
    } else {
        scePrintf("ERROR ITEM NOT FOUND IN PALETTE LINE %s %d\n", "palette.c", 455);
    }

    for (i = 0; i < samp_list->nr_items; i++) {
        Optimise_Sample(samp_list->item_list[i]);
    }
    refresh_palette_list();

    if (instrument_nr == current_instrument_nr && !instrument_ptr[instrument_nr]) {
        current_instrument_nr = 0;
        default_note.instrument = 0;
    }
}

/*
================
Optimise_Sample

Deletes a sample and its palette item if no instrument uses it. Returns 1 if it did
================
*/
int Optimise_Sample(int nSample)
{
    if (!SampleUsed(nSample) && sample_ptr[nSample].alloc_location) {
        int palette_index;

        free_sample(nSample);

        palette_index = find_palette_item(LIB_VARS[2].palette, (void *) nSample);
        if (palette_index != -1) {
            remove_item_from_palette(LIB_VARS[2].palette, palette_index);
            return 1;
        } else {
            scePrintf("ERROR ITEM NOT FOUND IN PALETTE LINE %s %d\n", "palette.c", 490);
        }
    }
    return 0;
}

/*
================
palette_optimise

Deletes everything in the present palette that isn't used: 0 riffs, 1 instruments, 2 samples, 3 video riffs, 4 videos
================
*/
void palette_optimise(void)
{
    ITEM_LIST *inst_list = (ITEM_LIST *) 0x70000000;
    ITEM_LIST *samp_list = (ITEM_LIST *) (0x70000000 + sizeof(ITEM_LIST));

    memset(inst_list, 0, sizeof(*inst_list));
    memset(samp_list, 0, sizeof(*samp_list));

    reset_undo_buffer();

    switch (current_library) {
    case 0:
        {
            int i;

            for (i = 0; i < LIB_VARS[0].palette->total_nr_items;) {
                int riff_nr = (int) LIB_VARS[0].palette->items[i].data;

                if (!RiffUsed(riff_nr)) {
                    int palette_index;

                    Optimise_Riff(riff_nr);

                    palette_index = find_palette_item(LIB_VARS[0].palette, (void *) riff_nr);
                    if (palette_index != -1) {
                        remove_item_from_palette(LIB_VARS[0].palette, palette_index);
                    } else {
                        scePrintf("ERROR ITEM NOT FOUND IN PALETTE LINE %s %d\n", "palette.c", 534);
                    }

                    refresh_palette_list();
                    i = 0;
                } else {
                    i++;
                }
            }
        }
        break;
    case 1:
        {
            int i;

            memset(inst_list, 0, sizeof(*inst_list));
            memset(samp_list, 0, sizeof(*samp_list));
            for (i = 0; i < LIB_VARS[1].palette->total_nr_items;) {
                int instrument_nr = (int) LIB_VARS[1].palette->items[i].data;

                if (!InstrumentUsed(instrument_nr)) {
                    Optimise_Instrument(instrument_nr);
                    i = 0;
                } else {
                    i++;
                }
            }
        }
        break;
    case 2:
        {
            int i;

            for (i = 0; i < LIB_VARS[2].palette->total_nr_items;) {
                if (Optimise_Sample((int) LIB_VARS[2].palette->items[i].data)) {
                    i = 0;
                } else {
                    i++;
                }
            }
        }
        break;
    case 3:
        Optimise_Video_Riff_Library();
        // fall through: the videos that only those video riffs used
    case 4:
        Optimise_Video_Library();
    }
}
