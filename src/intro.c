// intro.c -- the main menu: a film that shows the choices one after the other, and is wound forwards and backwards to
// the chosen one IPU_CTRL is the name of Sony's manuals.

#include "common.h"

static int DoStage1(void);

#define IPU_CTRL    ((volatile u_int *) 0x10002010)

static const int g_nMiddle[7] = { 180, 220, 260, 300, 340, 380, 420 };
static const int g_nEnd[6][2] = {
    { 440, 478 },
    { 480, 518 },
    { 520, 558 },
    { 560, 598 },
    { 600, 638 },
    { 640, 678 }
};
static eIntroModes g_nNextMode = INTRO_GEN;
const int g_nIntroMap[6] = { 3, 2, 4, 1, 5 };
eIntroModes g_nIntroMode = INTRO_GEN;
int g_nIntroFrame;
static int g_nStack[2];
static int g_nStackPos;
static int g_nStage;
static VID_DRAW_EFFECTS g_DrawFX;
static int g_nIntroVidRiffNum;

/*
================
intro_play_credits

Plays the credits film from the disc. It needs the graphics and the IPU for itself, so the video system stops meanwhile
================
*/
void intro_play_credits(void)
{
    char s[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    intro_close();

    disable_sound_mixer();

    disable_video_system();

    *IPU_CTRL = 0x40000000;    // reset
    sceIpuSync(0, 0);

    ChangeThreadPriority(music4threadID, 0);
    memset(MOVIEPATH, 0, sizeof(MOVIEPATH));

    strcpy(MOVIEPATH, "cdrom0:\\FMV\\");
    sprintf(s, "%sCREDIT.PSS;1", MOVIEPATH);

    PlayFMV(s, 1, 1);

    ChangeThreadPriority(music4threadID, 125);

    InitGraphics(1);

    enable_video_system();
    enable_sound_mixer();

    intro_click(NULL);

    EnableIntc(2);

    intro_load_video();

    EI2();
}

/*
================
intro_click_ok
================
*/
static void intro_click_ok(void)
{
    intro_init();
}

/*
================
intro_click

Goes to the main menu. Asks first if a song or a video would be lost
================
*/
void intro_click(BUTTON *pBtn)
{
    if (get_last_song_pos(1, 1, 0) > 0 || get_last_song_pos(0, 0, 1) >= 2) {
        Create_Message2(0, CONFIRM_SONG_DELETE, 1, 1, 1, intro_click_ok, NULL);
    } else {
        intro_click_ok();
    }
}

/*
================
intro_load_video

Clears the song and loads the menu's film
================
*/
void intro_load_video(void)
{
    if (g_nIntroVidRiffNum > 0) {
        return;
    }
    wipe_entire_song();
    Clear_all_video();

    if (WadPositionFile(1, "Menu/Loop.ipu")) {
        g_nIntroVidRiffNum = New_video_Riff(0);
        processing_riff = g_nIntroVidRiffNum;
        strcpy(vid_riff_ptr[g_nIntroVidRiffNum]->filename, "Menu/Loop");
        video_set_to_default(vid_riff_ptr[g_nIntroVidRiffNum]);

        vid_riff_ptr[g_nIntroVidRiffNum]->video_index = New_Video_data(g_nIntroVidRiffNum);
        Load_Video_to_mem(vid_riff_ptr[g_nIntroVidRiffNum],
                &movies[vid_riff_ptr[g_nIntroVidRiffNum]->video_index]->video, 0,
                vid_riff_ptr[g_nIntroVidRiffNum]->filename);
    } else {
        g_nIntroVidRiffNum = -1;
    }
    FX_process_video_fx(0, -1, &g_DrawFX);
    g_DrawFX.z = 10;

    init_video_play(-1);
}

/*
================
intro_init
================
*/
void intro_init(void)
{
    if (current_mode != 18) {
        if (modecontrol_change_mode(18) != 1) {
            return;
        }
    }
    comms_play_vag_pair(6, 7);

    remove_pointer();
    intro_mode_init();
}

/*
================
intro_mode_init
================
*/
int intro_mode_init(void)
{
    g_nNextMode = g_nIntroMode;

    g_nStage = 1;
    g_nIntroFrame = g_nMiddle[g_nIntroMode];

    g_nStackPos = -1;
    memset(g_nStack, 0, sizeof(g_nStack));

    return 1;
}

/*
================
DoStage1

The menu: up and down put one or two moves on a stack, and the film runs towards the next choice frame by frame. Returns
1 when the user has chosen
================
*/
static int DoStage1(void)
{
    if (g_nStackPos <= 0) {
        if (controller1.ONDown) {
            g_nStack[++g_nStackPos] = 1;
            comms_play_vag(13);
        } else if (controller1.ONUp) {
            g_nStack[++g_nStackPos] = -1;
            comms_play_vag(13);
        }
    }
    if (g_nStackPos < 0) {
        // nothing under this test in the release
    } else if (g_nStack[0] == 1) {
        if (g_nIntroMode == INTRO_NUM) {
            g_nIntroMode = INTRO_GEN;
            g_nIntroFrame = g_nMiddle[g_nIntroMode];
        }

        g_nNextMode = g_nIntroMode + 1;
    } else if (g_nStack[0] == -1) {
        if (g_nIntroMode == INTRO_GEN) {
            g_nIntroMode = INTRO_NUM;
            g_nIntroFrame = g_nMiddle[g_nIntroMode];
        }

        g_nNextMode = g_nIntroMode - 1;
    }
    if (g_nStackPos >= 0) {
        ASSERT(g_nStack[0]);
        g_nIntroFrame += g_nStack[0];

        if (g_nIntroFrame > g_nMiddle[6]) {
            g_nIntroFrame = g_nMiddle[0];
        } else if (g_nIntroFrame < g_nMiddle[0]) {
            g_nIntroFrame = g_nMiddle[6] - 1;
        }
        if (g_nIntroFrame == g_nMiddle[g_nNextMode]) {
            if (g_nNextMode == INTRO_NUM) {
                g_nNextMode = INTRO_GEN;
            }
            g_nIntroMode = g_nNextMode;
            memmove(g_nStack, &g_nStack[1], 4);

            g_nStack[1] = 0;
            g_nStackPos--;
        }
    }

    if ((*controller1.OFFaccept_btn || *controller1.OFFaction_btn) && g_nStackPos == -1) {
        comms_play_vag(8);
        g_nIntroFrame = g_nEnd[g_nIntroMode][0];
        return 1;
    }

    return 0;
}

/*
================
DoStage2

Plays the film of the choice to its end
================
*/
static int DoStage2(void)
{
    if (++g_nIntroFrame == g_nEnd[g_nIntroMode][1]) {
        g_nIntroFrame--;
        return 1;
    }

    return 0;
}

/*
================
DoStage3

Goes where the choice leads
================
*/
static int DoStage3(void)
{
    switch (g_nIntroMode) {
    case INTRO_GEN:
        if (modecontrol_change_mode(1) == 1) {
            adjust_track_grids();
            reenstate_pointer();
            pointer.x = 7504;
            pointer.y = 3696;
        }
        break;
    case INTRO_MIXER:
        if (modecontrol_change_mode(4) == 1) {
            reenstate_pointer();
        }
        break;
    case INTRO_CREDITS:
        intro_play_credits();
        break;
    case INTRO_STACK:
        jukebox_init();
        break;
    case INTRO_SETUP:
        return_to_intro = 1;
        current_opt_mode = 0;
        if (modecontrol_change_mode(19) == 1) {
            // nothing under this test in the release
        }

        break;
    case INTRO_LESSON:
        funkychicken();
        if (modecontrol_change_mode(20) == 1) {
            scePrintf("Apparently we are now in the tutorial frontend\n");
        } else {
            scePrintf("It no work. Go home.\n");
        }
        break;
    default:
        break;
    }
    return 0;
}

/*
================
intro_loop
================
*/
int intro_loop(void)
{
    if (g_nIntroVidRiffNum > 0) {
        processing_riff = g_nIntroVidRiffNum;
        Play_Video_IPU(vid_riff_ptr[g_nIntroVidRiffNum], g_nIntroVidRiffNum);
        Draw_Video(g_nIntroVidRiffNum, 0, &g_DrawFX, 0, 0, 640, 480, 0);
    }

    switch (g_nStage) {
    case 1:
        g_nStage += DoStage1();
        break;
    case 2:
        g_nStage += DoStage2();
        break;
    case 3:
        g_nStage += DoStage3();
        break;
    default:
        scePrintf("Bad mode here\n");
    }
    return 1;
}

/*
================
intro_close
================
*/
int intro_close(void)
{
    comms_stop_vag_pair();

    if (g_nIntroVidRiffNum > 0) {
        delete_video(vid_riff_ptr[g_nIntroVidRiffNum]->video_index, 0);
        delete_video_riff(g_nIntroVidRiffNum, 0);
        g_nIntroVidRiffNum = -1;
    }

    return 1;
}

/*
================
intro_canclose
================
*/
int intro_canclose(void)
{
    return 1;
}
