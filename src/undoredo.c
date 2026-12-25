// undoredo.c -- undo and redo: one step in each direction
//
// An action leaves items in undo_buffer. Each has two functions and six numbers for them. Undo calls the function that
// takes the action back, and that adds the items for the way forward again: they become the redo buffer.
// The type of an item is 1 for something added, whose destruct_action takes it back, and 2 for something removed or
// changed, whose construct_action does. use_action and unuse_action count what the item needs, so that it isn't deleted

#include "common.h"

UNDO_REDO_ITEM *undo_buffer = NULL;
UNDO_REDO_ITEM *redo_buffer = NULL;
UNDO_REDO_ITEM *last_undo_item = NULL;
int last_undo_action = 0;

/*
================
undoredo_add_item

Adds an item to the undo buffer. Returns 0, or -1 without memory
================
*/
int undoredo_add_item(int action_type, int a, int b, int c, int d, int e, int f, int (*construct_action)(),
        int (*destruct_action)(), int (*use_action)(), int (*unuse_action)())
{
    UNDO_REDO_ITEM *prev_item = NULL;

    if (!undo_buffer) {
        undo_buffer = memalign(64, sizeof(UNDO_REDO_ITEM));
        if (!undo_buffer) {
            scePrintf("out of memory in %s line %d\n", "undoredo.c", 37);
            return -1;
        }
        last_undo_item = undo_buffer;
    } else {
        last_undo_item->next_item = memalign(64, sizeof(UNDO_REDO_ITEM));
        if (!last_undo_item->next_item) {
            scePrintf("out of memory in %s line %d\n", "undoredo.c", 46);
            return -1;
        }
        prev_item = last_undo_item;
        last_undo_item = last_undo_item->next_item;
    }

    last_undo_item->action_type = action_type;
    last_undo_item->a = a;
    last_undo_item->b = b;
    last_undo_item->c = c;
    last_undo_item->d = d;
    last_undo_item->e = e;
    last_undo_item->f = f;
    last_undo_item->construct_action = construct_action;
    last_undo_item->destruct_action = destruct_action;
    last_undo_item->use_action = use_action;
    last_undo_item->unuse_action = unuse_action;
    last_undo_item->prev_item = prev_item;
    last_undo_item->next_item = NULL;

    if (last_undo_item->use_action) {
        last_undo_item->use_action(a, b, c, d, e, f);
    }

    return 0;
}

/*
================
release_buffer_items

The items don't need their things any more
================
*/
void release_buffer_items(UNDO_REDO_ITEM *buffer)
{
    UNDO_REDO_ITEM *undo_item = buffer;

    if (undo_item) {
        do {
            if (undo_item->unuse_action) {
                undo_item->unuse_action(undo_item->a, undo_item->b, undo_item->c, undo_item->d, undo_item->e,
                        undo_item->f);
            }
            undo_item = undo_item->next_item;
        } while (undo_item);
    }
}

/*
================
free_undo_buffer
================
*/
void free_undo_buffer(UNDO_REDO_ITEM *buffer)
{
    UNDO_REDO_ITEM *undo_item = buffer;
    UNDO_REDO_ITEM *undo_item_remove;

    if (undo_item) {
        do {
            undo_item_remove = undo_item;
            undo_item = undo_item->next_item;

            free(undo_item_remove);
        } while (undo_item);
    }
}

/*
================
undo_action

Takes back the last action. The items that are added meanwhile become the redo buffer
================
*/
void undo_action(void)
{
    UNDO_REDO_ITEM *undo_item = undo_buffer;
    UNDO_REDO_ITEM *current_undo = undo_buffer;

    undo_buffer = NULL;

    if (undo_item) {
        do {
            switch (undo_item->action_type) {
            case 1:
                if (undo_item->destruct_action) {
                    undo_item->destruct_action(undo_item->a, undo_item->b, undo_item->c, undo_item->d, undo_item->e,
                            undo_item->f);
                }
                break;
            case 2:
                if (undo_item->construct_action) {
                    undo_item->construct_action(undo_item->a, undo_item->b, undo_item->c, undo_item->d, undo_item->e,
                            undo_item->f);
                }
                break;
            }

            undo_item = undo_item->next_item;
        } while (undo_item);

        if (redo_buffer) {
            release_buffer_items(redo_buffer);
            free_undo_buffer(redo_buffer);
            redo_buffer = NULL;
        }

        release_buffer_items(current_undo);
        free_undo_buffer(current_undo);

        redo_buffer = undo_buffer;
        undo_buffer = NULL;
    }
}

