// riff.c -- the riffs: lists of notes. The riff editor works on a copy, work_riff

#include "common.h"

int WorkRiffNew = 0;
int user_riff_count = 0;
RIFF *work_riff;
RIFF *riff_ptr[2048];
RIFF *new_riff_ptr;

/*
================
get_note_index

The place of a key's note that starts at offset, or on request sounds there. -1: none
================
*/
int get_note_index(RIFF *riff, int offset, int key_nr, int use_length)
{
    int o;
    int found = -1;

    for (o = 0; o < riff->nr_notes; o++) {
        if (key_nr == note_ptr[riff->notes[o].note_nr]->key_nr) {
            if (offset == riff->notes[o].offset) {
                found = o;
                break;
            }

            if (use_length) {
                if (riff->notes[o].offset <= offset && riff->notes[o].offset
                        + note_ptr[riff->notes[o].note_nr]->length > offset) {
                    found = o;
                    break;
                }
            }
        }
    }

    return found;
}

/*
================
get_max_note_length

How long a key's note at offset can be before the next one begins
================
*/
int get_max_note_length(RIFF *riff, int offset, int key)
{
    int i;
    int max = 999999;

    for (i = 0; i < riff->nr_notes; i++) {
        if (note_ptr[riff->notes[i].note_nr]->key_nr == key) {
            if (riff->notes[i].offset > offset) {
                if (max > riff->notes[i].offset - offset) {
                    max = riff->notes[i].offset - offset;
                }
            }
        }
    }

    return max;
}

/*
================
get_max_note_length_back

How far back from offset the note before ends, and 32 more
================
*/
int get_max_note_length_back(RIFF *riff, int offset, int key)
{
    int i;
    int max = 999999;

    for (i = 0; i < riff->nr_notes; i++) {
        if (note_ptr[riff->notes[i].note_nr]->key_nr == key) {
            if (riff->notes[i].offset < offset) {
                if (max > offset - (riff->notes[i].offset + note_ptr[riff->notes[i].note_nr]->length)) {
                    max = offset - (riff->notes[i].offset + note_ptr[riff->notes[i].note_nr]->length);
                }
            }
        }
    }

    max += 32;
    return max;
}

/*
================
get_note_number

The number of that note in note_ptr, or -1
================
*/
int get_note_number(RIFF *riff, int offset, int key_nr, int use_length)
{
    int i;

    i = get_note_index(riff, offset, key_nr, use_length);
    if (i != -1) {
        return riff->notes[i].note_nr;
    } else {
        return i;
    }
}

/*
================
get_riff_colour_index
================
*/
int get_riff_colour_index(int riff_nr)
{
    return riff_ptr[riff_nr]->colour_index;
}

/*
================
get_riff_category
================
*/
int get_riff_category(int riff_nr)
{
    return riff_ptr[riff_nr]->category;
}

/*
================
get_riff_nr_bars
================
*/
int get_riff_nr_bars(int riff_nr)
{
    return riff_ptr[riff_nr]->nr_bars;
}

/*
================
get_free_riff_nr

The first free number, or -1
================
*/
int get_free_riff_nr(void)
{
    int i;

    for (i = 1; i < 2048; i++) {
        if (!riff_ptr[i]) {
            return i;
        }
    }
    return -1;
}

/*
================
delete_riff

Frees a riff. Without the flag its notes have a user less
================
*/
void delete_riff(int riff_nr, int flag)
{
    int i;

    if (flag == 0) {
        for (i = 0; i < riff_ptr[riff_nr]->nr_notes; i++) {
            UnUseNote(riff_ptr[riff_nr]->notes[i].note_nr);
        }
    }

    NMF_free(riff_ptr[riff_nr]);

    riff_ptr[riff_nr] = NULL;
}

/*
================
RiffUsePtr

Counts one more user. Returns the count
================
*/
int RiffUsePtr(RIFF *riff)
{
    riff->instance++;
    return riff->instance;
}

/*
================
RiffUse
================
*/
int RiffUse(int riff_nr)
{
    return RiffUsePtr(riff_ptr[riff_nr]);
}

