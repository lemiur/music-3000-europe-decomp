// game.h -- what is particular to this game, for the C tools. tools/stabs.py has the same for the Python scripts: change both.
// Its name and its executable stand in config/game.json.

#ifndef HH_GAME_H
#define HH_GAME_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_OLDER "the older build"    // what the comments at the places of config/older-tests.csv would call it. There is none

// The alignment of a type that has one of its own, or 0. No record says so: tools/extract.py (ALIGNED) has the evidence.
static __attribute__((unused)) int game_alignment(const char *type)
{
    return !strcmp(type, "sceVu0IVECTOR") || !strcmp(type, "sceVu0FVECTOR") || !strcmp(type, "sceVu0FMATRIX") ? 16 : 0;
}

// The header that a file includes in place of common.h because of a type in its debug info, or NULL
static __attribute__((unused)) const char *game_header(const char *file, const char *type)
{
    (void) file;
    (void) type;
    return NULL;
}

// The header that a file includes besides common.h, for a name that is global in one file and static in others: OWN_HEADER of tools/extract.py. Or NULL
static __attribute__((unused)) const char *game_include(const char *file)
{
    (void) file;
    return NULL;
}

// A variable that one file defines as raw memory and others use as a structure: the type those others give it, or NULL
static __attribute__((unused)) const char *game_view(const char *file, const char *variable)
{
    (void) file;
    (void) variable;
    return NULL;
}

// The type that a `void *` of the game points to in this function, or NULL
static __attribute__((unused)) const char *game_pointee(const char *file, const char *function, const char *expression)
{
    (void) file;
    (void) function;
    (void) expression;
    return NULL;
}

// Expressions for which include/library.h has a macro of ours: {what a draft would say, the macro}, the longest first
static __attribute__((unused)) const char *const game_phrase[][2] = {
    {NULL, NULL}
};

// Where a source file of the debug records stands under src/, or NULL when it isn't the studio's own. All were compiled in C:\\ps2dev\\Music4\\ee.
static __attribute__((unused)) const char *game_source(const char *folder, const char *src)
{
    return !strcmp(folder, "C:\\ps2dev\\Music4\\ee/") ? src : NULL;
}

// The same, but a file that isn't the studio's keeps the name it has in the records
static __attribute__((unused)) const char *file_name(const char *folder, const char *src)
{
    const char *own = game_source(folder, src);
    return own ? own : src;
}

#endif
