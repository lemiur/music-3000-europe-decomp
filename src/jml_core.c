// jml_core.c -- the base of the model library JML: its memory functions, and offsets into pointers

#include "common.h"

MallocFunc LMalloc = malloc;
FreeFunc LFree = free;

/*
================
JML_ReduceByOffset

Takes an offset off a pointer kept as a number, unless that is 0
================
*/
void JML_ReduceByOffset(unsigned int *pPointer, int nOffset)
{
    int nValue = *pPointer;

    if (nValue == 0) {
        return;
    }
    nValue -= nOffset;
    *pPointer = nValue;
}

/*
================
JML_UseMalloc

Sets the function that JML gets memory with; NULL is malloc
================
*/
void JML_UseMalloc(MallocFunc pFunc)
{
    LMalloc = !pFunc ? malloc : pFunc;
}

/*
================
JML_UseFree

Sets the function that JML frees memory with; NULL is free
================
*/
void JML_UseFree(FreeFunc pFunc)
{
    LFree = !pFunc ? free : pFunc;
}

/*
================
JML_NullFree

Frees nothing: for memory that isn't JML's own
================
*/
void JML_NullFree(void *pArg)
{
    return;
}
