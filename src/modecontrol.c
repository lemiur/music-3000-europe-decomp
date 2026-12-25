// modecontrol.c -- the modes of the game: which functions a mode has, how the screen slides or fades from one to the
// next, and which parts of the interface are shown The modes: 1 track editor, 2 riff editor, 3 video editor, 4 mixer, 5
// hum a tune, 6 sample a riff, 7 scaler, 8 volume layers, 9 full screen, 13 video effects, 14 and 15 instrument editor,
// 16 memory card, 17 jukebox, 18 main menu, 19 options, 20 tutorial. 10 to 12 have no functions.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define T1_COUNT   ((volatile u_int *) 0x10000800)

const MODE_FUNCTIONS mode_functions[21] = {
    { NULL, NULL, NULL, NULL, { NULL } },
    {
        trackedit_mode_init, trackedit_loop, trackedit_close, trackedit_can_close,
        { trackedit_song_xyzaoffset, trackedit_xyzaoffset, NULL }
    },
    { riffedit_mode_init, riffedit_loop, riffedit_close, riffedit_can_close, { riffedit_xyzaoffset } },
    {
        videoedit_mode_init, Video_Edit_Loop, videoedit_close, videoedit_can_close,
        { videoedit_xyzaoffset, videoedit_xyzaoffset_bottom, NULL }
    },
    { supermixer_mode_init, supermixer_loop, supermixer_close, dj_can_close, { NULL } },
    { NULL, Hum_a_riff_loop, Hum_a_riff_close, Hum_a_riff_can_close, { Hum_a_riff_xyzaoffset } },
    { NULL, sample_a_riff_loop, sample_a_riff_close, sample_a_riff_can_close, { sample_a_riff_xyzaoffset } },
    { NULL, scaler_loop, scaler_close, scaler_can_close, { scaler_xyzaoffset } },
    { NULL, layers_loop, layers_close, layers_can_close, { layers_xyzaoffset } },
    { fullscr_mode_init, fullscr_mode_loop, fullscr_mode_close, fullscr_mode_can_close, { NULL } },
    { NULL, NULL, NULL, NULL, { NULL } },
    { NULL, NULL, NULL, NULL, { NULL } },
    { NULL, NULL, NULL, NULL, { NULL } },
    { NULL, vfx_loop, vfx_close, vfx_can_close, { vfx_top_offset, vfx_bot_offset, NULL } },
    {
        instedit_mode_init, instedit_mode_loop, instedit_mode_close, instedit_mode_can_close,
        { instedit_top_offs, instedit_bot_offs, NULL }
    },
    {
        NULL, instedit_mode_loop, instedit_mode_close, instedit_mode_can_close,
        { instedit_top_offs, instedit_bot_offs, NULL }
    },
    {
        NULL, memcard_jukebox_loop, memcard_jukebox_mode_close, memcard_jukebox_mode_can_close,
        { memcard_jukebox_top_offs, memcard_jukebox_bot_offs, NULL }
    },
    {
        NULL, memcard_jukebox_loop, memcard_jukebox_mode_close, memcard_jukebox_mode_can_close,
        { memcard_jukebox_top_offs, memcard_jukebox_bot_offs, NULL }
    },
    { intro_mode_init, intro_loop, intro_close, intro_canclose, { NULL } },
    { options_mode_init, options_loop, options_close, options_canclose, { NULL } },
    { tutorials_mode_init, tutorials_loop, tutorials_close, tutorials_canclose, { NULL } }
};
MODE_SLIDER_COORDINATES mode_coordinates[21] = {
    { { { 0 } }, { { 0 } }, 0, 0.0f, 0, 0, 0, 0 },
    {
        {
            { 0, 306, 0, 0, 800 },
            { 0, 94, 0, 0, 2950 }
        }, { { 0 } }, 0, 0.0f, 0, 0,
        0, 0
    },
    {
        {
            { 0, -306, 0, 0, 700 },
            { 0, -306, 0, -68, 1250 }
        }, { { 0 } }, 0, 0.0f,
        0, 0, 0, 0
    },
    {
        {
            { 0, -257, 0, 0, 1850 },
            { 0, 166, 0, 0, 2650 }
        }, { { 0 } }, 0, 0.0f, 0,
        0, 0, 0
    },
    {
        {
            { 0, 0, 0, 0, 4000 },
            { 0, 0, 0, 0, 4000 },
            { 0, 0, 0, 0, 4000 }
        },
        { { 0 } }, 0, 0.0f, 0, 0, 1, 0
    },
    { { { -429, 0, 0, 0, 1850 } }, { { 0 } }, 0, 0.0f, 0, 0, 0, 0 },
    { { { -429, 0, 0, 0, 1850 } }, { { 0 } }, 0, 0.0f, 0, 0, 0, 0 },
    { { { -71, 0, 0, 0, 1850 } }, { { 0 } }, 0, 0.0f, 0, 0, 0, 0 },
    { { { -429, 0, 0, 0, 1850 } }, { { 0 } }, 0, 0.0f, 0, 0, 0, 0 },
    { { { 0 } }, { { 0 } }, 0, 0.0f, 0, 0, 1, 0 },
    { { { 0 } }, { { 0 } }, 0, 0.0f, 0, 0, 0, 0 },
    { { { 0 } }, { { 0 } }, 0, 0.0f, 0, 0, 0, 0 },
    { { { 0 } }, { { 0 } }, 0, 0.0f, 0, 0, 0, 0 },
    {
        {
            { 0, -265, 0, 0, 1950 },
            { 0, 157, 0, 0, 2850 }
        }, { { 0 } }, 0, 0.0f, 0,
        0, 0, 0
    },
    {
        {
            { 0, -68, 0, 0, 1250 },
            { 0, 185, 0, 0, 1350 }
        }, { { 0 } }, 0, 0.0f, 0,
        0, 0, 0
    },
    {
        {
            { 0, -68, 0, 0, 1250 },
            { 0, 185, 0, 0, 1350 }
        }, { { 0 } }, 0, 0.0f, 0,
        0, 0, 0
    },
    {
        {
            { 0, -90, 0, 0, 1250 },
            { 0, 238, 0, 0, 1150 }
        }, { { 0 } }, 0, 0.0f, 0,
        0, 0, 0
    },
    {
        {
            { 0, -89, 0, 0, 3950 },
            { 0, 204, 0, 0, 3950 }
        }, { { 0 } }, 0, 0.0f, 0,
        0, 0, 0
    },
    { { { 0 } }, { { 0 } }, 0, 0.0f, 0, 0, 1, 0 },
    {
        {
            { 0, 0, 0, 0, 3950 },
            { 0, 0, 0, 0, 2750 }
        }, { { 0 } }, 0, 0.0f, 0, 0,
        1, 0
    },
    {
        {
            { 0, 0, 0, 0, 3950 },
            { 0, 0, 0, 0, 2750 }
        }, { { 0 } }, 0, 0.0f, 0, 0,
        1, 0
    }
};
const MODE_SLIDER_ELEMENTS mode_elements[21] = {
    { { 0 }, 0, 0 },
    { { MODEL_NONE, MODEL_VIDPREV }, 0x40220EC, 0 },
    { { MODEL_INSTRVRT, MODEL_INSTRTOP }, 0x402A06E, 0 },
    { { MODEL_VIDMAIN, MODEL_VIDUNIT }, 131916, 0 },
    { { 0 }, 0x20000000, ~0x20000000 },
    { { MODEL_HUMARIFF }, 131198, 0 },
    { { MODEL_HUMARIFF }, 131198, 0 },
    { { MODEL_SCALER, MODEL_VIDPREV }, 0x402406C, 0 },
    { { MODEL_LAYERS, MODEL_VIDPREV }, 0x40210EC, 8192 },
    { { 0 }, 0, -1 },
    { { 0 }, 0, 0 },
    { { 0 }, 0, 0 },
    { { 0 }, 0, 0 },
    { { MODEL_VIDFXMAIN, MODEL_VIDFXUNIT }, 134252, 0 },
    { { MODEL_INSTRTOP, MODEL_INSTRBOT }, 237678, 0 },
    { { MODEL_INSTRTOP, MODEL_INSTRBOT }, 237678, 0 },
    { { MODEL_LOADTOP, MODEL_LOADBTM }, 925806, 0 },
    { { 0 }, 0xF00000, 0 },
    { { 0 }, 0x40000000, ~0x40000000 },
    { { 0 }, 0x3100000, 0 },
    { { 0 }, 0x3100000, 0 }
};
int mode_check_over_ride = 0;
int g_bModeTrans = 0;
int g_bShowTimes = 0;
float g_fTransAmt = 0.0f;
int mode_simple_fx[21][21] = {
    { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 5, 1, 1, 5, 1, 1, 1, 1, 0, 5, 1, 1, 1, 5, 5, 1, 1 },
    { 5, 2, 5, 5, 5, 5, 5, 1, 5, 5, 1, 5, 5, 5, 1, 5, 5, 5, 5, 5 },
    { 5, 2, 5, 5, 5, 5, 5, 5, 5, 0, 5, 0, 0, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 5 },
    { 5, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 2, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 0, 5, 0, 5, 5, 5, 5, 5, 5, 5, 0, 0, 0, 5, 5, 5, 5, 5, 5 },
    { 5, 5, 1, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 1, 5, 5, 5, 5, 5 },
    { 5, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 5, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 0, 5, 5, 5, 5 },
    { 5, 5, 2, 5, 5, 5, 5, 5, 5, 5, 0, 5, 5, 5, 0, 5, 5, 5, 5, 5 },
    { 5, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 5 },
    { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 5 },
    { 5, 0, 5, 5, 0, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 0, 5 },
    { 5, 0, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 0, 5 }
};
int current_mode;
int new_mode;
int req_mode;
unsigned int g_nTimes[2];
static int current_mode2;
static int new_mode2;
int mode_loop_time;

