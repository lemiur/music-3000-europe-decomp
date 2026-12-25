// note.c -- the notes. Equal notes share one entry of note_ptr; the riffs have numbers into it, and 0 is none

#include "common.h"

NOTE default_note;
NOTE *note_ptr[4096];
int notes_check_for_unused;

/*
================
get_free_note_nr

The first free number, or -1
================
*/
int get_free_note_nr(void)
{
    int i;

    for (i = 1; i < 4096; i++) {
        if (!note_ptr[i]) {
            return i;
        }
    }
    return -1;
}

/*
================
DeleteNote
================
*/
void DeleteNote(int note_nr)
{
    NMF_free(note_ptr[note_nr]);

    note_ptr[note_nr] = NULL;
}

/*
================
UnUseNote

Only remembers that a note may be unused: reset_undo_buffer looks for them
================
*/
void UnUseNote(int note_nr)
{
    notes_check_for_unused = 1;
}

/*
================
NoteClearAll

Frees them all
================
*/
void NoteClearAll(void)
{
    int i;

    for (i = 4095; i >= 0; i--) {
        if (note_ptr[i]) {
            NMF_free(note_ptr[i]);
            note_ptr[i] = NULL;
        }
    }
}

/*
================
UseNote

Counts one more user
================
*/
void UseNote(int note_nr)
{
    note_ptr[note_nr]->instance++;
}

/*
================
NewNote

Returns the number of an equal note if there is one, else adds this one. -1: no room
================
*/
int NewNote(NOTE *note)
{
    int note_nr;
    int i;

    for (i = 0; i < 4096; i++) {
        if (note_ptr[i]) {
            int temp = note->instance;    // the count of users doesn't belong to the comparison

            note->instance = note_ptr[i]->instance;

            if (!memcmp(note_ptr[i], note, sizeof(NOTE))) {
                note->instance = temp;
                return i;
            }
            note->instance = temp;
        }
    }

    note_nr = get_free_note_nr();
    if (note_nr == -1) {
        return note_nr;
    }

    note_ptr[note_nr] = NMF_alloc(sizeof(NOTE), 1, &note_ptr[note_nr]);
    if (!note_ptr[note_nr]) {
        return -1;
    }
    memcpy(note_ptr[note_nr], note, sizeof(*note_ptr[note_nr]));

    note_ptr[note_nr]->instance = 0;

    use_instrument(note_ptr[note_nr]->instrument);

    return note_nr;
}

/*
================
ChangeNoteProperties

Exchanges a note for a changed one. Returns the new number
================
*/
int ChangeNoteProperties(NOTE *note, int note_nr)
{
    int new_note_nr;

    new_note_nr = NewNote(note);
    UseNote(new_note_nr);
    UnUseNote(note_nr);
    return new_note_nr;
}

/*
================
UseNoteAsDefault

The next notes are drawn like this one
================
*/
void UseNoteAsDefault(int note_nr)
{
    memcpy(&default_note, note_ptr[note_nr], sizeof(default_note));
    current_instrument_nr = default_note.instrument;
}

/*
================
SetNoteToDefault

A plain default note. Only the instrument stays
================
*/
void SetNoteToDefault(void)
{
    int instrument = default_note.instrument;

    memset(&default_note, 0, sizeof(default_note));

    default_note.instrument = instrument;
    default_note.pitch_bend = 255;
    default_note.volume = 22936;
    default_note.length = 1;
}

/*
================
InitNote

No notes yet
================
*/
void InitNote(void)
{
    int i;

    for (i = 0; i < 4096; i++) {
        note_ptr[i] = NULL;
    }
    SetNoteToDefault();

    notes_check_for_unused = 0;
}

/*
================
ChangeNoteInstrument

Moves all notes of one instrument to another
================
*/
void ChangeNoteInstrument(int nPrevInst, int nNewInst)
{
    int i;

    for (i = 0; i < 4096; i++) {
        if (note_ptr[i]) {
            if (note_ptr[i]->instrument == nPrevInst) {
                note_ptr[i]->instrument = nNewInst;
            }
        }
    }
    if (default_note.instrument == nPrevInst) {
        default_note.instrument = nNewInst;
    }
}
