// vu1man.c -- the program memory of vector unit 1: finds a place for each program and loads it

#include "common.h"

int g_nCurrentBase = 32;
int g_nAllocs[16][2];
QWdata nMpgCode[2];

/*
================
VU1_Init

Clears the memory and the list of what is in it
================
*/
void VU1_Init(void)
{
    g_nCurrentBase = 32;
    memset(g_nAllocs, 0, sizeof(g_nAllocs));
    memset((void *) 0x11008000, 0, 0x4000);

    sceDevVu1PutDBit(1);
}

/*
================
VU1_AddCode

Loads program nId behind the others. nMpgCode puts two jumps at the start of the memory, by which it is called
================
*/
void VU1_AddCode(u_int *pBegin, int nId)
{
    int i;
    int nVuSize;
    sceDmaChan *pDmaVIF1;
    static int bDone = 0;

    if (bDone == 0) {
        VU1_Init();
        bDone = 1;
    }

    if (nId >= 16) {
        return;
    }

    nMpgCode[0].ui32[0] = 0;
    nMpgCode[0].ui32[1] = (nId << 1) | 0x4A010000;

    nMpgCode[0].ui32[2] = (g_nCurrentBase - ((nId << 1) + 1)) | 0x40000000;
    nMpgCode[0].ui32[3] = 767;

    nMpgCode[1].ui32[0] = 0;
    nMpgCode[1].ui32[1] = ((nId << 1) + 1) | 0x4A010000;

    nMpgCode[1].ui32[2] = 0x8000033C;
    nMpgCode[1].ui32[3] = 767;

    FlushCache(0);
    SYNC_PATH("vu1man.c", 78);
    *(volatile u_long128 *) 0x10005000 = nMpgCode[0].ul128;
    *(volatile u_long128 *) 0x10005000 = nMpgCode[1].ul128;
    SYNC_PATH("vu1man.c", 81);

    for (i = nVuSize = 0; 1; i++) {
        int nMpgSize;

        nMpgSize = (pBegin[i * 514 + 3] >> 16) & 0xFF;

        if (nMpgSize) {
            nVuSize += nMpgSize;
            break;
        } else {
            nVuSize += 256;
        }
    }
    g_nAllocs[nId][0] = g_nCurrentBase;
    g_nAllocs[nId][1] = nVuSize;

    for (i = 0; i < 16; i++) {
        if (i == nId || g_nAllocs[i][0] == 0) {
            continue;
        }
        if (g_nAllocs[i][0] > g_nAllocs[nId][0]) {
            if (g_nAllocs[i][0] < g_nAllocs[nId][0] + g_nAllocs[nId][1]) {
                break;
            }
            continue;
        }
        if (g_nAllocs[i][0] < g_nAllocs[nId][0]) {
            if (g_nAllocs[i][0] + g_nAllocs[i][1] > g_nAllocs[nId][0]) {
                break;
            }
        }
    }
    if (i != 16) {
        scePrintf("MPG: Overlap\n");
        g_nAllocs[nId][0] = g_nAllocs[nId][1] = 0;
    } else {
        for (i = 0; 1; i++) {
            *(u_short *) &pBegin[i * 514 + 3] += g_nAllocs[nId][0];

            if ((nVuSize -= 256) < 0) {
                break;
            }
        }
        g_nCurrentBase += g_nAllocs[nId][1];

        pDmaVIF1 = sceDmaGetChan(1);
        pDmaVIF1->chcr.TTE = 1;

        FlushCache(0);
        sceDmaSend(pDmaVIF1, pBegin);
        sceDmaSync(pDmaVIF1, 0, 0);
    }
}
