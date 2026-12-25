// audiodec.c -- the movie's sound: from a ring buffer here to one in the IOP's memory, which the sound hardware plays
// 
// Data goes to the IOP in units of 1024 bytes. The state is 0 while the 40-byte header comes in, 1 while the IOP's buffer
// is filled for the first time, 2 while it plays and 3 while it is paused.
// sceSdRemote runs a function of the IOP's sound library: 0x80E0 starts or stops playing a buffer, 0x8100 asks for the
// position in it, 0x80D0 copies to the sound memory, 0x8010 sets a register. The registers 0xF80 and 0x1080 are the left
// and right volume of that sound, 0x980 and 0xA80 the master volume of the two sound cores.

#include "common.h"

static char _0_buf[2048];    // silence

/*
================
changeMasterVolume

Sets the master volume, left and right, of both sound cores
================
*/
static void changeMasterVolume(u_int val)
{
    int i;

    for (i = 0; i < 2; i++) {
        sceSdRemote(1, 0x8010, i | 0x980, val);
        sceSdRemote(1, 0x8010, i | 0xA80, val);
    }
}

/*
================
changeInputVolume

Sets the volume of the movie's sound, left and right
================
*/
static void changeInputVolume(u_int val)
{
    sceSdRemote(1, 0x8010, 0xF80, val);
    sceSdRemote(1, 0x8010, 0x1080, val);
}

/*
================
iopGetArea

Finds the free part of the IOP's buffer, up to 1024 bytes before pos, where the sound hardware reads. It is in two areas
when it goes past the end of the buffer
================
*/
static void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos)
{
    int len = (pos + ad->iopBuffSize - ad->iopLastPos - 1024) % ad->iopBuffSize;

    len = len / 1024 * 1024;

    if (ad->iopBuffSize - ad->iopLastPos >= len) {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = len;
        *pd1 = 0;
        *d1 = 0;
    } else {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = ad->iopBuffSize - ad->iopLastPos;
        *pd1 = ad->iopBuff;
        *d1 = len - (ad->iopBuffSize - ad->iopLastPos);
    }
}

/*
================
sendToIOP

Copies size bytes to the address dst in the IOP's memory and waits for the end. Returns the number of bytes
================
*/
static int sendToIOP(int dst, u_char *src, int size)
{
    sceSifDmaData transData;
    int did;

    if (size <= 0) {
        return 0;
    }

    transData.data = (unsigned int) src;
    transData.addr = dst;
    transData.size = size;
    transData.mode = 0;
    FlushCache(0);

    did = sceSifSetDma(&transData, 1);

    while (sceSifDmaStat(did) >= 0) {
    }

    return size;
}

/*
================
sendToIOP2area

Copies the areas ps0 and ps1 one after the other into the areas pd0 and pd1. What doesn't fit is left out at the end.
Returns the number of bytes copied
================
*/
static int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        int diff = s0 + s1 - (d0 + d1);

        if (diff >= s1) {
            s0 -= diff - s1;
            s1 = 0;
        } else {
            s1 -= diff;
        }
    }

    if (s0 >= d0) {
        sendToIOP(pd0, ps0, d0);
        sendToIOP(pd1, ps0 + d0, s0 - d0);
        sendToIOP(pd1 + s0 - d0, ps1, s1);
    } else if (s1 >= d0 - s0) {
        sendToIOP(pd0, ps0, s0);
        sendToIOP(pd0 + s0, ps1, d0 - s0);
        sendToIOP(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
    } else {
        sendToIOP(pd0, ps0, s0);
        sendToIOP(pd0 + s0, ps1, s1);
    }
    return s0 + s1;
}

/*
================
audioDecCreate

Sets the sound up, with the buffer buff and one of iopBuffSize bytes on the IOP. Returns 0 when the IOP has no memory
left, else 1
================
*/
int audioDecCreate(AudioDec *ad, u_char *buff, int buffSize, int iopBuffSize)
{
    ad->state = 0;
    ad->hdrCount = 0;
    ad->data = buff;
    ad->put = 0;
    ad->count = 0;
    ad->size = buffSize;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;

    ad->iopBuffSize = iopBuffSize;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;

    ad->iopBuff = (int) sceSifAllocIopHeap(iopBuffSize);
    if (ad->iopBuff < 0) {
        printf("Cannot allocate IOP memory\n");
        return 0;
    }

    ad->iopZero = (int) sceSifAllocIopHeap(2048);
    if (ad->iopZero < 0) {
        printf("Cannot allocate IOP memory\n");
        return 0;
    }

    memset(_0_buf, 0, sizeof(_0_buf));
    sendToIOP(ad->iopZero, _0_buf, 2048);

    changeMasterVolume(0x3FFF);

    return 1;
}

/*
================
audioDecDelete

Frees the IOP's buffers
================
*/
int audioDecDelete(AudioDec *ad)
{
    sceSifFreeIopHeap((void *) ad->iopBuff);
    sceSifFreeIopHeap((void *) ad->iopZero);

    changeMasterVolume(0);

    return 1;
}