/*
================
initialise_modecontrol
================
*/
void initialise_modecontrol(void)
{
    int i;

    current_mode = 18;
    new_mode = 0;
    mode_coordinates[current_mode].modecontrol_scrolling = 0;

    for (i = 0; i < 21; i++) {
        if (mode_functions[i].initialise) {
            mode_functions[i].initialise();
        }
    }
}

/*
================
modecontrol_trans_stack

Moves the parts of the interface for a state between 0 (away) and 1 (in place). Returns what to add to the state in each
frame. This one brings them in one after the other
================
*/
static float modecontrol_trans_stack(float fState)
{
    float fStates[3];

    fStates[0] = fStates[1] = fStates[1] = 1.0f;    // fStates[2] was meant. It is set below in any case

    if (fState < 1.0f / 3.0f) {
        fStates[0] = (fState - 0.0f) * 3.0f;
    }
    if (fState < 2.0f / 3.0f) {
        fStates[1] = (fState - 1.0f / 3.0f) * 3.0f;
    }
    fStates[2] = (fState - 2.0f / 3.0f) * 3.0f;

    fStates[0] = fStates[0] < 0.0f ? 0.0f : fStates[0] > 1.0f ? 1.0f : fStates[0];
    fStates[1] = fStates[1] < 0.0f ? 0.0f : fStates[1] > 1.0f ? 1.0f : fStates[1];
    fStates[2] = fStates[2] < 0.0f ? 0.0f : fStates[2] > 1.0f ? 1.0f : fStates[2];

    g_fCurOffset[23][1] = (1.0f - fStates[0]) * 204.0f;
    g_fCurOffset[21][0] = (1.0f - fStates[1]) * -330.0f;
    g_fCurOffset[22][0] = (1.0f - fStates[1]) * 330.0f;
    g_fCurOffset[20][1] = (1.0f - fStates[2]) * -89.0f;

    return 1.0f / 72.0f;
}

