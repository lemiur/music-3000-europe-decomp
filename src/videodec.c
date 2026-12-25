// videodec.c -- decodes a movie's pictures: Sony's MPEG library with its callbacks, fed from vibuf.c, output to vobuf.c
// 
// The decoder's state is 0 while it decodes, 1 when it is told to stop, 2 when all of the file is in, and 3 when it is done.

#include "common.h"

static int cpy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);

/*
================
videoDecCreate

Sets the decoder up
================
*/
int videoDecCreate(VideoDec *vd, u_char *mpegWork, int mpegWorkSize, u_long128 *data, u_long128 *tag, int tagSize,
        TimeStamp *pts, int n_pts)
{
    sceMpegCreate(&vd->mpeg, mpegWork, mpegWorkSize);

    sceMpegAddCallback(&vd->mpeg, sceMpegCbError, mpegError, NULL);

    sceMpegAddCallback(&vd->mpeg, sceMpegCbNodata, mpegNodata, NULL);

    sceMpegAddCallback(&vd->mpeg, sceMpegCbStopDMA, mpegStopDMA, NULL);

    sceMpegAddCallback(&vd->mpeg, sceMpegCbRestartDMA, mpegRestartDMA, NULL);

    sceMpegAddCallback(&vd->mpeg, sceMpegCbTimeStamp, mpegTS, NULL);

    videoDecReset(vd);

    viBufCreate(&vd->vibuf, data, tag, tagSize, pts, n_pts);

    return 1;
}

/*
================
videoDecSetDecodeMode

Sets how many of the I, P and B pictures are decoded
================
*/
void videoDecSetDecodeMode(VideoDec *vd, int ni, int np, int nb)
{
    sceMpegSetDecodeMode(&vd->mpeg, ni, np, nb);
}

/*
================
videoDecSetStream

Sets the callback for a stream of the file, such as the sound
================
*/
int videoDecSetStream(VideoDec *vd, int strType, int ch, sceMpegCallback cb, void *data)
{
    sceMpegAddStrCallback(&vd->mpeg, strType, ch, cb, data);
    return 1;
}

/*
================
videoDecBeginPut

Stores the two areas where the next video data goes
================
*/
void videoDecBeginPut(VideoDec *vd, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    viBufBeginPut(&vd->vibuf, ptr0, len0, ptr1, len1);
}

/*
================
videoDecEndPut

Adds the size bytes that were just stored
================
*/
void videoDecEndPut(VideoDec *vd, int size)
{
    viBufEndPut(&vd->vibuf, size);
}

/*
================
videoDecReset
================
*/
void videoDecReset(VideoDec *vd)
{
    vd->state = 0;
}

/*
================
videoDecDelete

Frees what videoDecCreate got
================
*/
int videoDecDelete(VideoDec *vd)
{
    viBufDelete(&vd->vibuf);
    sceMpegDelete(&vd->mpeg);

    return 1;
}

/*
================
videoDecAbort

Tells the decoder to stop
================
*/
void videoDecAbort(VideoDec *vd)
{
    vd->state = 1;
}

/*
================
videoDecGetState
================
*/
u_int videoDecGetState(VideoDec *vd)
{
    return vd->state;
}

/*
================
videoDecSetState

Sets the state and returns the one before
================
*/
u_int videoDecSetState(VideoDec *vd, u_int state)
{
    u_int old = vd->state;

    vd->state = state;

    return old;
}

/*
================
videoDecPutTs

Notes the time stamps of the len bytes at start. Returns 0 when there is no room, else 1
================
*/
int videoDecPutTs(VideoDec *vd, long pts_val, long dts_val, u_char *start, int len)
{
    TimeStamp ts;

    ts.pts = pts_val;
    ts.dts = dts_val;
    ts.pos = start - (u_char *) vd->vibuf.data;
    ts.len = len;
    return viBufPutTs(&videoDec.vibuf, &ts);
}

/*
================
videoDecInputCount

Returns the number of bytes that wait to be decoded
================
*/
int videoDecInputCount(VideoDec *vd)
{
    return viBufCount(&vd->vibuf);
}

/*
================
videoDecInputSpaceCount

Returns the number of bytes that are free
================
*/
int videoDecInputSpaceCount(VideoDec *vd)
{
    u_char *ptr0;
    u_char *ptr1;
    int len0;
    int len1;

    videoDecBeginPut(vd, &ptr0, &len0, &ptr1, &len1);

    return len0 + len1;
}

