// main.c -- the start of the program, its threads and the timing of the frames Two threads take turns. The main thread
// computes and draws a frame, then lets the asynchronous one work for the rest of the time. The interrupt at the
// vertical blank wakes the main thread up again.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define T1_COUNT   ((volatile u_int *) 0x10000800)

int queue_finished = 0;
const int g_nZero = 0;
static int VB_Enable = 0;
int mem_free_flag = 0;
static int g_nLastLine = -1;
static int g_nLastFunc = -1;
static int g_nLastQWC = -1;
static char *g_pLastFile = NULL;
int lvb_count = 0;
int vb_time = 0;
int interrupt_status = 1;
char MOVIEPATH[64];
char MOVIEPATH2[10];
int music4threadID;
int playtime_mm;
int playtime_ss;
int playtime_hh;
char music4stack[16384];
int music4intc;
char aSyncStack[16384];
int aSyncThreadID;
int main_thread_id;
int exit_game;
char *realmem32;
int mem_free_bytes;
float mem_free_mbytes;
static u_long128 g_LastHead[4];
int (*spawn_func)();
int (*spawn_callback_func)();
int spawn_user_data;
int spawn_result;

/*
================
DI2
================
*/
void DI2(void)
{
    DIntr();
    interrupt_status = 0;
}

/*
================
EI2
================
*/
void EI2(void)
{
    EIntr();
    interrupt_status = 1;
}

/*
================
GET_INTERRUPT_STATUS
================
*/
int GET_INTERRUPT_STATUS(void)
{
    return interrupt_status;
}

/*
================
music4wakeupcall

The interrupt at the vertical blank. VB_Enable: 0 the frame isn't finished, 1 it is, 2 the main thread sleeps and is to
be woken, 3 the frame was finished too late
================
*/
int music4wakeupcall(int val)
{
    lvb_count++;
    *T1_COUNT = 0;

    switch (VB_Enable) {
    case 0:
        break;
    case 1:
        VB_Enable = 3;
        break;
    case 2:
        iWakeupThread(music4threadID);
        iSuspendThread(aSyncThreadID);
        SYNC(); lvb_count = 0;
        break;
    case 3:
        break;
    }

    EI2();
    vb_time = *T1_COUNT;
    if (vb_time > 0) {
        scePrintf("----- VB TIME %d\n", vb_time);
    }
    return 0;
}

/*
================
pauls_mem_check

The largest block of memory that can still be allocated, in steps of 10 KB
================
*/
void pauls_mem_check(void)
{
    char *alloc;
    int i;
    int s;

    i = 1;
    while (1) {
        s = i * 10240;
        alloc = malloc(s);
        if (alloc) {
            mem_free_bytes = s;
            mem_free_mbytes = s / (1024.0f * 1024.0f);
            free(alloc);
        } else {
            break;
        }
        i++;
    }
}

/*
================
calculate_playtime
================
*/
void calculate_playtime(void)
{
    if (playing_song || riffedit_play_mode) {
        playtime_hh += 2;
        if (playtime_hh >= 100) {
            playtime_ss++;
            playtime_hh = 0;
        }
        if (playtime_ss >= 60) {
            playtime_mm++;
            playtime_ss = 0;
        }
        return;
    }

    playtime_mm = 0;
    playtime_ss = 0;
    playtime_hh = 0;
}

/*
================
DBGsceDmaSendN2

Sends size quadwords to a DMA channel and waits for the end. Remembers the start of the data and who sent it, for
debugging
================
*/
void DBGsceDmaSendN2(sceDmaChan *d, void *addr, int size, int nLine, char *pFile)
{
    g_nLastFunc = 0;
    g_nLastLine = nLine;
    g_pLastFile = pFile;
    g_nLastQWC = size;

    addr = (void *) ((int) addr & 0xFFFFFFF);

    memcpy(g_LastHead, addr, sizeof(g_LastHead));

    FlushCache(0);
    SYNC_ALL();
    sceDmaSendN(d, addr, size);
    sceDmaSync(d, 0, 0);
    SYNC_PATH("main.c", 204);
}