/*
================
modecontrol_trans_main
================
*/
static float modecontrol_trans_main(float fState)
{
    g_fCurOffset[2][0] = (1.0f - fState) * -215.0f;
    g_fCurOffset[3][0] = (1.0f - fState) * -215.0f;
    g_fCurOffset[17][0] = (1.0f - fState) * -215.0f;
    g_fCurOffset[13][0] = (1.0f - fState) * -215.0f;

    g_fCurOffset[5][1] = (1.0f - fState) * 94.0f;
    g_fCurOffset[7][1] = (1.0f - fState) * 94.0f;
    {
        float fStateY = fState * 1.25f < 1.0f ? fState * 1.25f : 1.0f;
        float fStateX = fState - 0.8f > 0.0f ? (fState - 0.8f) / (1.0f - 0.8f) : 0.0f;

        g_fCurOffset[6][0] = (1.0f - fStateX) * 20.0f;
        g_fCurOffset[26][0] = (1.0f - fStateX) * 20.0f;

        g_fCurOffset[6][1] = (1.0f - fStateY) * -400.0f;
        g_fCurOffset[26][1] = (1.0f - fStateY) * -400.0f;
    }

    g_fCurOffset[17][0] += -360.0f;
    return 1.0f / 24.0f;
}

/*
================
modecontrol_trans_vid
================
*/
static float modecontrol_trans_vid(float fState)
{
    return 1.0f;
}