/*
================
videoDecFlush

Adds the code that ends the video data. Returns 0 when it has no room yet, else 1
================
*/
int videoDecFlush(VideoDec *vd)
{
    u_char *pd0;
    u_char *pd1;
    u_char *pd0Unc;
    u_char *pd1Unc;
    u_char seq_end_code[4] = { 0, 0, 1, 0xB7 };
    int d0;
    int d1;
    int len;

    videoDecBeginPut(vd, &pd0, &d0, &pd1, &d1);

    if (d0 + d1 < 4) {
        return 0;
    }

    pd0Unc = UncAddr(pd0);
    pd1Unc = UncAddr(pd1);

    len = cpy2area(pd0Unc, d0, pd1Unc, d1, seq_end_code, sizeof(seq_end_code), NULL, 0);

    videoDecEndPut(&videoDec, len);

    viBufFlush(&vd->vibuf);

    if (vd->state == 0) {
        vd->state = 2;
    }

    return 1;
}

/*
================
videoDecIsFlushed

Tells whether everything was decoded and taken
================
*/
int videoDecIsFlushed(VideoDec *vd)
{
    return videoDecInputCount(vd) == 0 && sceMpegIsRefBuffEmpty(&vd->mpeg);
}

/*
================
videoDecMain

The decoder's thread: decodes the pictures and waits until all are shown
================
*/
void videoDecMain(VideoDec *vd)
{
    viBufReset(&vd->vibuf);

    voBufReset(&voBuf);

    decBs0(vd);

    while (voBuf.count) {
    }

    videoDecSetState(vd, 3);
}

/*
================
decBs0

Decodes pictures until the end. Returns -1 when it was told to stop, else 1
================
*/
int decBs0(VideoDec *vd)
{
    VoData *voData;
    sceIpuRGB32 *rgb32;
    int ret;
    int status = 1;
    sceMpeg *mp = &vd->mpeg;

    while (!sceMpegIsEnd(&vd->mpeg)) {
        if (videoDecGetState(vd) == 1) {
            status = -1;
            break;
        }
        while ((voData = voBufGetData(&voBuf)) == NULL) {
            switchThread();
        }
        rgb32 = (sceIpuRGB32 *) voData;

        ret = sceMpegGetPicture(mp, rgb32, 1200);

        if (ret < 0) {
            ErrMessage("sceMpegGetPicture() decode error");
        }

        // the first picture has the size: make the tags that send each frame to the graphics chip
        if (mp->frameCount == 0) {
            int i;
            int image_w;
            int image_h;

            image_w = mp->width;
            image_h = mp->height;

            for (i = 0; i < voBuf.size; i++) {
                setImageTag(voBuf.tag[i].v[0], voBuf.data + i, 0, image_w, image_h);

                setImageTag(voBuf.tag[i].v[1], voBuf.data + i, 1, image_w, image_h);
            }
        }

        voBufIncCount(&voBuf);

        switchThread();
    }
    sceMpegReset(mp);

    return status;
}

/*
================
mpegError

Called when the library finds an error
================
*/
int mpegError(sceMpeg *mp, sceMpegCbDataError *cberror, void *anyData)
{
    scePrintf("%s\n", cberror->errMessage);
    return 1;
}

/*
================
mpegNodata

Called when the library needs more data
================
*/
int mpegNodata(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    switchThread();
    viBufAddDMA(&videoDec.vibuf);
    return 1;
}

/*
================
mpegStopDMA

Called when the library wants the input to stop
================
*/
int mpegStopDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    viBufStopDMA(&videoDec.vibuf);
    return 1;
}

/*
================
mpegRestartDMA

Called when the library wants the input to go on
================
*/
int mpegRestartDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    viBufRestartDMA(&videoDec.vibuf);
    return 1;
}

/*
================
mpegTS

Called when the library wants the time stamps of a picture
================
*/
int mpegTS(sceMpeg *mp, sceMpegCbDataTimeStamp *cbts, void *anyData)
{
    TimeStamp ts;

    viBufGetTs(&videoDec.vibuf, &ts);
    cbts->pts = ts.pts;
    cbts->dts = ts.dts;
    return 1;
}

/*
================
cpy2area

Copies the areas ps0 and ps1 one after the other into the areas pd0 and pd1. Returns the number of bytes, or 0 when they
don't have room for all
================
*/
static int cpy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        return 0;
    }

    if (s0 >= d0) {
        memcpy(pd0, ps0, d0);
        memcpy(pd1, ps0 + d0, s0 - d0);
        memcpy(pd1 + s0 - d0, ps1, s1);
    } else if (s1 >= d0 - s0) {
        memcpy(pd0, ps0, s0);
        memcpy(pd0 + s0, ps1, d0 - s0);
        memcpy(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
    } else {
        memcpy(pd0, ps0, s0);
        memcpy(pd0 + s0, ps1, s1);
    }
    return s0 + s1;
}