/*
================
RiffUnUse

Nothing to do: undoredo.c and palette.c look for unused riffs
================
*/
void RiffUnUse(int riff_nr, int flag)
{
    return;
    // NOTE: the original still has the code that counted a user less
    if (riff_ptr[riff_nr]) {
        riff_ptr[riff_nr]->instance--;
        if (!riff_ptr[riff_nr]->instance) {
            delete_riff(riff_nr, flag);
        }
    }
}

/*
================
alloc_riff
================
*/
RIFF *alloc_riff(int nr_notes)
{
    int alloc_size = nr_notes * sizeof(NOTE_LIST) + sizeof(RIFF);

    new_riff_ptr = NMF_alloc(alloc_size, 1, &new_riff_ptr);

    if (new_riff_ptr) {
        memset(new_riff_ptr, 0, alloc_size);
    }
    return new_riff_ptr;
}

/*
================
NewRiff

An empty riff. Returns its number, or -1
================
*/
int NewRiff(void)
{
    int riff_nr = get_free_riff_nr();

    if (riff_nr == -1) {
        return riff_nr;
    }
    new_riff_ptr = alloc_riff(0);
    if (!new_riff_ptr) {
        return -1;
    }
    riff_ptr[riff_nr] = new_riff_ptr;
    NMF_update_ptr(riff_ptr[riff_nr], &riff_ptr[riff_nr]);

    return riff_nr;
}

/*
================
resize_riff

Moves a riff to memory for another number of notes
================
*/
RIFF *resize_riff(RIFF *old_riff, int new_nr_notes)
{
    int alloc_size;

    alloc_size = new_nr_notes * sizeof(NOTE_LIST) + sizeof(RIFF);

    new_riff_ptr = NMF_alloc(alloc_size, 1, &new_riff_ptr);

    if (new_riff_ptr) {
        // BUG: copies the new size, so it reads behind the old riff when that grows
        memcpy(new_riff_ptr, old_riff, alloc_size);
        NMF_free(old_riff);
    }

    return new_riff_ptr;
}

/*
================
calculate_riff_nr_bars

The number of bars up to the end of the last note
================
*/
int calculate_riff_nr_bars(RIFF *riff)
{
    int i;
    int hi = 0;
    int nrbars;

    for (i = 0; i < riff->nr_notes; i++) {
        int notesize;

        notesize = riff->notes[i].offset + note_ptr[riff->notes[i].note_nr]->length;
        hi = MAX(hi, notesize);
    }

    nrbars = (hi - 1) / (PS_notes_per_bar * 32) + 1;

    return nrbars;
}

/*
================
add_note_to_riff

Puts a note into work_riff, in the order of time. Returns its place, or -1 when the key sounds there already
================
*/
int add_note_to_riff(int offset, int note_nr)
{
    RIFF *riff;
    int o;

    if (!note_ptr[note_nr]) {
        return -1;
    }
    if (note_ptr[note_nr]->key_nr >= 96) {
        return -1;
    }

    for (o = 0; o < work_riff->nr_notes; o++) {
        if (work_riff->notes[o].offset >= offset && work_riff->notes[o].offset < note_ptr[note_nr]->length + offset) {
            if (note_ptr[work_riff->notes[o].note_nr]->key_nr == note_ptr[note_nr]->key_nr) {
                scePrintf("Can't Paste Note Here, Already One Here!!!\n");
                return -1;
            }
        }
        if (work_riff->notes[o].offset <= offset && work_riff->notes[o].offset
                + note_ptr[work_riff->notes[o].note_nr]->length > offset) {
            if (note_ptr[work_riff->notes[o].note_nr]->key_nr == note_ptr[note_nr]->key_nr) {
                scePrintf("Can't Paste Note Here, Already One Here!!!\n");
                return -1;
            }
        }
    }

    riff = resize_riff(work_riff, work_riff->nr_notes + 1);
    if (!riff) {
        return -1;
    }
    work_riff = riff;
    NMF_update_ptr(work_riff, &work_riff);

    work_riff->nr_notes++;

    for (o = 0; o < work_riff->nr_notes; o++) {
        if (work_riff->notes[o].offset > offset) {
            break;
        }
    }

    if (work_riff->nr_notes == o) {
        o--;
    } else {
        memmove(&work_riff->notes[o + 1], &work_riff->notes[o], (work_riff->nr_notes - o) * sizeof(NOTE_LIST));
    }

    work_riff->notes[o].note_nr = note_nr;
    work_riff->notes[o].offset = offset;

    work_riff->nr_bars = calculate_riff_nr_bars(riff);

    return o;
}