/*
================
modecontrol_trans_opts
================
*/
static float modecontrol_trans_opts(float fState)
{
    g_fCurOffset[20][1] = (1.0f - fState) * -89.0f;
    g_fCurOffset[24][0] = (1.0f - fState) * -320.0f;
    g_fCurOffset[25][0] = (1.0f - fState) * 320.0f;

    return 1.0f / 24.0f;
}

/*
================
modecontrol_need_trans

Do the two modes belong to different groups, so that the whole interface has to leave the screen?
================
*/
static int modecontrol_need_trans(int nNewMode)
{
    int i;
    int nStateOut;
    int nStateIn;

    for (i = 0; i < 2; i++) {
        int *pSrc = i ? &nNewMode : &current_mode;
        int *pDst = i == 0 ? &nStateOut : &nStateIn;

        switch (*pSrc) {
        case 18:
            *pDst = 0;
            break;
        case 4:
            *pDst = 2;
            break;
        case 19:
            *pDst = 3;
            break;
        case 20:
            *pDst = 4;
            break;
        case 17:
            *pDst = 5;
            break;
        default:
            *pDst = 1;
            break;
        }
    }
    return nStateIn != nStateOut;
}

/*
================
modecontrol_do_slide

Moves one of the three parts of mode A for a position between 0 and 1. Parts that both modes have stay in place
================
*/
static void modecontrol_do_slide(int nWhich, int nModeA, int nModeB, float fSinVal)
{
    if (options.riff_scroll_v_h) {
        mode_coordinates[2].def[1].toY = 0;
        mode_coordinates[14].def[0].fromY = -135;
    } else {
        mode_coordinates[2].def[1].toY = -68;
        mode_coordinates[14].def[0].fromY = -68;
    }

    if (nModeA == 2 && nModeB == 14 && nWhich == 0) {
        mode_coordinates[nModeA].cur[nWhich].Y = (int) (mode_coordinates[nModeB].def[nWhich].fromY + (1.0f - fSinVal)
                * (mode_coordinates[nModeB].def[nWhich].toY - mode_coordinates[nModeB].def[nWhich].fromY));

        mode_coordinates[nModeA].cur[nWhich].Y -= mode_coordinates[nModeB].def[0].fromY;
        mode_coordinates[nModeB].cur[nWhich].Y = -mode_coordinates[nModeA].cur[nWhich].Y;
    } else if (nModeA == 14 && nModeB == 2 && nWhich == 0) {
        mode_coordinates[nModeB].cur[nWhich].Y = (int) (mode_coordinates[nModeA].def[nWhich].fromY + (1.0f - fSinVal)
                * (mode_coordinates[nModeA].def[nWhich].toY - mode_coordinates[nModeA].def[nWhich].fromY));

        mode_coordinates[nModeB].cur[nWhich].Y -= mode_coordinates[nModeA].def[0].fromY;
        mode_coordinates[nModeA].cur[nWhich].Y = -mode_coordinates[nModeB].cur[nWhich].Y;
    } else if (nModeB == 7 && nModeA == 2 && (nWhich == 0 || nWhich == 1)) {
        return;
    } else if (mode_elements[nModeA].nModels[nWhich] == MODEL_NONE
            || mode_elements[nModeA].nModels[nWhich] != mode_elements[nModeB].nModels[nWhich]) {
        mode_coordinates[nModeA].cur[nWhich].X = (int) (mode_coordinates[nModeA].def[nWhich].fromX
                + (mode_coordinates[nModeA].def[nWhich].toX - mode_coordinates[nModeA].def[nWhich].fromX) * fSinVal);

        mode_coordinates[nModeA].cur[nWhich].Y = (int) (mode_coordinates[nModeA].def[nWhich].fromY
                + (mode_coordinates[nModeA].def[nWhich].toY - mode_coordinates[nModeA].def[nWhich].fromY) * fSinVal);
    } else {
        mode_coordinates[nModeA].cur[nWhich].X = mode_coordinates[nModeA].def[nWhich].toX;
        mode_coordinates[nModeA].cur[nWhich].Y = mode_coordinates[nModeA].def[nWhich].toY;
    }
    g_fCurOffset[mode_elements[nModeA].nModels[nWhich]][0] = mode_coordinates[nModeA].cur[nWhich].X;
    g_fCurOffset[mode_elements[nModeA].nModels[nWhich]][1] = mode_coordinates[nModeA].cur[nWhich].Y;
}

