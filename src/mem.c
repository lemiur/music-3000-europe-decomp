// mem.c -- the count of allocated memory. Nothing is left of it but the variable

#include "common.h"

static int totalAllocated = 0;

/*
================
M3Init

Empty in the release
================
*/
void M3Init(void)
{
}

/*
================
GetMemAllocated

Bytes allocated: always 0, nothing changes the count
================
*/
int GetMemAllocated(void)
{
    return totalAllocated;
}