/*
================
redo_action

Does the action again. The items that are added meanwhile stay in the undo buffer
================
*/
void redo_action(void)
{
    UNDO_REDO_ITEM *undo_item;

    undo_item = redo_buffer;

    if (undo_item) {
        do {
            switch (undo_item->action_type) {
            case 1:
                if (undo_item->destruct_action) {
                    undo_item->destruct_action(undo_item->a, undo_item->b, undo_item->c, undo_item->d, undo_item->e,
                            undo_item->f);
                }
                break;
            case 2:
                if (undo_item->construct_action) {
                    undo_item->construct_action(undo_item->a, undo_item->b, undo_item->c, undo_item->d, undo_item->e,
                            undo_item->f);
                }
                break;
            }

            undo_item = undo_item->next_item;
        } while (undo_item);

        release_buffer_items(redo_buffer);
        free_undo_buffer(redo_buffer);
        redo_buffer = NULL;
    }
}

int unused_env_keep = -1;

/*
================
reset_undo_buffer

Forgets both buffers when a new action begins, and deletes the notes and envelopes that nothing uses now.
sp1 marks the ones in use
================
*/
void reset_undo_buffer(void)
{
    int i;
    int x;

    release_buffer_items(undo_buffer);
    release_buffer_items(redo_buffer);

    free_undo_buffer(undo_buffer);
    free_undo_buffer(redo_buffer);

    undo_buffer = NULL;
    redo_buffer = NULL;

    last_undo_action = 0;

    if (notes_check_for_unused) {
        notes_check_for_unused = 0;

        for (i = 0; i < 4096; i++) {
            if (note_ptr[i]) {
                note_ptr[i]->sp1 = 0;
            }
        }
        for (i = 0; i < 2048; i++) {
            if (riff_ptr[i]) {
                for (x = 0; x < riff_ptr[i]->nr_notes; x++) {
                    note_ptr[riff_ptr[i]->notes[x].note_nr]->sp1 = 1;
                }
            }
        }

        if (work_riff) {
            for (x = 0; x < work_riff->nr_notes; x++) {
                note_ptr[work_riff->notes[x].note_nr]->sp1 = 1;
            }
        }

        for (i = 0; i < 4096; i++) {
            if (note_ptr[i]) {
                if (note_ptr[i]->sp1 == 0) {
                    scePrintf("DELETED NOTE %d in %s %d\n", i, "undoredo.c", 262);
                    DeleteNote(i);
                }
            }
        }
    }

    if (envelope_check_for_unused) {
        envelope_check_for_unused = 0;
        for (i = 0; i < 1600; i++) {
            if (envelope_ptr[i]) {
                envelope_ptr[i]->sp1 = 0;
            }
        }

        for (i = 0; i < 500; i++) {
            if (instrument_ptr[i]) {
                envelope_ptr[instrument_ptr[i]->volume_envelope]->sp1 = 1;
                envelope_ptr[instrument_ptr[i]->pan_envelope]->sp1 = 1;
                envelope_ptr[instrument_ptr[i]->pitch_envelope]->sp1 = 1;
            }
        }

        if (envelope_ptr[default_volume_envelope]) {
            envelope_ptr[default_volume_envelope]->sp1 = 1;
        }
        if (envelope_ptr[default_pitch_envelope]) {
            envelope_ptr[default_pitch_envelope]->sp1 = 1;
        }
        if (envelope_ptr[default_pan_envelope]) {
            envelope_ptr[default_pan_envelope]->sp1 = 1;
        }
        if (envelope_ptr[track_env[1]]) {
            envelope_ptr[track_env[1]]->sp1 = 1;
        }
        if (envelope_ptr[track_env[2]]) {
            envelope_ptr[track_env[2]]->sp1 = 1;
        }
        if (envelope_ptr[track_env[3]]) {
            envelope_ptr[track_env[3]]->sp1 = 1;
        }
        if (envelope_ptr[track_env[4]]) {
            envelope_ptr[track_env[4]]->sp1 = 1;
        }
        if (envelope_ptr[track_env[5]]) {
            envelope_ptr[track_env[5]]->sp1 = 1;
        }
        if (envelope_ptr[track_env[6]]) {
            envelope_ptr[track_env[6]]->sp1 = 1;
        }
        if (unused_env_keep != -1) {
            if (envelope_ptr[unused_env_keep]) {
                envelope_ptr[unused_env_keep]->sp1 = 1;
            }
        }
        for (i = 0; i < 1600; i++) {
            if (envelope_ptr[i]) {
                if (envelope_ptr[i]->sp1 == 0) {
                    delete_envelope(i);
                }
            }
        }
    }
}

/*
================
Undo_Redo

The undo button: undoes, and the next time redoes. last_undo_action is 1 after undo and 2 after redo
================
*/
void Undo_Redo(void)
{
    switch (last_undo_action) {
    case 0:
        if (undo_buffer) {
            undo_action();
            last_undo_action = 1;
        }
        break;
    case 1:
        if (redo_buffer) {
            redo_action();
            last_undo_action = 2;
        }
        break;
    case 2:
        if (undo_buffer) {
            undo_action();
            last_undo_action = 1;
        }
        break;
    }
}

/*
================
initialise_undoredo
================
*/
void initialise_undoredo(void)
{
    undo_buffer = NULL;
    redo_buffer = NULL;
    last_undo_item = NULL;
    last_undo_action = 0;
}
