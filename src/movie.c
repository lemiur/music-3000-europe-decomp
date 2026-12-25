// movie.c -- plays a film (.pss) from the disc on the whole screen, after the example of Sony's MPEG library

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define D_CTRL     ((volatile u_int *) 0x1000E000)
#define D_STAT     ((volatile u_int *) 0x1000E010)

static int readMpeg(VideoDec *vd, ReadBuf *rb, StrFile *file);
static int isAudioOK(void);
static void initAll(char *bsfilename);
static void termAll(void);
static int defMain(void);
static int copy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);

VoBuf voBuf;
MOVIEDATA *moviedata;
MOVIEDATA2 *moviedata2;
u_long128 controller_dma_buf[16];
int videoDecTh;
int defaultTh;
StrFile infile;
VideoDec videoDec;
AudioDec audioDec;
int frd;
u_int controller_val;
int isWithAudio;
int allow_exit;

/*
================
init_FMV_system
================
*/
void init_FMV_system(void)
{
    sceDevVif0Reset();
    sceDevVif1Reset();
    sceDevVu0Reset();
    sceDevVu1Reset();
    sceGsResetPath();
    sceDmaReset(1);
}

/*
================
DmaAddr
================
*/
inline void *DmaAddr(void *val)
{
    return (void *) ((int) val & 0xFFFFFFF);
}

/*
================
UncAddr
================
*/
inline void *UncAddr(void *val)
{
    return (void *) (((int) val & 0xFFFFFFF) | 0x20000000);
}

/*
================
PlayFMV

Plays a film. Its buffers are allocated and freed again at once: nobody else allocates while it plays. The screen's
memory is saved and restored
================
*/
void PlayFMV(char *name, int play_audio, int allow_exit_flag)
{
    scePrintf("### PlayFMV(%s)\n", name);

    PushVRAMForFMV();

    moviedata2 = NMF_alloc(sizeof(MOVIEDATA2) + 64, 1, &moviedata2);
    if (!moviedata2) {
        scePrintf("### PlayFMV() ERROR: CAN'T ALLOCATE %d BYTES FOR MOVIEDATA2\n", 3387456);
    } else {
        moviedata = NMF_alloc(sizeof(MOVIEDATA) + 64, 1, &moviedata);
        if (!moviedata) {
            scePrintf("### PlayFMV() ERROR: CAN'T ALLOCATE %d BYTES FOR MOVIEDATA\n", 1862720);
        } else {
            NMF_free(moviedata);
            (int) moviedata += 63;
            (int) moviedata &= ~0x3F;
            NMF_free(moviedata2);
            (int) moviedata2 += 63;
            (int) moviedata2 &= ~0x3F;

            sceGsSyncV(0);

            sceGsResetGraph(0, 1, 3, 1);

            sceGsSyncV(0);

            sceGsSetDefDBuff(&mdb, 0, 640, 240, 0, 58, 1);
            mdb.disp[0].display.DY = 92;
            mdb.disp[1].display.DY = 92;
            mdb.disp[0].display.DX = 680;
            mdb.disp[1].display.DX = 680;
            FlushCache(0);

            isWithAudio = play_audio;
            allow_exit = allow_exit_flag;

            playMovie(name);

            moviedata = NULL;
            moviedata2 = NULL;
            scePrintf("### PlayFMV() Finished\n");

            PopVRAMForFMV();
        }
    }
}

/*
================
playMovie
================
*/
void playMovie(char *name)
{
    initAll(name);
    readMpeg(&videoDec, &moviedata2->readBuf, &infile);
    termAll();
}

/*
================
readMpeg

Reads the file, feeds the decoder and the sound, and starts showing pictures when the first ones are ready. Buttons can
stop a film after ten pictures
================
*/
static int readMpeg(VideoDec *vd, ReadBuf *rb, StrFile *file)
{
    u_char *put_ptr;
    u_char *get_ptr;
    int putsize;
    int getsize;
    int count;
    int proceed;
    int readrest;
    int writerest;
    int isStarted;

    readrest = file->size;
    writerest = file->size;
    isStarted = 0;

    while (writerest >= 5 && videoDecGetState(vd) != 3) {
        PadRead(&controller1, 0, 0);
        if ((controller1.OFFCross || controller1.OFFStart || controller1.OFFTriangle)
                && (allow_exit && vd->mpeg.frameCount >= 11)) {
            videoDecAbort(&videoDec);
        }

        putsize = readBufBeginPut(rb, &put_ptr);
        if (readrest > 0 && putsize >= 0x10000) {
            count = strFileRead(file, put_ptr, 0x10000);
            readBufEndPut(rb, count);
            readrest -= count;
        }

        switchThread();

        getsize = readBufBeginGet(rb, &get_ptr);
        if (getsize > 0) {
            proceed = sceMpegDemuxPssRing((sceMpeg *) vd, get_ptr, getsize, (u_char *) rb, rb->size);
            readBufEndGet(rb, proceed);
            writerest -= proceed;
        }

        proceedAudio();

        if (isStarted == 0 && voBufIsFull(&voBuf) && isAudioOK()) {
            startDisplay(1);
            if (isWithAudio) {
                audioDecStart(&audioDec);
            }
            isStarted = 1;
        }
    }

    while (!videoDecFlush(vd)) {
        switchThread();
    }
    while (!videoDecIsFlushed(vd) && videoDecGetState(vd) != 3) {
        switchThread();
    }
    endDisplay();
    if (isWithAudio) {
        audioDecReset(&audioDec);
    }
    return 1;
}

/*
================
switchThread
================
*/
void switchThread(void)
{
    RotateThreadReadyQueue(0);
}