/*
================
DBGsceDmaSend2

The same for a chain of DMA tags
================
*/
void DBGsceDmaSend2(sceDmaChan *d, void *addr, int nLine, char *pFile)
{
    g_nLastFunc = 1;
    g_nLastLine = nLine;
    g_pLastFile = pFile;

    addr = (void *) ((int) addr & 0xFFFFFFF);
    memcpy(g_LastHead, addr, sizeof(g_LastHead));

    FlushCache(0);
    SYNC_ALL();
    sceDmaSend(d, addr);
    sceDmaSync(d, 0, 0);
    SYNC_PATH("main.c", 222);
}

/*
================
music4thread

The main thread: starts the systems, plays the studio's film and then runs the frames
================
*/
int music4thread(void)
{
    scePrintf("Inside thread\n");
    Load_irx(0);

    ClearVRAM();
    init_FMV_system();
    PadInit();
    {
        char s[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it

        ChangeThreadPriority(music4threadID, 0);
        memset(MOVIEPATH, 0, sizeof(MOVIEPATH));

        strcpy(MOVIEPATH, "cdrom0:\\FMV\\");
        sprintf(s, "%sJACK.PSS;1", MOVIEPATH);

        PlayFMV(s, 1, 1);
        ChangeThreadPriority(music4threadID, 125);
    }

    InitSystem();

    EnableIntc(2);

    reset_song_name();

    exit_game = 0;
    while (exit_game == 0) {
        VB_Enable = 0;
        SYNC();
        if (*T1_COUNT < 2) {
            FrameBegin();

            rand_dir = rand();
            rand_file = rand();

            WakeupThread(ControlThreadID);

            calculate_playtime();
            system_vb_update();
            update_pointer();
            check_to_unlock_sliders();
            modecontrol_loop();
            library_loop();
            Display_Messages();
            drawtutmessage();
            update_pointer_gravity();
            Draw_pointer();
            _TT_show_string();
            FrameEnd();
        } else {
            // nothing under this test in the release
        }

        VB_Enable = 1;
        SYNC();

        WakeupThread(ControlThreadID);
        ResumeThread(aSyncThreadID);

        VB_Enable = 2;
        SYNC();

        SleepThread();
    }

    TerminateThread(music4threadID);
    DeleteThread(music4threadID);
    TerminateThread(aSyncThreadID);
    DeleteThread(aSyncThreadID);
    DisableIntc(2);
    RemoveIntcHandler(2, music4intc);

    WakeupThread(main_thread_id);
    return 0;
}

/*
================
aSyncThread

Runs the function that spawn() gave it, then the callback with its result
================
*/
int aSyncThread(void)
{
    while (1) {
        if (spawn_func) {
            spawn_result = spawn_func(spawn_user_data);
            spawn_callback_func(spawn_result);
            spawn_func = NULL;
        }
    }
    return 0;
}

/*
================
spawn
================
*/
void spawn(int (*func)(), int (*callback_func)(), int user_data)
{
    spawn_func = func;
    spawn_callback_func = callback_func;
    spawn_user_data = user_data;
}

/*
================
main
================
*/
int main(int argc, char **argv)
{
    static struct ThreadParam tp;

    main_thread_id = GetThreadId();

    NMF_init_new_mem();

    tp.entry = music4thread;
    tp.stack = music4stack;
    tp.stackSize = 0x4000;
    tp.initPriority = 125;
    tp.gpReg = &_gp;
    tp.option = 0;
    tp.attr = 1;
    music4threadID = CreateThread(&tp);
    if (music4threadID < 0) {
        scePrintf("Failed to start music4thread\n");
        return -1;
    }
    VB_Enable = 0;
    StartThread(music4threadID, NULL);

    tp.entry = aSyncThread;
    tp.stack = aSyncStack;
    tp.stackSize = 0x4000;
    tp.initPriority = 127;
    tp.gpReg = &_gp;
    tp.option = 0;
    tp.attr = 1;
    aSyncThreadID = CreateThread(&tp);
    if (aSyncThreadID < 0) {
        scePrintf("Failed to start asyncthread\n");
        return -1;
    }
    StartThread(aSyncThreadID, NULL);
    SuspendThread(aSyncThreadID);

    music4intc = AddIntcHandler(2, music4wakeupcall, 0);
    EnableIntc(2);

    SleepThread();

    return 0;
}