/*
================
delete_note_from_stored_riff

Takes note number o out of a riff
================
*/
int delete_note_from_stored_riff(int riff_nr, int o)
{
    int found = 0;
    RIFF *riff;

    riff = riff_ptr[riff_nr];

    memmove(&riff->notes[o], &riff->notes[o + 1], (riff->nr_notes - o - 1) * sizeof(NOTE_LIST));

    riff->nr_notes--;

    riff_ptr[riff_nr] = resize_riff(riff_ptr[riff_nr], riff->nr_notes);
    NMF_update_ptr(riff_ptr[riff_nr], &riff_ptr[riff_nr]);

    if (!riff_ptr[riff_nr]) {
        return -1;
    }

    return found;
}

/*
================
delete_note_from_riff

Takes a note out of work_riff: that of a key at offset, or note number offset if the key is -1. Returns -1 without
memory
================
*/
int delete_note_from_riff(int offset, int key_nr, int use_length)
{
    int o;
    RIFF *riff = work_riff;

    if (key_nr != -1) {
        o = get_note_index(riff, offset, key_nr, use_length);
    } else {
        o = offset;
    }

    if (o != -1) {
        int nOldBars = riff->nr_bars;

        memmove(&riff->notes[o], &riff->notes[o + 1], (riff->nr_notes - o - 1) * sizeof(NOTE_LIST));

        riff->nr_notes--;

        if (key_nr > 0) {
            riff->nr_bars = calculate_riff_nr_bars(riff);
        }

        work_riff = resize_riff(riff, riff->nr_notes);
        if (!work_riff) {
            work_riff = riff;
            work_riff->nr_notes++;
            work_riff->nr_bars = nOldBars;

            return -1;
        }

        NMF_update_ptr(work_riff, &work_riff);
    } else {
        scePrintf("no note at given position offset %d key %d\n", offset, key_nr);
    }
    return 0;
}

/*
================
RiffClearAll

Frees them all
================
*/
void RiffClearAll(void)
{
    int i;

    for (i = 2047; i >= 0; i--) {
        if (riff_ptr[i]) {
            NMF_free(riff_ptr[i]);
            riff_ptr[i] = NULL;
        }
    }
}

/*
================
riff_to_work_buffer

Copies a riff to work_riff; number 0 gives an empty one with a new name. Returns -1 if there is no such riff
================
*/
int riff_to_work_buffer(int riff_nr)
{
    int size;

    if (riff_nr == 0) {
        size = work_riff->nr_notes * sizeof(NOTE_LIST) + sizeof(RIFF);
        memset(work_riff, 0, size);
        work_riff = resize_riff(work_riff, work_riff->nr_notes);
        NMF_update_ptr(work_riff, &work_riff);
        WorkRiffNew = 0;

        user_riff_count++;
        sprintf(work_riff->riff_name, "Riff %03d", user_riff_count);
        return 0;
    }

    if (riff_ptr[riff_nr]) {
        size = riff_ptr[riff_nr]->nr_notes * sizeof(NOTE_LIST) + sizeof(RIFF);

        work_riff = resize_riff(work_riff, riff_ptr[riff_nr]->nr_notes);
        NMF_update_ptr(work_riff, &work_riff);

        memcpy(work_riff, riff_ptr[riff_nr], size);

        WorkRiffNew = 1;

        return 0;
    } else {
        return -1;
    }
}

/*
================
abort_work_buffer

Nothing to do
================
*/
int abort_work_buffer(void)
{
    return 0;
}