/*
================
modecontrol_loop

One frame: runs the present mode and the one that is sliding in, moves both, and shows the interface that they need
================
*/
void modecontrol_loop(void)
{
    unsigned int i;
    unsigned int bClearModeTrans = 0;
    unsigned long nShowBits = 0;
    unsigned long nHideBits;
    int nPrevMode;

    nHideBits = 0;
    nPrevMode = 0;

    if (mode_functions[current_mode].loop) {
        DoQwerty();

        g_nTimes[0] = *(volatile unsigned int *) 0x10000800;
        mode_functions[current_mode].loop();
        mode_loop_time = g_nTimes[0] = *T1_COUNT - g_nTimes[0];

        nShowBits |= mode_elements[current_mode].nBitField;
        nHideBits |= mode_elements[current_mode].nUnwanted;

        icon_control_loop(sinf(mode_coordinates[current_mode].sinusoidal_position));

        if (mode_coordinates[current_mode].modecontrol_scrolling) {
            Disable_Buttons(0);
        }

        if (mode_coordinates[current_mode].modecontrol_scrolling == 2) {
            float sinus;

            sinus = sinf(mode_coordinates[current_mode].sinusoidal_position);

            modecontrol_do_slide(0, current_mode, new_mode, 1.0f - sinus);
            modecontrol_do_slide(1, current_mode, new_mode, 1.0f - sinus);
            modecontrol_do_slide(2, current_mode, new_mode, 1.0f - sinus);

            if (current_mode == 1 && new_mode != 2) {
                mode_coordinates[current_mode].cur[0].X = 0;
                mode_coordinates[current_mode].cur[0].Y = 0;
            }

            for (i = 0; i < 3; i++) {
                if (mode_functions[current_mode].xyzaoffset[i]) {
                    mode_functions[current_mode].xyzaoffset[i](mode_coordinates[current_mode].cur[i].X,
                            mode_coordinates[current_mode].cur[i].Y, mode_coordinates[current_mode].def[i].constZ,
                            (u_char) ((1.0f - sinus) * 128.0f));
                }
            }

            mode_coordinates[current_mode].sinusoidal_position += 3.141592654
                    / (float) (mode_coordinates[current_mode].scroll_out_nr_frames * 2);
            mode_coordinates[current_mode].scroll_out_count++;
            mode_coordinates[current_mode].alpha = (int) ((1.0f - sinus) * 128.0f);

            if (mode_coordinates[current_mode].scroll_out_count
                    == mode_coordinates[current_mode].scroll_out_nr_frames) {
                mode_coordinates[current_mode].modecontrol_scrolling = 0;

                for (i = 0; i < 3; i++) {
                    if (mode_functions[current_mode].xyzaoffset[i]) {
                        mode_functions[current_mode].xyzaoffset[i](mode_coordinates[current_mode].def[i].toX,
                                mode_coordinates[current_mode].def[i].toY, mode_coordinates[current_mode].def[i].constZ,
                                mode_coordinates[current_mode].alpha);
                    }
                }

                if (mode_functions[current_mode].close) {
                    mode_functions[current_mode].close();
                }
                scePrintf("New Mode = %d\n", new_mode);
            }

            Update_icon_control_Pos_in();
            library_pos_in();
        }
    }

    if (mode_functions[new_mode].loop) {
        if (mode_coordinates[new_mode].modecontrol_scrolling == 1) {
            float sinus;

            sinus = sinf(mode_coordinates[new_mode].sinusoidal_position);

            modecontrol_do_slide(0, new_mode, current_mode, sinus);
            modecontrol_do_slide(1, new_mode, current_mode, sinus);
            modecontrol_do_slide(2, new_mode, current_mode, sinus);

            if (new_mode == 1 && current_mode != 2) {
                mode_coordinates[new_mode].cur[0].X = 0;
                mode_coordinates[new_mode].cur[0].Y = 0;
            }

            for (i = 0; i < 3; i++) {
                if (mode_functions[new_mode].xyzaoffset[i]) {
                    mode_functions[new_mode].xyzaoffset[i](mode_coordinates[new_mode].cur[i].X,
                            mode_coordinates[new_mode].cur[i].Y, mode_coordinates[new_mode].def[i].constZ,
                            (u_char) (sinus * 128.0f));
                }
            }

            mode_coordinates[new_mode].sinusoidal_position += 3.141592654
                    / (float) (mode_coordinates[new_mode].scroll_out_nr_frames * 2);
            mode_coordinates[new_mode].scroll_out_count++;
            mode_coordinates[new_mode].alpha = (int) (sinus * 128.0f);

            mode_functions[new_mode].loop();
            nShowBits |= mode_elements[new_mode].nBitField;
            nHideBits |= mode_elements[new_mode].nUnwanted;

            if (mode_coordinates[new_mode].scroll_out_count == mode_coordinates[new_mode].scroll_out_nr_frames) {
                mode_coordinates[new_mode].modecontrol_scrolling = 0;

                nPrevMode = current_mode;
                current_mode = new_mode;
                new_mode = 0;
                EUI_ModeChange(current_mode);

                Enable_Buttons(0);
                Enable_Buttons(1);

                for (i = 0; i < 3; i++) {
                    if (mode_functions[new_mode].xyzaoffset[i]) {
                        mode_functions[new_mode].xyzaoffset[i](mode_coordinates[new_mode].def[i].toX,
                                mode_coordinates[new_mode].def[i].toY, mode_coordinates[new_mode].def[i].constZ,
                                mode_coordinates[new_mode].alpha);
                    }
                }
            }

            Update_icon_control_Pos_out();
            library_pos_out();
        }
    }

    if (g_bModeTrans) {
        float fInc;
        float fState;

        if (new_mode2) {
            fState = 1.0f - sinf(g_fTransAmt * 0.5f * 3.141592653589793);
        } else {
            fState = sinf(g_fTransAmt * 0.5f * 3.141592653589793);
        }
        switch (current_mode2) {
        case 1:
            fInc = modecontrol_trans_main(fState);
            break;
        case 17:
            fInc = modecontrol_trans_stack(fState);
            break;
        case 4:
        case 18:
            fInc = modecontrol_trans_vid(fState);
            break;
        case 19:
        case 20:
            fInc = modecontrol_trans_opts(fState);
            break;
        default:
            ASSERT(0);
        }
        nShowBits |= mode_elements[current_mode2].nBitField;

        g_fTransAmt += fInc;
        if (g_fTransAmt > 1.0f) {
            g_fTransAmt = 0.0f;

            if (new_mode2) {
                int bDoProgress;

                if (EUI_NeedMainModel(current_mode2) != EUI_NeedMainModel(new_mode2) || new_mode2 == 4
                        || new_mode2 == 18 || new_mode2 == 18) {
                    bDoProgress = 1;
                } else {
                    bDoProgress = 0;
                }

                if (bDoProgress) {
                    create_progress_bar(language[LANG_PLEASE_WAIT].string);
                    update_progress_bar_scale_offs(1.0f, 0.0f);
                    update_progress_bar_range(0.0f, 100.0f);
                }

                if (new_mode2 == 4) {
                    mixer_load_video();
                } else if (new_mode2 == 18) {
                    intro_load_video();
                }
                current_mode2 = new_mode2;
                new_mode2 = 0;
                EUI_ModeChange(current_mode2);

                if (bDoProgress) {
                    destroy_progress_bar();
                }
            } else {
                current_mode = current_mode2;
                new_mode2 = 0;
                current_mode2 = 0;
                bClearModeTrans = 1;
            }
        }
    }

    if (new_mode) {
        int nRanges[2];
        float fProgress;

        memset(nRanges, 0, sizeof(nRanges));
        fProgress = mode_coordinates[current_mode].alpha * 0.0078125f;

        if (current_mode == 1 && new_mode == 2) {
            nRanges[0] = mode_coordinates[new_mode].def[1].fromY;
            nRanges[1] = mode_coordinates[new_mode].def[1].toY;

            if (options.riff_scroll_v_h) {
                nShowBits |= 0x8000000;
                nHideBits |= 0x8000;
            }
        } else if (current_mode == 2 && new_mode == 1) {
            nRanges[0] = mode_coordinates[current_mode].def[1].toY;
            nRanges[1] = mode_coordinates[current_mode].def[1].fromY;

            if (options.riff_scroll_v_h) {
                nShowBits |= 0x8000000;
                nHideBits |= 0x8000;
            }
        } else if (current_mode == 2 && new_mode == 14) {
            nRanges[0] = mode_coordinates[new_mode].def[0].fromY;
            nRanges[1] = mode_coordinates[new_mode].def[0].toY;

            if (options.riff_scroll_v_h) {
                nShowBits |= 0x8000000;
            }
        } else if (current_mode == 14 && new_mode == 2) {
            nRanges[0] = mode_coordinates[current_mode].def[0].toY;
            nRanges[1] = mode_coordinates[current_mode].def[0].fromY;

            if (options.riff_scroll_v_h) {
                nShowBits |= 0x8000000;
            }
        }
        if (nRanges[0] != nRanges[1]) {
            g_fCurOffset[15][1] = nRanges[0] + (1.0f - fProgress) * (nRanges[1] - nRanges[0]);
        }
    } else if (current_mode == 2 && options.riff_scroll_v_h) {
        nShowBits |= 0x8000000;
        nHideBits |= 0x8000;
    } else if (current_mode == 7) {
        if (dotrackedit) {
            nShowBits |= 0x80;
        } else {
            if (options.riff_scroll_v_h == 0) {
                nShowBits |= 0x8000;
            }
            nShowBits |= 2;
        }
    }
    if (options.riff_scroll_v_h) {
        if ((current_mode == 2 && new_mode == 7) || (current_mode == 7 && new_mode == 2)
                || (current_mode == 7 && nPrevMode == 2)) {
            nShowBits |= 0x8000000;
            nHideBits |= 0x8000;
        }
    }

    if (new_mode) {
        if (current_mode == 1 && (new_mode == 3 || new_mode == 13)) {
            g_fCurOffset[5][1] = g_fCurOffset[7][1];
        } else if (new_mode == 1 && (current_mode == 3 || current_mode == 13)) {
            g_fCurOffset[5][1] = g_fCurOffset[7][1];
        }
    }
    if (current_mode != 3 || video_edit_mode != 696) {
        EUI_ShowInterface(~nHideBits & nShowBits);
    }

    if (current_mode == 7) {
        if (dotrackedit) {
            render_track_grids();
        } else {
            render_riff_grids();
        }
    } else {
        if (current_mode == 1 || new_mode == 1 || current_mode == 8 || new_mode == 8) {
            render_track_grids();
        }
        if (current_mode == 2 || new_mode == 2) {
            render_riff_grids();
        }
    }

    if (g_bModeTrans == 0) {
        FX_save_video_preview();
        process_sliders();
        BF_PrintAll(1);
        EUI_ShowDoughnut();
    }

    if (bClearModeTrans) {
        g_bModeTrans = 0;
    }
}