/*
================
audioDecPause

Stops the sound and notes where it was
================
*/
void audioDecPause(AudioDec *ad)
{
    int ret;

    ad->state = 3;

    changeInputVolume(0);

    ret = sceSdRemote(1, 0x80E0, 0, 2, 0, 0) & 0xFFFFFF;

    ad->iopPausePos = ret - ad->iopBuff;

    sceSdRemote(1, 0x80D0, 0, 0, ad->iopZero, 0x4000, 2048);
}

/*
================
audioDecResume

Plays the IOP's buffer over and over, from where the sound was stopped
================
*/
void audioDecResume(AudioDec *ad)
{
    changeInputVolume(0x7FFF);

    sceSdRemote(1, 0x80E0, 0, 0x13, ad->iopBuff, ad->iopBuffSize / 1024 * 1024, ad->iopBuff + ad->iopPausePos);

    ad->state = 2;
}

/*
================
audioDecStart

Plays the IOP's buffer from its start
================
*/
void audioDecStart(AudioDec *ad)
{
    audioDecResume(ad);
}

/*
================
audioDecReset

Stops the sound and empties the buffers
================
*/
void audioDecReset(AudioDec *ad)
{
    audioDecPause(ad);

    ad->state = 0;
    ad->hdrCount = 0;
    ad->put = 0;
    ad->count = 0;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;
}

/*
================
audioDecBeginPut

Stores the two areas where the next data goes: the rest of the header and the start of the buffer while the header isn't
complete, else the free part of the buffer
================
*/
void audioDecBeginPut(AudioDec *ad, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    int len;

    if (ad->state == 0) {
        *ptr0 = (u_char *) &ad->sshd + ad->hdrCount;
        *len0 = sizeof(ad->sshd) + sizeof(ad->ssbd) - ad->hdrCount;
        *ptr1 = ad->data;
        *len1 = ad->size;
        return;
    }
    len = ad->size - ad->count;

    if (ad->size - ad->put >= len) {
        *ptr0 = ad->data + ad->put;
        *len0 = len;
        *ptr1 = NULL;
        *len1 = 0;
    } else {
        *ptr0 = ad->data + ad->put;
        *len0 = ad->size - ad->put;
        *ptr1 = ad->data;
        *len1 = len - (ad->size - ad->put);
    }
}

/*
================
audioDecEndPut

Adds the size bytes that were just stored where audioDecBeginPut said
================
*/
void audioDecEndPut(AudioDec *ad, int size)
{
    if (ad->state == 0) {
        int hdr_add = MIN(sizeof(ad->sshd) + sizeof(ad->ssbd) - ad->hdrCount, size);
        ad->hdrCount += hdr_add;

        if (ad->hdrCount >= sizeof(ad->sshd) + sizeof(ad->ssbd)) {
            ad->state = 1;
        }

        size -= hdr_add;
    }
    ad->put = (ad->put + size) % ad->size;
    ad->count += size;
    ad->totalBytes += size;
}

/*
================
audioDecIsPreset

Tells whether the IOP's buffer was filled once
================
*/
int audioDecIsPreset(AudioDec *ad)
{
    return ad->totalBytesSent >= ad->iopBuffSize;
}

/*
================
audioDecSendToIOP

Fills the IOP's buffer up from ours, once 1024 bytes are there and have room. Returns the number of bytes
================
*/
int audioDecSendToIOP(AudioDec *ad)
{
    int pd0;
    int pd1;
    int d0;
    int d1;
    u_char *ps0;
    u_char *ps1;
    int s0;
    int s1;
    int count_sent;
    int countAdj;
    int pos;

    count_sent = 0;

    pos = 0;

    switch (ad->state) {
    case 0:
        return 0;
        break;
    case 1:
        pd0 = ad->iopBuff + ad->totalBytesSent % ad->iopBuffSize;
        d0 = ad->iopBuffSize - ad->totalBytesSent;
        pd1 = 0;
        d1 = 0;
        break;
    case 2:
        pos = (sceSdRemote(1, 0x8100, 0) & 0xFFFFFF) - ad->iopBuff;

        iopGetArea(&pd0, &d0, &pd1, &d1, ad, pos);
        break;
    case 3:
        return 0;
        break;
    }
    ps0 = &ad->data[(ad->put - ad->count + ad->size) % ad->size];
    ps1 = ad->data;

    countAdj = ad->count / 1024 * 1024;

    s0 = MIN(countAdj, &ad->data[ad->size] - ps0);
    s1 = countAdj - s0;

    if (d0 + d1 >= 1024 && s0 + s1 >= 1024) {
        count_sent = sendToIOP2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);
    }

    ad->count -= count_sent;

    ad->totalBytesSent += count_sent;
    ad->iopLastPos = (ad->iopLastPos + count_sent) % ad->iopBuffSize;

    return count_sent;
}