/*
================
work_buffer_to_riff

Stores work_riff under a number, or a new one for 0. A new riff's category follows from its first instrument's folder.
Returns the number, or -1
================
*/
int work_buffer_to_riff(int riffnr, int new_riff)
{
    int size;
    int riff_nr;

    if (riffnr == 0) {
        riff_nr = get_free_riff_nr();
    } else {
        riff_nr = riffnr;
    }

    size = work_riff->nr_notes * sizeof(NOTE_LIST) + sizeof(RIFF);

    if (riff_ptr[riff_nr]) {
        work_riff->instance = riff_ptr[riff_nr]->instance;

        delete_riff(riff_nr, 1);
    }

    riff_ptr[riff_nr] = alloc_riff(work_riff->nr_notes);

    if (!riff_ptr[riff_nr]) {
        scePrintf("FAILED TO ALLOCATE A NEW RIFF IN %s line %d\n", "riff.c", 567);
        return -1;
    }
    NMF_update_ptr(riff_ptr[riff_nr], &riff_ptr[riff_nr]);

    memcpy(riff_ptr[riff_nr], work_riff, size);

    if (new_riff == 1) {
        if (strstr(instrument_ptr[note_ptr[work_riff->notes[0].note_nr]->instrument]->filename, "/rhythm/")) {
            riff_ptr[riff_nr]->category = 0;
        } else if (strstr(instrument_ptr[note_ptr[work_riff->notes[0].note_nr]->instrument]->filename, "/bass/")) {
            riff_ptr[riff_nr]->category = 1;
        } else if (strstr(instrument_ptr[note_ptr[work_riff->notes[0].note_nr]->instrument]->filename, "/melody/")) {
            riff_ptr[riff_nr]->category = 2;
        } else if (strstr(instrument_ptr[note_ptr[work_riff->notes[0].note_nr]->instrument]->filename, "/vocals/")) {
            riff_ptr[riff_nr]->category = 3;
        } else {
            riff_ptr[riff_nr]->category = 0;
        }
    }
    return riff_nr;
}

/*
================
init_riff

No riffs but an empty work_riff
================
*/
void init_riff(void)
{
    int riff_nr;

    memset(riff_ptr, 0, sizeof(riff_ptr));

    riff_nr = NewRiff();

    work_riff = riff_ptr[riff_nr];
    NMF_update_ptr(work_riff, &work_riff);

    riff_ptr[riff_nr] = NULL;
}

/*
================
CloneRiff

Adds a copy with a name and colour of its own: "NAME#N". Returns its number, or -1
================
*/
int CloneRiff(int existing_riff_nr)
{
    int riff_nr;
    int size;
    RIFF *riff;
    char s[256];
    char d[256];
    char *pPtr;

    memset(s, 0, sizeof(s));
    memset(d, 0, sizeof(d));

    if (!riff_ptr[existing_riff_nr]) {
        return -1;
    }

    riff_nr = get_free_riff_nr();
    if (riff_nr == -1) {
        return riff_nr;
    }
    riff = alloc_riff(riff_ptr[existing_riff_nr]->nr_notes);

    if (!riff) {
        return -1;
    }
    size = riff_ptr[existing_riff_nr]->nr_notes * sizeof(NOTE_LIST) + sizeof(RIFF);

    memcpy(riff, riff_ptr[existing_riff_nr], size);

    riff->instance = 0;

    strcat(s, riff_ptr[existing_riff_nr]->riff_name);

    pPtr = strrchr(s, '#');
    if (pPtr) {
        *pPtr = '\0';
    }
    sprintf(d, "#%d", user_riff_count++);
    strcat(s, d);

    memset(riff->riff_name, 0, sizeof(riff->riff_name));
    strncpy(riff->riff_name, s, 15);

    riff_ptr[riff_nr] = riff;
    NMF_update_ptr(riff_ptr[riff_nr], &riff_ptr[riff_nr]);
    ReColourRiff(riff_nr);

    update_grid(song_grid);

    return riff_nr;
}

/*
================
ReColourRiff

The next of the 8 colours
================
*/
void ReColourRiff(int riff_nr)
{
    if (!riff_ptr[riff_nr]) {
        return;
    }
    riff_ptr[riff_nr]->colour_index++;

    riff_ptr[riff_nr]->colour_index &= 7;
}