/*
================
modecontrol_initialise_scroll
================
*/
void modecontrol_initialise_scroll(int from_mode, int to_mode)
{
    mode_coordinates[new_mode].modecontrol_scrolling = 1;
    mode_coordinates[current_mode].modecontrol_scrolling = 2;

    mode_coordinates[new_mode].sinusoidal_position = 0.0f;
    mode_coordinates[current_mode].sinusoidal_position = 0.0f;
    mode_coordinates[new_mode].scroll_out_count = 0;
    mode_coordinates[current_mode].scroll_out_count = 0;

    if (to_mode == 17 || from_mode == 17) {
        mode_coordinates[new_mode].scroll_out_nr_frames = 72;
        mode_coordinates[current_mode].scroll_out_nr_frames = 72;
    } else {
        mode_coordinates[new_mode].scroll_out_nr_frames = 24;
        mode_coordinates[current_mode].scroll_out_nr_frames = 24;
    }
}

/*
================
modecontrol_change_mode

Changes to another mode if the present one can close. Returns 1 if it does
================
*/
int modecontrol_change_mode(int mode)
{
    if (mode_check_over_ride == 0) {
        if (mode_simple_fx[current_mode][mode] == 5) {
            scePrintf("WRONG MODE CHANGE current %d new %d !!\n", current_mode, mode);
            scePrintf("IF YOU GET THIS MESSAGE AND IT'S INCORRECT THEN THE mode_simple_fx\n");
            scePrintf("table needs to be corrected\n");
            scePrintf("for further details contact LEE\n");
            ASSERT(0);
        }
    }

    switch (mode_simple_fx[current_mode][mode]) {
    case 1:
        comms_play_vag(15);
        break;
    case 2:
        comms_play_vag(14);
        break;
    }

    if (current_mode == mode) {
        scePrintf("Failed to change mode - same mode\n");
        return 0;
    }

    if (IsQwertyActive()) {
        scePrintf("Failed to change mode - qwerty active\n");
        return 0;
    }

    if (current_doughnut) {
        scePrintf("Failed to change mode - doughnut active\n");
        return 0;
    }

    if (mode_functions[current_mode].can_close) {
        req_mode = mode;

        if (mode_functions[current_mode].can_close() == 1) {
            req_mode = 0;
            new_mode = mode;

            if (mode_coordinates[mode].immediate || mode_coordinates[current_mode].immediate
                    || modecontrol_need_trans(new_mode) || (current_mode == 14 && mode == 15)
                    || (current_mode == 15 && mode == 14)) {
                int i;

                mode_coordinates[current_mode].modecontrol_scrolling = 0;
                if (mode_functions[current_mode].close) {
                    mode_functions[current_mode].close();
                }
                mode_coordinates[new_mode].modecontrol_scrolling = 0;

                if (!modecontrol_need_trans(new_mode)) {
                    current_mode = new_mode;
                    new_mode = 0;

                    for (i = 0; i < 3; i++) {
                        g_fCurOffset[mode_elements[current_mode].nModels[i]][0] = 0.0f;
                        g_fCurOffset[mode_elements[current_mode].nModels[i]][1] = 0.0f;
                    }
                } else {
                    for (i = 0; i < 3; i++) {
                        g_fCurOffset[mode_elements[mode].nModels[i]][0] = 0.0f;
                        g_fCurOffset[mode_elements[mode].nModels[i]][1] = 0.0f;
                    }

                    current_mode2 = current_mode;
                    new_mode2 = new_mode;
                    new_mode = 0;
                    current_mode = 0;
                    g_bModeTrans = 1;
                    g_fTransAmt = 0.0f;
                }
            } else {
                Disable_Buttons(0);
                Disable_Buttons(1);
                modecontrol_initialise_scroll(current_mode, new_mode);
            }

            reset_undo_buffer();
            if (riffedit_copy_buffer) {
                destroy_copy_buffer(riffedit_copy_buffer);
                riffedit_copy_buffer = NULL;
            }
            if (trackedit_copy_buffer) {
                destroy_copy_buffer(trackedit_copy_buffer);
                trackedit_copy_buffer = NULL;
            }

            return 1;
        } else {
            scePrintf("Failed to change mode - can_close failed\n");
            return 0;
        }
    }

    scePrintf("Failed to change mode - can_close undefined\n");
    return 0;
}

/*
================
NewModeActive
================
*/
int NewModeActive(void)
{
    return new_mode;
}

/*
================
GetCurrentMode
================
*/
int GetCurrentMode(void)
{
    return current_mode;
}

/*
================
set_gamemode
================
*/
void set_gamemode(void *mode)
{
}

/*
================
get_gamemode
================
*/
void *get_gamemode(void)
{
    return NULL;
}

/*
================
set_prevmode
================
*/
void set_prevmode(void *mode)
{
}

/*
================
get_prevmode
================
*/
void *get_prevmode(void)
{
    return NULL;
}