/*
================
isAudioOK
================
*/
static int isAudioOK(void)
{
    return isWithAudio ? audioDecIsPreset(&audioDec) : 1;
}

/*
================
initAll

Creates the buffers, the decoder and its threads, and installs the interrupt handlers
================
*/
static void initAll(char *bsfilename)
{
    struct ThreadParam th_param;

    *D_CTRL |= 3;
    *D_STAT = 4;

    readBufCreate(&moviedata2->readBuf);

    sceMpegInit();
    videoDecCreate(&videoDec, moviedata->mpegWork, sizeof(moviedata->mpegWork), moviedata2->viBufData,
            moviedata->viBufTag, 256, moviedata2->timeStamp, 512);

    sceSdRemoteInit();
    sceSdRemote(1, 0x8000, 0);
    audioDecCreate(&audioDec, moviedata2->audioBuff, 0xC000, 0x6000);

    videoDecSetStream(&videoDec, 0, 0, videoCallback, &moviedata2->readBuf);
    if (isWithAudio) {
        videoDecSetStream(&videoDec, 2, 0, pcmCallback, &moviedata2->readBuf);
    }

    voBufCreate(&voBuf, UncAddr(moviedata2), (VoTag *) moviedata, 2);

    th_param.entry = defMain;
    th_param.stack = &moviedata->defStack;
    th_param.stackSize = 2048;
    th_param.initPriority = 0;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    defaultTh = CreateThread(&th_param);
    StartThread(defaultTh, NULL);

    th_param.entry = videoDecMain;
    th_param.stack = &moviedata2->videoDecStack;
    th_param.stackSize = 0x4000;
    th_param.initPriority = 0;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    videoDecTh = CreateThread(&th_param);
    StartThread(videoDecTh, &videoDec);
    {
        static int isFirst = 1;

        if (isFirst) {
            isFirst = 0;
        }
    }

    while (!strFileOpen(&infile, bsfilename)) {
        printf("Can't Open file %s\n", bsfilename);
    }

    videoDec.hid_vblank = AddIntcHandler(2, vblankHandler, 0);
    EnableIntc(2);

    videoDec.hid_endimage = AddDmacHandler(2, handler_endimage, 0);
    EnableDmac(2);
}

/*
================
termAll
================
*/
static void termAll(void)
{
    readBufDelete(&moviedata2->readBuf);
    voBufDelete(&voBuf);

    TerminateThread(videoDecTh);
    DeleteThread(videoDecTh);

    TerminateThread(defaultTh);
    DeleteThread(defaultTh);

    DisableDmac(2);
    RemoveDmacHandler(2, videoDec.hid_endimage);

    DisableIntc(2);
    RemoveIntcHandler(2, videoDec.hid_vblank);

    videoDecDelete(&videoDec);
    audioDecDelete(&audioDec);

    strFileClose(&infile);
}

/*
================
defMain

The thread that runs when no other can
================
*/
static int defMain(void)
{
    while (1) {
        switchThread();
    }
}

/*
================
ErrMessage
================
*/
void ErrMessage(char *message)
{
    scePrintf("[ Error ] %s\n", message);
}

/*
================
proceedAudio
================
*/
void proceedAudio(void)
{
    audioDecSendToIOP(&audioDec);
}

/*
================
videoCallback

The demultiplexer found video data: copies it to the decoder's buffer, with its time stamps
================
*/
int videoCallback(sceMpeg *mp, sceMpegCbDataStr *str, void *data)
{
    ReadBuf *rb = data;
    u_char *ps0 = str->data;
    u_char *ps1 = (u_char *) rb;
    int s0 = &rb->data[rb->size] - str->data < str->len ? &rb->data[rb->size] - str->data : str->len;
    int s1 = str->len - s0;
    u_char *pd0;
    u_char *pd1;
    u_char *pd0Unc;
    u_char *pd1Unc;
    int d0;
    int d1;
    int len;

    videoDecBeginPut(&videoDec, &pd0, &d0, &pd1, &d1);
    pd0Unc = UncAddr(pd0);
    pd1Unc = UncAddr(pd1);

    len = copy2area(pd0Unc, d0, pd1Unc, d1, ps0, s0, ps1, s1);

    if (len > 0) {
        if (!videoDecPutTs(&videoDec, str->pts, str->dts, pd0, len)) {
            ErrMessage("pts buffer overflow\n");
        }
    }

    videoDecEndPut(&videoDec, len);

    return len >= 1;
}

/*
================
pcmCallback

The same for sound, without the four bytes in front
================
*/
int pcmCallback(sceMpeg *mp, sceMpegCbDataStr *str, void *data)
{
    ReadBuf *rb = data;
    u_char *ps0 = str->data;
    u_char *ps1 = (u_char *) rb;
    int s0;
    int s1;
    u_char *pd0;
    u_char *pd1;
    int d0;
    int d1;
    int len;
    int ret;

    ps0 = &str->data[4];
    if (&rb->data[rb->size] <= ps0) {
        ps0 -= rb->size;
    }
    len = str->len - 4;

    ps1 = (u_char *) rb;
    s0 = MIN(len, &rb->data[rb->size] - ps0);
    s1 = len - s0;

    audioDecBeginPut(&audioDec, &pd0, &d0, &pd1, &d1);
    ret = copy2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);

    audioDecEndPut(&audioDec, ret);

    return ret >= 1;
}

/*
================
copy2area

Copies the two parts of a ring buffer into the two parts of another. Returns the number of bytes, 0 if there isn't room
for all
================
*/
static int copy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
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
