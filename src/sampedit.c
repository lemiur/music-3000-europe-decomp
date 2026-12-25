// sampedit.c -- the sample editor: a part of the instrument editor that shows the sample, with markers for the
// selection and the loop, and has 16 tools. It can also record from the USB sampler Positions are in samples (Samp
// space) or in 1/16 pixels on the screen (Slider space). sample_edit_mode: 0 nothing, 1 and 2 the markers must be drawn
// anew, 16 and 17 the start or end of the selection moves, 50 and 51 the start or end of the loop.

#include "common.h"

enum {
    SAMPLE_FUNCTION_TRIM = 0, SAMPLE_FUNCTION_DELETE = 1, SAMPLE_FUNCTION_NORMALIZE = 2, SAMPLE_FUNCTION_DCOFFSET = 3,
    SAMPLE_FUNCTION_VOLUME = 4, SAMPLE_FUNCTION_COMPRESS = 5, SAMPLE_FUNCTION_HIGHPASS = 6, SAMPLE_FUNCTION_LOWPASS = 7,
    SAMPLE_FUNCTION_BANDPASS = 8, SAMPLE_FUNCTION_REVERSE = 9, SAMPLE_FUNCTION_RESAMPLE = 10,
    SAMPLE_FUNCTION_TIMESTRETCH = 11, SAMPLE_FUNCTION_MIX = 12, SAMPLE_FUNCTION_REVERB = 13, SAMPLE_FUNCTION_DELAY = 14,
    SAMPLE_FUNCTION_CHORUS = 15, SAMPLE_FUNCTION_USBSAMPLE = 16, SAMPLE_FUNCTION_LAST_BOTTOM = 16,
    SAMPLE_FUNCTION_ZOOMIN = 17, SAMPLE_FUNCTION_ZOOMEXTENT = 18, SAMPLE_FUNCTION_ZOOMOUT = 19,
    SAMPLE_FUNCTION_COPY = 20, SAMPLE_FUNCTION_LOOPING = 21, SAMPLE_FUNCTION_NUM_FUNCS = 22,
    SAMPLE_FUNCTION_CDSAMPLE = 1000
};
enum {
    CDSAMP_BUTTON_PREV,
    CDSAMP_BUTTON_REW,
    CDSAMP_BUTTON_STOP,
    CDSAMP_BUTTON_PLAY,
    CDSAMP_BUTTON_RECORD,
    CDSAMP_BUTTON_FFWD,
    CDSAMP_BUTTON_NEXT,
    CDSAMP_BUTTON_SIZE
};

static void PF_Null(eSliderFuncParam i);
static void PF_NSliders(eSliderFuncParam nType);
static void PF_ReSample(eSliderFuncParam nType);
static void ShowEffectIcons(void);
static int GetSliderX(int nIdx);
static int ConvSampToSliderSpace(long nSampPos);
static void SampUSBClose(void);
static int SampMemInit(void);
static void SampMemClose(void);
static void SampFXApply(void);
static void SampFXCancel(void);
static void sample_edit_reset(int bResetSliders, int bUR);

static int g_nCurSampleRawInst = 0;
static short *g_pCurSampleRaw = NULL;
static int g_nZoomRepeat = 0;
static SPRITE_LIST *g_pSelectedSpr = NULL;
static LINE_LIST *g_pPlayline = NULL;
static sampdraw_t *g_pSampleDraw = NULL;
static int g_nSamplerType = 0;
static short *g_pSampData = NULL;
static int g_nSampData = 0;
static int g_nCurSampData = 0;
static int g_bSampRec = 0;
static eSampMode g_nSampMode = SAMP_MODE_NONE;
static icondata_t g_SampEditDataBot[SAMPLE_FUNCTION_NUM_FUNCS] = {
    { ICON_INST_TRIMON, ICON_INST_TRIMOFF, 334, 421, NULL, -1, 0, TOOL_TIP_0105 },
    { ICON_INST_DELETEON, ICON_INST_DELETEOFF, 359, 421, NULL, -1, 0, TOOL_TIP_0106 },
    { ICON_INST_NORMALIZEON, ICON_INST_NORMALIZEOFF, 384, 421, NULL, -1, 0, TOOL_TIP_0107 },
    { ICON_INST_DCOFFSETON, ICON_INST_DCOFFSETON, 409, 421, NULL, -1, 0, TOOL_TIP_0446 },
    { ICON_INST_VOLUMEON, ICON_INST_VOLUMEOFF, 434, 421, NULL, -1, 0, TOOL_TIP_0108 },
    { ICON_INST_COMPRESSON, ICON_INST_COMPRESSOFF, 459, 421, NULL, -1, 0, TOOL_TIP_0109 },
    { ICON_INST_HIGHPASSON, ICON_INST_HIGHPASSOFF, 484, 421, NULL, -1, 0, TOOL_TIP_0110 },
    { ICON_INST_LOWPASSON, ICON_INST_LOWPASSOFF, 509, 421, NULL, -1, 0, TOOL_TIP_0111 },
    { ICON_INST_BANDPASSON, ICON_INST_BANDPASSOFF, 334, 444, NULL, -1, 0, TOOL_TIP_0112 },
    { ICON_INST_REVERSEON, ICON_INST_REVERSEOFF, 359, 444, NULL, -1, 0, TOOL_TIP_0113 },
    { ICON_INST_RESAMPLEON, ICON_INST_RESAMPLEOFF, 384, 444, NULL, -1, 0, TOOL_TIP_0114 },
    { ICON_INST_TIMESTRETCHON, ICON_INST_TIMESTRETCHOFF, 409, 444, NULL, -1, 0, TOOL_TIP_0115 },
    { ICON_INST_MIXON, ICON_INST_MIXOFF, 434, 444, NULL, -1, 0, TOOL_TIP_0116 },
    { ICON_INST_REVERBON, ICON_INST_REVERBOFF, 459, 444, NULL, -1, 0, TOOL_TIP_0117 },
    { ICON_INST_DELAYON, ICON_INST_DELAYOFF, 484, 444, NULL, -1, 0, TOOL_TIP_0118 },
    { ICON_INST_CHORUSON, ICON_INST_CHORUSOFF, 509, 444, NULL, -1, 0, TOOL_TIP_0119 },
    { ICON_SAMPEDIT_USB_ON, ICON_SAMPEDIT_USB_OFF, 549, 421, NULL, -1, 0, TOOL_TIP_0125 },
    { ICON_INST_ZOOMIN, -1, 239, 273, NULL, -1, 0, TOOL_TIP_0121 },
    { ICON_INST_ZOOMEXTENTS, -1, 239, 292, NULL, -1, 0, TOOL_TIP_0122 },
    { ICON_INST_ZOOMOUT, -1, 239, 310, NULL, -1, 0, TOOL_TIP_0123 },
    { ICON_SAMPEDIT_COPY, -1, 498, 277, NULL, -1, 0, TOOL_TIP_0126 },
    { ICON_ENV_LOOPING, ICON_ENV_NOT_LOOPING, 498, 305, NULL, -1, 0, TOOL_TIP_0127 }
};
static icondata_t g_SampEditDataMarkers[] = {
    { ICON_INST_STARTEXTENT, -1, 0, 245, NULL, -1, 0, TOOL_TIP_0128 },
    { _ICON_INST_STARTENDBLOB, -1, 0, 245, NULL, -1, 0, -1 },
    { ICON_INST_POINTER1, -1, 0, 242, NULL, -1, 0, -1 },
    { ICON_INST_POINTER2, -1, 0, 287, NULL, -1, 0, -1 },
    { ICON_INST_POINTER3, -1, 0, 332, NULL, -1, 0, -1 },
    { ICON_INST_ENDEXTENT, -1, 0, 345, NULL, -1, 0, TOOL_TIP_0132 },
    { _ICON_INST_STARTENDBLOB, -1, 0, 345, NULL, -1, 0, -1 },
    { ICON_INST_POINTER1, -1, 0, 242, NULL, -1, 2, -1 },
    { ICON_INST_POINTER2, -1, 0, 287, NULL, -1, 2, -1 },
    { ICON_INST_POINTER3, -1, 0, 332, NULL, -1, 2, -1 },
    { ICON_INST_STARTLOOP, -1, 0, 259, NULL, -1, 0, TOOL_TIP_0136 },
    { ICON_INST_STARTENDBLOB, -1, 0, 259, NULL, -1, 0, -1 },
    { ICON_INST_POINTER1, -1, 0, 242, NULL, -1, 0, -1 },
    { ICON_INST_POINTER2, -1, 0, 287, NULL, -1, 0, -1 },
    { ICON_INST_POINTER3, -1, 0, 332, NULL, -1, 0, -1 },
    { ICON_INST_ENDLOOP, -1, 0, 326, NULL, -1, 0, TOOL_TIP_0140 },
    { ICON_INST_STARTENDBLOB, -1, 0, 326, NULL, -1, 0, -1 },
    { ICON_INST_POINTER1, -1, 0, 242, NULL, -1, 2, -1 },
    { ICON_INST_POINTER2, -1, 0, 287, NULL, -1, 2, -1 },
    { ICON_INST_POINTER3, -1, 0, 332, NULL, -1, 2, -1 }
};
icondata_t g_SampEditDataGraphInfo[8] = {
    { ICON_INST_LOOP_START, -1, 515, 240, NULL, -1, 0, TOOL_TIP_0144 },
    { ICON_INST_LOOP_END, -1, 521, 253, NULL, -1, 0, TOOL_TIP_0145 },
    { ICON_INST_LOOP_SIZE, -1, 525, 266, NULL, -1, 0, TOOL_TIP_0146 },
    { ICON_INST_ZOOM_START, -1, 525, 279, NULL, -1, 0, TOOL_TIP_0147 },
    { ICON_INST_ZOOM_END, -1, 525, 292, NULL, -1, 0, TOOL_TIP_0148 },
    { ICON_INST_AREA_START, -1, 525, 305, NULL, -1, 0, TOOL_TIP_0149 },
    { ICON_INST_AREA_END, -1, 525, 318, NULL, -1, 0, TOOL_TIP_0150 },
    { ICON_INST_AREA_SIZE, -1, 522, 331, NULL, -1, 0, TOOL_TIP_0151 }
};
static icondata_t g_SampUSBSamp[] = { { ICON_SAMPLE_RECORD_ON, ICON_SAMPLE_RECORD_OFF, 356, 432, NULL, -1, 0, 471 } };
static icondata_t g_SampEditCurTool = { -1, -1, 234, 418, NULL, -1, 4, 0 };
SAMPLE g_OrigSamp;
int g_bOrigLoop;
static int g_nLoopSlider[2];
static int sample_edit_window_x1;
static int sample_edit_window_y1;
static int sample_edit_window_x2;
static int sample_edit_window_y2;
static int sample_edit_window_w;
static int sample_edit_window_h;
static int g_nURAreaSlider[2];
static int g_nURLoopSlider[2];
static int g_nURSample;
static int g_nCurSampleRaw;
static int sample_edit_mode;
static int sample_zoom_mode;
static int view_window_start;
static int view_window_end;
static int view_window_size;
static int g_nCurrentFunction;
static int g_nYOffs;
static int g_nLastX;
static int g_nMarkerRepeat;
static int g_nAreaSlider[2];
static int g_nSliderRendOffs[2];
static int g_bDoWithinArea;
static int g_bSampPlaying;
static int g_bSampleLoop;
static int g_nOldLoop[2];
static int g_nOldLen;
static int g_SampTimes[7];
static int g_nScrollId[3];
static int g_nScrollAmt[3];
static int g_nPrintAmt[3];
static int g_nScrollAmtUR[3];

/*
================
PF_Null
================
*/
static void PF_Null(eSliderFuncParam i)
{
}

static sliders_t g_Sliders[17] = {
    { PF_Null, 0, { { 0 } }, { 0 }, { 0 } },
    { PF_Null, 0, { { 0 } }, { 0 }, { 0 } },
    { PF_Null, 0, { { 0 } }, { 0 }, { 0 } },
    { PF_Null, 0, { { 0 } }, { 0 }, { 0 } },
    { PF_NSliders, 1, { { 0, 200 } }, { 644 }, { 476 } },
    {
        PF_NSliders, 2, {
            { 0, 100 },
            { 2, 100 }
        }, { 645, 646 }, { 477, 478 }
    },
    {
        PF_NSliders, 2, {
            { 0, 2000 },
            { 0, 100 }
        }, { 647, 648 }, { 479, 480 }
    },
    {
        PF_NSliders, 2, {
            { 0, 2000 },
            { 0, 100 }
        }, { 647, 648 }, { 479, 480 }
    },
    {
        PF_NSliders, 2, {
            { 0, 2000 },
            { 1, 100 }
        }, { 647, 671 }, { 479, 489 }
    },
    { PF_Null, 0, { { 0 } }, { 0 }, { 0 } },
    { PF_ReSample, 1, { { 0, 3 } }, { 649 }, { 481 } },
    { PF_NSliders, 1, { { -50, 50 } }, { 650 }, { 482 } },
    {
        PF_NSliders, 2, {
            { 0, 100 },
            { 0, 100 }
        }, { 651, 652 }, { 483, 484 }
    },
    {
        PF_NSliders, 2, {
            { 10, 100 },
            { 0, 100 }
        }, { 653, 646 }, { 485, 478 }
    },
    {
        PF_NSliders, 2, {
            { 0, 100 },
            { 1, 100 }
        }, { 657, 654 }, { 478, 486 }
    },
    {
        PF_NSliders, 3, {
            { -100, 100 },
            { 1, 100 },
            { 0, 100 }
        },
        { 657, 655, 656 }, { 478, 487, 488 }
    }
};

static icondata_t g_InstEditSlider[9] = {
    { ICON_INST_SCROLLARROWLEFT, -1, 340, 418, NULL, -1, 0, TOOL_TIP_0152 },
    { ICON_INST_SCROLLBLOB, -1, -1, 418, NULL, -1, 0, TOOL_TIP_0153 },
    { ICON_INST_SCROLLARROWRIGHT, -1, 415, 418, NULL, -1, 0, TOOL_TIP_0154 },
    { ICON_INST_SCROLLARROWLEFT, -1, 430, 418, NULL, -1, 0, TOOL_TIP_0155 },
    { ICON_INST_SCROLLBLOB, -1, -1, 418, NULL, -1, 0, TOOL_TIP_0156 },
    { ICON_INST_SCROLLARROWRIGHT, -1, 505, 418, NULL, -1, 0, TOOL_TIP_0157 },
    { ICON_INST_SCROLLARROWLEFT, -1, 520, 418, NULL, -1, 0, TOOL_TIP_0158 },
    { ICON_INST_SCROLLBLOB, -1, -1, 418, NULL, -1, 0, TOOL_TIP_0159 },
    { ICON_INST_SCROLLARROWRIGHT, -1, 595, 418, NULL, -1, 0, TOOL_TIP_0160 }
};

/*
================
doingbigbutton
================
*/
int doingbigbutton(void)
{
    return g_nCurrentFunction != -1;
}

/*
================
getsliderdata
================
*/
void getsliderdata(int whichone, SLIDERDATA *sd)
{
    int index = 0;
    icondata_t *icon;

    switch (whichone) {
    case 0:
        index = 0;
        break;
    case 2:
        index = 10;
        break;
    default:
        scePrintf("Give up and go home\n");
        while (1) {
        }
        break;
    }
    sd->x = GetSliderX(index);
    icon = &g_SampEditDataMarkers[index];
    sd->y = icon->nPosY;
    sd->w = icon->pButton->width >> 4;
    sd->h = icon->pButton->height >> 4;
}

/*
================
get_zoom_button

The tutorial points at these buttons
================
*/
BUTTON *get_zoom_button(void)
{
    return g_SampEditDataBot[SAMPLE_FUNCTION_ZOOMEXTENT].pButton;
}

/*
================
get_loop_button
================
*/
BUTTON *get_loop_button(void)
{
    return g_SampEditDataBot[SAMPLE_FUNCTION_LOOPING].pButton;
}

/*
================
get_semaximize_button
================
*/
BUTTON *get_semaximize_button(void)
{
    return g_SampEditDataBot[SAMPLE_FUNCTION_NORMALIZE].pButton;
}

/*
================
get_tool_button
================
*/
BUTTON *get_tool_button(void)
{
    return g_SampEditCurTool.pButton;
}

/*
================
SampSliderUR
================
*/
static int SampSliderUR(int a, int b, int c, int d, int e, int f)
{
    int i;
    int nScrollAmtTemp[3];

    memcpy(nScrollAmtTemp, g_nScrollAmt, sizeof(nScrollAmtTemp));
    memcpy(g_nScrollAmt, g_nScrollAmtUR, sizeof(g_nScrollAmt));
    memcpy(g_nScrollAmtUR, nScrollAmtTemp, sizeof(g_nScrollAmtUR));

    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, SampSliderUR, NULL, NULL, NULL);

    for (i = 0; i < 3; i++) {
        if (g_nScrollId[i] >= 0) {
            set_slider_value(g_nScrollId[i], g_nScrollAmt[i]);
        }
    }
    return 1;
}

/*
================
InitSliders

The first values of a tool's sliders
================
*/
static void InitSliders(void)
{
    if (g_nCurrentFunction == SAMPLE_FUNCTION_RESAMPLE) {
        switch (sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].recorded_rate / 1000) {
        case 48:
            g_nScrollAmt[0] = 3;
            break;
        case 24:
            g_nScrollAmt[0] = 2;
            break;
        case 12:
            g_nScrollAmt[0] = 1;
            break;
        case 6:
            g_nScrollAmt[0] = 0;
            break;
        default:
            ASSERT(0);
        }
        return;
    }
    if (g_nCurrentFunction == SAMPLE_FUNCTION_VOLUME) {
        g_nScrollAmt[0] = 100;
    } else if (g_nCurrentFunction == SAMPLE_FUNCTION_TIMESTRETCH) {
        g_nScrollAmt[0] = 0;
    } else if (g_nCurrentFunction == SAMPLE_FUNCTION_LOWPASS || g_nCurrentFunction == SAMPLE_FUNCTION_HIGHPASS) {
        g_nScrollAmt[0] = g_Sliders[g_nCurrentFunction].nMinMax[0][1];
        g_nScrollAmt[1] = g_Sliders[g_nCurrentFunction].nMinMax[0][0];
    } else {
        int i;

        for (i = 0; i < g_Sliders[g_nCurrentFunction].nNumSliders; i++) {
            g_nScrollAmt[i] = g_Sliders[g_nCurrentFunction].nMinMax[i][1];
        }
    }
}

/*
================
Show1Slider
================
*/
static void Show1Slider(int nWhichSlider, char *pText)
{
    BF_FntPrintCentre(pText, g_InstEditSlider[nWhichSlider * 3].nPosX + 9, g_InstEditSlider[nWhichSlider * 3 + 2].nPosX,
            435, 2702, 0x80FFFFFF, FONT_SIZE_NORM);

    BF_FntPrintCentre(language[g_Sliders[g_nCurrentFunction].nInfo[nWhichSlider]].string,
            g_InstEditSlider[nWhichSlider * 3].nPosX + 9, g_InstEditSlider[nWhichSlider * 3 + 2].nPosX, 450, 2702,
            0x80FFFFFF, FONT_SIZE_NORM);
}

/*
================
PF_NSliders

Shows the values of a tool's sliders with their units: Hz for the filters, milliseconds, or percent
================
*/
static void PF_NSliders(eSliderFuncParam nType)
{
    int i;

    if (nType == SLIDER_FUNC_INIT) {
        InitSliders();
    } else if (nType == SLIDER_FUNC_RUN) {
        char Buffer[16];

        for (i = 0; i < g_Sliders[g_nCurrentFunction].nNumSliders; i++) {
            char *pFormat;
            int nPrintAmt;

            pFormat = NULL;
            nPrintAmt = -1;

            if (i == 0) {
                switch (g_nCurrentFunction) {
                case SAMPLE_FUNCTION_HIGHPASS:
                case SAMPLE_FUNCTION_LOWPASS:
                case SAMPLE_FUNCTION_BANDPASS:
                    nPrintAmt = g_nScrollAmt[i]
                            * sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].recorded_rate
                            / 4000;
                    if (nPrintAmt >= 11) {
                        nPrintAmt -= nPrintAmt % 10;
                    }
                    pFormat = "%dHz";
                    break;
                }
            } else if (i == 1) {
                switch (g_nCurrentFunction) {
                case SAMPLE_FUNCTION_DELAY:
                    nPrintAmt = g_nScrollAmt[i] * 10;
                    pFormat = "%dms";
                    break;
                case SAMPLE_FUNCTION_COMPRESS:
                    pFormat = "%d:1";
                    break;
                case SAMPLE_FUNCTION_CHORUS:
                    pFormat = "%dms";
                    break;
                }
            } else if (i == 2) {
                switch (g_nCurrentFunction) {
                case SAMPLE_FUNCTION_CHORUS:
                    nPrintAmt = g_nScrollAmt[i] * 30;
                    pFormat = "%dms";
                    break;
                }
            }
            if (!pFormat) {
                pFormat = "%d%%";
            }
            if (nPrintAmt < 0) {
                nPrintAmt = g_nScrollAmt[i];
            }
            sprintf(Buffer, pFormat, g_nPrintAmt[i] = nPrintAmt);
            Show1Slider(i, Buffer);
        }
    }
}

/*
================
PF_ReSample
================
*/
static void PF_ReSample(eSliderFuncParam nType)
{
    if (nType == SLIDER_FUNC_INIT) {
        InitSliders();
    } else if (nType == SLIDER_FUNC_RUN) {
        static const int nLookUp[4] = { 6, 12, 24, 48 };
        char Buffer[16];

        sprintf(Buffer, "%dkHz", g_nPrintAmt[0] = nLookUp[g_nScrollAmt[0]]);
        Show1Slider(0, Buffer);
    }
}

/*
================
SliderCB0
================
*/
static void SliderCB0(int nValue)
{
    g_nScrollAmt[0] = nValue;
}

/*
================
SliderCB1
================
*/
static void SliderCB1(int nValue)
{
    g_nScrollAmt[1] = nValue;
}

/*
================
SliderCB2
================
*/
static void SliderCB2(int nValue)
{
    g_nScrollAmt[2] = nValue;
}

/*
================
SampleUR_UnUseSampMem

The undo buffer no longer needs the old sample
================
*/
static int SampleUR_UnUseSampMem(int a, int b, int c, int d, int e, int f)
{
    if (!--g_nCurSampleRawInst) {
        if (!SampleUsed(g_nURSample)) {
            free_sample(g_nURSample);
        }
        g_nURSample = 0;
    }

    return 1;
}

/*
================
SampleUR_UseSampMem
================
*/
static int SampleUR_UseSampMem(int a, int b, int c, int d, int e, int f)
{
    g_nCurSampleRawInst++;

    return 1;
}

/*
================
PutSampleIntoInst

Gives another sample to all instruments that use this one
================
*/
static void PutSampleIntoInst(int nOldSamp, int nNewSamp)
{
    int i;

    for (i = 0; i < 500; i++) {
        if (instrument_ptr[i]) {
            if (instrument_ptr[i]->key_assign.sample_nr == nOldSamp) {
                instrument_ptr[i]->key_assign.sample_nr = nNewSamp;
            }
        }
    }
}

/*
================
SampleUR

Undoes or repeats a change: exchanges the sample, the selection and the loop with the ones that were kept
================
*/
static int SampleUR(int a, int b, int c, int d, int e, int f)
{
    int nIdx;
    char Buffer[64];

    ASSERT(sample_ptr[g_nURSample].alloc_location);
    {
        int nTemp;
        nTemp = instrument_ptr[current_instrument_nr]->key_assign.sample_nr;
        PutSampleIntoInst(instrument_ptr[current_instrument_nr]->key_assign.sample_nr, g_nURSample);
        g_nURSample = nTemp;
    }

    SWAP(g_nAreaSlider[0], g_nURAreaSlider[0]);
    SWAP(g_nAreaSlider[1], g_nURAreaSlider[1]);
    SWAP(g_nLoopSlider[0], g_nURLoopSlider[0]);
    SWAP(g_nLoopSlider[1], g_nURLoopSlider[1]);

    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, SampleUR, NULL, SampleUR_UseSampMem, SampleUR_UnUseSampMem);

    sample_edit_reset(1, 1);
    sample_edit_update_line_list();

    nIdx = find_palette_item(sample_palette, (void *) g_nURSample);
    ASSERT(nIdx >= 0);
    strcpy(Buffer, get_palette_item_text(sample_palette, nIdx));

    remove_item_from_palette(sample_palette, nIdx);
    add_item_to_palette(sample_palette, Buffer, (void *) instrument_ptr[current_instrument_nr]->key_assign.sample_nr);
    refresh_palette_list();

    return 1;
}

/*
================
CurToolClick

Applies the chosen tool to the selection. The result is a new sample, the old one stays for undo
================
*/
static void CurToolClick(BUTTON *pButton)
{
    SE_RETURN RetVals;
    short *pRet = NULL;
    int nXPassValue;
    int nNewSamp;
    int nCurSamp;
    int nOldSampLen;

    nCurSamp = instrument_ptr[current_instrument_nr]->key_assign.sample_nr;
    nOldSampLen = sample_ptr[nCurSamp].length;

    if (g_nCurrentFunction == SAMPLE_FUNCTION_HIGHPASS || g_nCurrentFunction == SAMPLE_FUNCTION_LOWPASS
            || g_nCurrentFunction == SAMPLE_FUNCTION_BANDPASS) {
        int nRange;
        int nParam2;

        nRange = MIN(g_nPrintAmt[0], sample_ptr[nCurSamp].recorded_rate / 2 - g_nPrintAmt[0]);
        nParam2 = g_nCurrentFunction == SAMPLE_FUNCTION_LOWPASS ? 100 - g_nPrintAmt[1] : g_nPrintAmt[1];

        ASSERT(nRange >= 0);
        nXPassValue = nRange * nParam2 / 100;
    }

    if (sample_ptr[nCurSamp].length == 0) {
        ShowEffectIcons();
    } else {
        switch (g_nCurrentFunction) {
        case SAMPLE_FUNCTION_TRIM:
            pRet = SE_trim_sample(&RetVals, sample_ptr[nCurSamp].location, g_nAreaSlider[0], g_nAreaSlider[1]);
            break;
        case SAMPLE_FUNCTION_DELETE:
            pRet = SE_delete_from_sample(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length,
                    g_nAreaSlider[0], g_nAreaSlider[1]);
            break;
        case SAMPLE_FUNCTION_NORMALIZE:
            pRet = SE_normalise(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length, g_nAreaSlider[0],
                    g_nAreaSlider[1]);
            break;
        case SAMPLE_FUNCTION_DCOFFSET:
            pRet = SE_dc_offset(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length, g_nAreaSlider[0],
                    g_nAreaSlider[1]);
            break;
        case SAMPLE_FUNCTION_REVERSE:
            pRet = SE_reverse(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length, g_nAreaSlider[0],
                    g_nAreaSlider[1]);
            break;
        case SAMPLE_FUNCTION_VOLUME:
            pRet = SE_volume(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length, g_nAreaSlider[0],
                    g_nAreaSlider[1], g_nPrintAmt[0]);
            break;
        case SAMPLE_FUNCTION_TIMESTRETCH:
            pRet = SE_timestretch(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length,
                    g_nAreaSlider[0], g_nAreaSlider[1], g_nPrintAmt[0]);
            break;
        case SAMPLE_FUNCTION_COMPRESS:
            pRet = SE_compress(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length, g_nAreaSlider[0],
                    g_nAreaSlider[1], g_nPrintAmt[0], g_nPrintAmt[1]);
            break;
        case SAMPLE_FUNCTION_REVERB:
            pRet = SE_reverb(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length, g_nAreaSlider[0],
                    g_nAreaSlider[1], g_nPrintAmt[0], g_nPrintAmt[1]);
            break;
        case SAMPLE_FUNCTION_HIGHPASS:
            pRet = SE_high_pass_filter(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length,
                    g_nAreaSlider[0], g_nAreaSlider[1], g_nPrintAmt[0], sample_ptr[nCurSamp].recorded_rate,
                    nXPassValue);
            break;
        case SAMPLE_FUNCTION_LOWPASS:
            pRet = SE_low_pass_filter(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length,
                    g_nAreaSlider[0], g_nAreaSlider[1], g_nPrintAmt[0], sample_ptr[nCurSamp].recorded_rate,
                    nXPassValue);
            break;
        case SAMPLE_FUNCTION_BANDPASS:
            pRet = SE_band_pass_filter(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length,
                    g_nAreaSlider[0], g_nAreaSlider[1], g_nPrintAmt[0], sample_ptr[nCurSamp].recorded_rate,
                    nXPassValue);
            break;
        case SAMPLE_FUNCTION_DELAY:
            pRet = SE_delay(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length, g_nAreaSlider[0],
                    g_nAreaSlider[1], sample_ptr[nCurSamp].recorded_rate, g_nPrintAmt[1], g_nPrintAmt[0]);
            break;
        case SAMPLE_FUNCTION_RESAMPLE:
            pRet = SE_resample(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length,
                    sample_ptr[nCurSamp].recorded_rate, g_nPrintAmt[0] * 1000);
            break;
        case SAMPLE_FUNCTION_CHORUS:
            pRet = SE_chorus(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length, g_nAreaSlider[0],
                    g_nAreaSlider[1], sample_ptr[nCurSamp].recorded_rate, g_nPrintAmt[0], g_nPrintAmt[2],
                    g_nPrintAmt[1] * sample_ptr[nCurSamp].recorded_rate / 100);
            break;
        case SAMPLE_FUNCTION_MIX:
            if (g_pCurSampleRaw) {
                int nSize;

                nSize = g_nCurSampleRaw;

                nSize = (unsigned int) ((g_nAreaSlider[1] - g_nAreaSlider[0]) * 2) > nSize ? nSize
                        : (g_nAreaSlider[1] - g_nAreaSlider[0]) * 2;
                nSize = sample_ptr[nCurSamp].length * 2 > nSize ? nSize : sample_ptr[nCurSamp].length * 2;

                pRet = SE_mix(&RetVals, sample_ptr[nCurSamp].location, sample_ptr[nCurSamp].length, g_nAreaSlider[0],
                        g_pCurSampleRaw, nSize, g_nPrintAmt[0], g_nPrintAmt[1]);
            } else {
                scePrintf("Nothing in mix buffer\n");
                ShowEffectIcons();
                return;
            }

            break;
        default:
            scePrintf("Bad drop through @ %s, %d\n", "sampedit.c", 870);
            ShowEffectIcons();
            return;
        }

        nNewSamp = new_sample();
        if (nNewSamp == 0) {
            NMF_free(pRet);
            RetVals.sample = NULL;
            pRet = NULL;
            RetVals.length = 0;
        }

        if (pRet) {
            int nIdx;
            char Buffer[64];

            NMF_update_ptr(RetVals.sample, &RetVals);

            reset_undo_buffer();
            memcpy(g_nURAreaSlider, g_nAreaSlider, sizeof(g_nURAreaSlider));
            memcpy(g_nURLoopSlider, g_nLoopSlider, sizeof(g_nURLoopSlider));

            g_nCurSampleRawInst = 0;
            g_nURSample = instrument_ptr[current_instrument_nr]->key_assign.sample_nr;

            PutSampleIntoInst(instrument_ptr[current_instrument_nr]->key_assign.sample_nr, nNewSamp);

            undoredo_add_item(2, 0, 0, 0, 0, 0, 0, SampleUR, NULL, SampleUR_UseSampMem, SampleUR_UnUseSampMem);

            sample_ptr[nNewSamp] = sample_ptr[g_nURSample];

            sample_ptr[nNewSamp].alloc_location = RetVals.sample;
            sample_ptr[nNewSamp].location = RetVals.sample;
            sample_ptr[nNewSamp].length = RetVals.length / 2U;
            sample_ptr[nNewSamp].modified = 1;

            NMF_update_ptr(sample_ptr[nNewSamp].alloc_location, &sample_ptr[nNewSamp]);

            if (g_nCurrentFunction == SAMPLE_FUNCTION_RESAMPLE) {
                g_nAreaSlider[0] = g_nAreaSlider[0] * g_nPrintAmt[0] / (sample_ptr[nNewSamp].recorded_rate / 1000);
                g_nAreaSlider[1] = g_nAreaSlider[1] * g_nPrintAmt[0] / (sample_ptr[nNewSamp].recorded_rate / 1000);

                g_nLoopSlider[0] = g_nLoopSlider[0] * g_nPrintAmt[0] / (sample_ptr[nNewSamp].recorded_rate / 1000);
                g_nLoopSlider[1] = g_nLoopSlider[1] * g_nPrintAmt[0] / (sample_ptr[nNewSamp].recorded_rate / 1000);

                sample_ptr[nNewSamp].loop_start = sample_ptr[nNewSamp].loop_start * g_nPrintAmt[0]
                        / (sample_ptr[nNewSamp].recorded_rate / 1000);
                sample_ptr[nNewSamp].loop_end = sample_ptr[nNewSamp].loop_end * g_nPrintAmt[0]
                        / (sample_ptr[nNewSamp].recorded_rate / 1000);

                sample_ptr[nNewSamp].recorded_rate = g_nPrintAmt[0] * 1000;
                sample_edit_reset(0, 0);
            } else if (nOldSampLen == sample_ptr[nNewSamp].length) {
                sample_edit_reset(0, 0);
            } else {
                sample_ptr[nNewSamp].loop_start = sample_ptr[nNewSamp].loop_end = sample_ptr[nNewSamp].length - 1;
                sample_edit_reset(1, 0);
            }

            nIdx = find_palette_item(sample_palette, (void *) g_nURSample);
            ASSERT(nIdx >= 0);
            strcpy(Buffer, get_palette_item_text(sample_palette, nIdx));

            remove_item_from_palette(sample_palette, nIdx);
            add_item_to_palette(sample_palette, Buffer,
                    (void *) instrument_ptr[current_instrument_nr]->key_assign.sample_nr);
            refresh_palette_list();

            check_sample_lengths();
            sample_edit_update_line_list();

            ASSERT(nNewSamp == instrument_ptr[current_instrument_nr]->key_assign.sample_nr);
        } else {
            Create_Message2(0, LANG_HUMA_OUT_OF_MEM, 1, 1, 0, NULL, NULL);
        }

        ShowEffectIcons();
    }
}

/*
================
HideEffectIcons

Chooses a tool: removes the icons, then asks for confirmation or shows the tool's sliders
================
*/
static void HideEffectIcons(int nFunc)
{
    int i;
    int nDims[2];

    if (nFunc == SAMPLE_FUNCTION_MIX && !g_pCurSampleRaw) {
        comms_play_vag(0);
    } else {
        for (i = 0; i < 17; i++) {
            BF_IconUnPrint(&g_SampEditDataBot[i].nIdx);
        }

        *controller1.ONaction_btn = 0;
        g_nCurrentFunction = nFunc;

        if (nFunc == SAMPLE_FUNCTION_TRIM || nFunc == SAMPLE_FUNCTION_DELETE || nFunc == SAMPLE_FUNCTION_NORMALIZE
                || nFunc == SAMPLE_FUNCTION_DCOFFSET || nFunc == SAMPLE_FUNCTION_REVERSE) {
            allow_message_cancel = 0;
            Create_Message2(1, APPLY_CHANGES, 1, 1, 1, SampFXApply, SampFXCancel);
        } else if (nFunc >= 0) {
            g_SampEditCurTool.nIdx = BF_IconPrint(g_SampEditDataBot[nFunc].nIconOn, g_SampEditCurTool.nPosX,
                    g_SampEditCurTool.nPosY, 2701, 0x80FFDF28, g_SampEditCurTool.nFlipType);

            if (!g_SampEditCurTool.pButton) {
                BF_IconGetSize(g_SampEditDataBot[SAMPLE_FUNCTION_TRIM].nIconOn, nDims, &nDims[1]);

                nDims[0] <<= 1;
                nDims[1] <<= 1;

                g_SampEditCurTool.pButton = Create_Button(g_SampEditCurTool.nPosX, g_SampEditCurTool.nPosY, nDims[0],
                        nDims[1], CurToolClick, NULL, NULL, NULL, 1, NULL, TOOL_TIP_0104);
            }

            g_Sliders[g_nCurrentFunction].pFunc(SLIDER_FUNC_INIT);

            for (i = 0; i < g_Sliders[nFunc].nNumSliders; i++) {
                void (*pFunc)();

                if (i == 0) {
                    pFunc = SliderCB0;
                } else if (i == 1) {
                    pFunc = SliderCB1;
                } else if (i == 2) {
                    pFunc = SliderCB2;
                }
                g_nScrollId[i] = create_slider(g_InstEditSlider[i * 3].nPosX, g_InstEditSlider[i * 3].nPosY,
                        g_InstEditSlider[i * 3 + 2].nPosX, g_InstEditSlider[i * 3].nPosY, 2701, 0,
                        g_Sliders[g_nCurrentFunction].nMinMax[i][0], g_Sliders[g_nCurrentFunction].nMinMax[i][1],
                        g_nScrollAmt[i], pFunc, g_InstEditSlider[i * 3].nIconOn, g_InstEditSlider[i * 3].tooltip,
                        g_InstEditSlider[i * 3 + 2].nIconOn, g_InstEditSlider[i * 3 + 2].tooltip,
                        g_InstEditSlider[i * 3 + 1].nIconOn, g_Sliders[g_nCurrentFunction].nSliderTip[i], 0);
            }

            for (; i < 3; i++) {
                g_nScrollId[i] = -1;
            }
            reset_undo_buffer();
            memcpy(g_nScrollAmtUR, g_nScrollAmt, sizeof(g_nScrollAmtUR));
            undoredo_add_item(2, 0, 0, 0, 0, 0, 0, SampSliderUR, NULL, NULL, NULL);

            set_pointer_bounds(3424, 6528, 9792, 7616);
        }
    }
}

/*
================
ShowEffectIcons
================
*/
static void ShowEffectIcons(void)
{
    int i;

    for (i = 0; i < 17; i++) {
        g_SampEditDataBot[i].nIdx = BF_IconPrint(g_SampEditDataBot[i].nIconOn, g_SampEditDataBot[i].nPosX,
                g_SampEditDataBot[i].nPosY, 2700, 0x80FFDF28, g_SampEditDataBot[i].nFlipType);
    }

    BF_IconUnPrint(&g_SampEditCurTool.nIdx);
    Destroy_Button(g_SampEditCurTool.pButton);
    g_SampEditCurTool.pButton = NULL;

    for (i = 0; i < 3; i++) {
        destroy_slider(&g_nScrollId[i]);
    }
    g_nCurrentFunction = -1;
    set_pointer_bounds_to_default();
}

/*
================
ResetLoopIcon
================
*/
static void ResetLoopIcon(void)
{
    if (g_bSampleLoop) {
        BF_IconEditIcon(g_SampEditDataBot[SAMPLE_FUNCTION_LOOPING].nIdx,
                g_SampEditDataBot[SAMPLE_FUNCTION_LOOPING].nIconOn);
    } else {
        BF_IconEditIcon(g_SampEditDataBot[SAMPLE_FUNCTION_LOOPING].nIdx,
                g_SampEditDataBot[SAMPLE_FUNCTION_LOOPING].nIconOff);
    }
}

/*
================
get_sample_edit_button_index
================
*/
static int get_sample_edit_button_index(struct _BUTTON_ *btn)
{
    int i;

    for (i = 0; i < SAMPLE_FUNCTION_NUM_FUNCS; i++) {
        if (g_SampEditDataBot[i].pButton == btn) {
            return i;
        }
    }
    return -1;
}

/*
================
GetSliderX

Where a marker's icon is. Markers 0 to 9 are the selection, 10 to 19 the loop, five icons for each end
================
*/
static int GetSliderX(int nIdx)
{
    int j;
    int *pSrc;
    int nCurX;
    int nWidth;

    if (nIdx < 10) {
        pSrc = g_nAreaSlider;
        j = nIdx;
    } else {
        pSrc = g_nLoopSlider;
        j = nIdx - 10;
    }

    if (j < 5) {
        nCurX = (ConvSampToSliderSpace(*pSrc) >> 4) + g_nSliderRendOffs[0];
    } else {
        nCurX = (ConvSampToSliderSpace(pSrc[1]) >> 4) + g_nSliderRendOffs[1];
    }
    if (g_SampEditDataMarkers[nIdx].nIconOn == ICON_INST_ENDEXTENT
            || g_SampEditDataMarkers[nIdx - 1].nIconOn == ICON_INST_ENDEXTENT) {
        BF_IconGetSize(ICON_INST_ENDEXTENT, &nWidth, NULL);
        nCurX -= nWidth >> 1;

        if (g_SampEditDataMarkers[nIdx].nIconOn == ICON_INST_STARTENDBLOB) {
            nCurX++;
        }
    } else if (g_SampEditDataMarkers[nIdx].nIconOn == ICON_INST_ENDLOOP
            || g_SampEditDataMarkers[nIdx - 1].nIconOn == ICON_INST_ENDLOOP) {
        BF_IconGetSize(ICON_INST_ENDLOOP, &nWidth, NULL);
        nCurX -= nWidth >> 1;

        if (g_SampEditDataMarkers[nIdx].nIconOn == ICON_INST_STARTENDBLOB) {
            nCurX++;
        }
    }
    return nCurX;
}

/*
================
GetSliderColour
================
*/
static unsigned int GetSliderColour(int nIdx, int nAlpha)
{
    unsigned int nColour;

    if (nIdx < 10) {
        nColour = (nAlpha << 24) | 0xAB9060;
    } else {
        if (g_bSampleLoop == 0) {
            return 0x20A020;
        }
        nColour = (nAlpha << 24) | 0x20A020;
    }

    if (g_SampEditDataMarkers[nIdx].nIconOn == ICON_INST_STARTENDBLOB) {
        nColour = (nColour & 0xFFFFFF) | 0xF000000;
    }
    return nColour;
}

/*
================
GetSliderZ
================
*/
static unsigned int GetSliderZ(int nIdx)
{
    int nBase = 1305;

    nIdx %= 5;

    if (nIdx == 0) {
        return nBase + 2;
    } else if (nIdx == 1) {
        return nBase + 1;
    } else {
        return nBase;
    }
}

/*
================
PushSampleState

Prepares the sample for playing: for a moment it only consists of the selection
================
*/
static void PushSampleState(void)
{
    if (g_bSampPlaying == 0) {
        int nSamp;

        nSamp = instrument_ptr[current_instrument_nr]->key_assign.sample_nr;

        g_bSampPlaying = 1;
        g_nOldLoop[0] = sample_ptr[nSamp].loop_start;
        g_nOldLoop[1] = sample_ptr[nSamp].loop_end;

        if (g_bDoWithinArea) {
            g_nOldLen = sample_ptr[nSamp].length;

            sample_ptr[nSamp].location = &sample_ptr[nSamp].location[g_nAreaSlider[0]];
            sample_ptr[nSamp].length = g_nAreaSlider[1] - g_nAreaSlider[0];

            if (g_bSampleLoop) {
                sample_ptr[nSamp].loop_start -= g_nAreaSlider[0];
                sample_ptr[nSamp].loop_end = sample_ptr[nSamp].loop_end - g_nAreaSlider[0] < sample_ptr[nSamp].length
                        ? sample_ptr[nSamp].loop_end - g_nAreaSlider[0] : sample_ptr[nSamp].length;
            }
        }

        if (g_bSampleLoop == 0) {
            sample_ptr[nSamp].loop_start = sample_ptr[nSamp].loop_end = sample_ptr[nSamp].length - 1;
        }
        if (g_nSamplerType) {
            if (g_nSamplerType == 16) {
                comms_usbsampler_close();
            } else {
                ASSERT(0);
            }
            enable_sound_mixer();
        }
    }
}

/*
================
PopSampleState
================
*/
static void PopSampleState(void)
{
    if (g_bSampPlaying) {
        if (sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].alloc_location) {
            sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].loop_start = g_nOldLoop[0];
            sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].loop_end = g_nOldLoop[1];
        }

        if (g_bDoWithinArea) {
            sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].location -= g_nAreaSlider[0];
            sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length = g_nOldLen;
            g_bDoWithinArea = 0;
        }

        if (g_nSamplerType) {
            disable_sound_mixer();

            if (g_nSamplerType == 16) {
                comms_usbsampler_open();
            } else {
                ASSERT(0);
            }
        }
        g_bSampPlaying = 0;
    }
}

/*
================
marker_edit_button_click

A click takes a marker along with the pointer, the next one lets it go
================
*/
static void marker_edit_button_click(struct _BUTTON_ *btn)
{
    icondata_t *pIcon = btn->data_store;
    int nMinX;
    int nMaxX;

    if (sample_edit_mode) {
        comms_play_vag(16);
        return;
    } else {
        comms_play_vag(5);
    }
    switch ((int) pIcon->nIconOn) {
    case ICON_INST_STARTEXTENT:
        sample_edit_mode = 16;
        nMinX = 4208;
        nMaxX = MIN(7856, ConvSampToSliderSpace(g_nAreaSlider[1]));
        break;
    case ICON_INST_ENDEXTENT:
        sample_edit_mode = 17;
        nMinX = MAX(4208, ConvSampToSliderSpace(g_nAreaSlider[0]));
        nMaxX = 7856;
        break;
    case ICON_INST_STARTLOOP:
        sample_edit_mode = 50;
        nMinX = 4208;
        nMaxX = MIN(7856, ConvSampToSliderSpace(g_nLoopSlider[1]));
        break;
    case ICON_INST_ENDLOOP:
        sample_edit_mode = 51;
        nMinX = MAX(4208, ConvSampToSliderSpace(g_nLoopSlider[0]));
        nMaxX = 7856;
        break;
    default:
        return;
    }

    g_nLastX = pointer.x;
    set_pointer_bounds(nMinX, pointer.y, nMaxX, pointer.y);

    reset_undo_buffer();
    g_nURSample = 0;
    memcpy(g_nURAreaSlider, g_nAreaSlider, sizeof(g_nURAreaSlider));
    memcpy(g_nURLoopSlider, g_nLoopSlider, sizeof(g_nURLoopSlider));

    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, SampleUR, NULL, NULL, NULL);

    *controller1.ONaction_btn = 0;
    if (sample_edit_mode & 0x20) {
        sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].modified = 1;
    }
}

/*
================
ConvSliderToSampSpace
================
*/
static int ConvSliderToSampSpace(long nSliderX)
{
    return (int) ((nSliderX - sample_edit_window_x1) * view_window_size / sample_edit_window_w) + view_window_start;
}

/*
================
ConvSampToSliderSpace
================
*/
static int ConvSampToSliderSpace(long nSampPos)
{
    return (int) ((nSampPos - view_window_start) * sample_edit_window_w / view_window_size) + sample_edit_window_x1;
}

/*
================
SampEditPreviewStop
================
*/
void SampEditPreviewStop(void)
{
    int bWasSampPlaying = g_bSampPlaying;

    PopSampleState();

    if (bWasSampPlaying) {
        noteoff_preview_sample();
    }
}

/*
================
SampEditPreviewPlay
================
*/
void SampEditPreviewPlay(int nColumn, int bUseMarkers)
{
    if (g_bSampPlaying == 0) {
        if (bUseMarkers) {
            g_bDoWithinArea = 1;
        }
        PushSampleState();
        play_preview_sample(nColumn, current_instrument_nr);

        g_bSampPlaying = 1;
    }
}

/*
================
SampRecordEvent

Starts recording, or stops it and makes a sample out of what was recorded
================
*/
static void SampRecordEvent(void)
{
    if (g_bSampRec == 0) {
        if (SampMemInit()) {
            g_bSampRec = 1;
        } else {
            g_nSampMode = SAMP_MODE_NONE;
            comms_cdsampler_stop();
        }
        return;
    }
    {
        int nSample;

        g_bSampRec = 0;

        if (g_nSamplerType == 16) {
            BF_IconGetSprite(g_SampUSBSamp[0].nIdx)->rgb.a = 128;
        }
        if (g_nCurSampData == 0) {
            scePrintf("Nothing recorded\n");
        } else {
            nSample = new_sample();
            if (nSample < 0) {
                scePrintf("Unable to create new sample\n");
            } else {
                sample_ptr[nSample].alloc_location = NMF_alloc(g_nCurSampData, 1, &sample_ptr[nSample]);

                if (sample_ptr[nSample].alloc_location) {
                    char Buffer[32];

                    sample_ptr[nSample].length = g_nCurSampData / 2U;
                    sample_ptr[nSample].location = sample_ptr[nSample].alloc_location;
                    sample_ptr[nSample].loop_start = sample_ptr[nSample].loop_end = sample_ptr[nSample].length - 1;
                    sample_ptr[nSample].recorded_rate = 48000;
                    sample_ptr[nSample].modified = 1;

                    memcpy(sample_ptr[nSample].location, g_pSampData, sample_ptr[nSample].length * 2);

                    g_nSampToLoad = nSample;
                    g_SampToLoad[0] = '\0';
                    sprintf(Buffer, "Samp %03d", ++sample_a_riff_count);
                    add_item_to_palette(sample_palette, Buffer, (void *) nSample);
                    sprintf(sample_ptr[nSample].filename, "/%s", Buffer);
                    LoadSampleIntoInst();
                } else {
                    Create_Message2(0, LANG_HUMA_OUT_OF_MEM, 1, 1, 0, NULL, NULL);

                    free_sample(nSample);
                }
            }
        }
        SampMemClose();
        SampUSBClose();
        ShowEffectIcons();
    }
}

/*
================
SampUSBClick
================
*/
static void SampUSBClick(BUTTON *pButton)
{
    if (usb_plugged_in == 0) {
        allow_message_cancel = 0;
        callback_nousb();
        Create_Message2(0, LANG_HUMA_PLUG_IN_USB, 1, 1, 0, NULL, NULL);
    } else if (pButton == g_SampUSBSamp[0].pButton) {
        SampRecordEvent();
    } else {
        ASSERT(0);
    }
}

/*
================
SampUSBClose
================
*/
static void SampUSBClose(void)
{
    BF_IconUnPrint(&g_SampUSBSamp[0].nIdx);
    Destroy_Button(g_SampUSBSamp[0].pButton);
    g_SampUSBSamp[0].pButton = NULL;

    input_vol_vu_destroy();
    comms_usbsampler_close();
    enable_sound_mixer();
    g_nSamplerType = 0;
    set_pointer_bounds_to_default();
    SampMemClose();
}

/*
================
SampMemInit

Memory for eight bars at 48000 Hz
================
*/
static int SampMemInit(void)
{
    int nBeatsPerBar = PS_get_notes_per_bar() / PS_notes_per_beat;

    g_nSampData = (int) (nBeatsPerBar * 60.0f / current_bpm * 48000.0f * 8.0f + 0.5f);
    g_nCurSampData = 0;

    g_pSampData = NMF_alloc(g_nSampData * 2, 1, &g_pSampData);
    if (!g_pSampData) {
        g_nSampData = 0;
        Create_Message2(0, LANG_HUMA_OUT_OF_MEM, 1, 1, 0, NULL, NULL);

        return 0;
    } else {
        return 1;
    }
}

/*
================
SampMemClose
================
*/
static void SampMemClose(void)
{
    if (g_pSampData) {
        NMF_free(g_pSampData);
    }
    g_pSampData = NULL;
    g_nSampData = 0;
    g_nCurSampData = 0;
}

/*
================
SampCallback

Gets the recorded sound. Also finds the loudest value for the display
================
*/
static void SampCallback(short *pData, int nSize)
{
    int i;
    short *pData2;

    if (g_bSampRec) {
        if ((unsigned int) (g_nCurSampData + nSize) < g_nSampData * 2) {
            memcpy((void *) ((int) g_pSampData + g_nCurSampData), pData, nSize);
            g_nCurSampData += nSize;
        } else {
            scePrintf("SAMPEDIT SAMPLE OVERFLOW!\n");
            SampRecordEvent();
        }
    }

    input_volume = 0;
    for (i = nSize, pData2 = pData; i; i--, pData2++) {
        if (*pData2 > input_volume) {
            input_volume = *pData2;
        }
    }
}

/*
================
sample_edit_button_click
================
*/
static void sample_edit_button_click(struct _BUTTON_ *btn)
{
    int function_nr = get_sample_edit_button_index(btn);
    static int bZoomPlayedCant;
    int i;

    if (*controller1.ONaction_btn) {
        bZoomPlayedCant = 0;
    }
    switch (function_nr) {
    case SAMPLE_FUNCTION_ZOOMIN:
        do {
            if (sample_edit_mode == 0 && g_nZoomRepeat == 0) {
                g_nZoomRepeat++;
            } else if (sample_zoom_mode == 3 && g_nZoomRepeat < 20) {
                break;
            }
            if (view_window_size >= 301) {
                view_window_start = (int) (view_window_start + view_window_size * (1.1f - 1.0f) / 2.2f);
                view_window_end = (int) (view_window_end - view_window_size * (1.1f - 1.0f) / 2.2f);
                view_window_size = view_window_end - view_window_start;
                sample_edit_update_line_list();

                sample_edit_mode = 1;
                sample_zoom_mode = 3;
            } else if (bZoomPlayedCant == 0) {
                comms_play_vag(0);
                g_nZoomRepeat = 0;
                bZoomPlayedCant = 1;
            }
        } while (0);

        if (g_nZoomRepeat) {
            g_nZoomRepeat++;
        }
        break;
    case SAMPLE_FUNCTION_ZOOMOUT:
        do {
            if (sample_edit_mode == 0 && g_nZoomRepeat == 0) {
                g_nZoomRepeat++;
            } else if (sample_zoom_mode == 4 && g_nZoomRepeat < 20) {
                break;
            }
            view_window_start = (int) (view_window_start - view_window_size * (1.1f - 1.0f) / 2.0f);
            view_window_end = (int) (view_window_end + view_window_size * (1.1f - 1.0f) / 2.0f);

            if (view_window_start < 0) {
                view_window_end -= view_window_start;
                view_window_end = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length
                        > view_window_end ? view_window_end
                        : sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length;
                view_window_start = 0;
            }

            if (view_window_end >= sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length) {
                view_window_start -= view_window_end
                        - sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length;
                view_window_start = MAX(0, view_window_start);
                view_window_end = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length;
            }

            if (view_window_size != view_window_end - view_window_start) {
                view_window_size = view_window_end - view_window_start;
                sample_edit_update_line_list();

                sample_edit_mode = 1;
                sample_zoom_mode = 4;
            } else if (bZoomPlayedCant == 0) {
                comms_play_vag(0);
                g_nZoomRepeat = 0;
                bZoomPlayedCant = 1;
            }
        } while (0);

        if (g_nZoomRepeat) {
            g_nZoomRepeat++;
        }
        break;
    case SAMPLE_FUNCTION_ZOOMEXTENT:
        if (g_nAreaSlider[1] - g_nAreaSlider[0] < 100) {
            view_window_start = (g_nAreaSlider[1] + g_nAreaSlider[0]) / 2 - 50;
            view_window_end = view_window_start + 100;

            if (view_window_start < 0) {
                view_window_start = 0;
            }
            if (view_window_end > sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length) {
                view_window_end = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length;
            }
        } else {
            view_window_start = g_nAreaSlider[0];
            view_window_end = g_nAreaSlider[1];
        }

        view_window_size = view_window_end - view_window_start;
        sample_edit_update_line_list();
        sample_edit_mode = 1;
        break;
    case SAMPLE_FUNCTION_TRIM:
    case SAMPLE_FUNCTION_DELETE:
    case SAMPLE_FUNCTION_NORMALIZE:
    case SAMPLE_FUNCTION_DCOFFSET:
    case SAMPLE_FUNCTION_VOLUME:
    case SAMPLE_FUNCTION_COMPRESS:
    case SAMPLE_FUNCTION_HIGHPASS:
    case SAMPLE_FUNCTION_LOWPASS:
    case SAMPLE_FUNCTION_BANDPASS:
    case SAMPLE_FUNCTION_REVERSE:
    case SAMPLE_FUNCTION_RESAMPLE:
    case SAMPLE_FUNCTION_TIMESTRETCH:
    case SAMPLE_FUNCTION_MIX:
    case SAMPLE_FUNCTION_REVERB:
    case SAMPLE_FUNCTION_DELAY:
    case SAMPLE_FUNCTION_CHORUS:
        ASSERT(function_nr >= 0);
        HideEffectIcons(function_nr);
        break;
    case SAMPLE_FUNCTION_COPY:
        {
            int nSize;

            nSize = g_nAreaSlider[1] - g_nAreaSlider[0];

            if (g_pCurSampleRaw) {
                NMF_free(g_pCurSampleRaw);
            }
            g_nCurSampleRaw = nSize * 2;
            g_pCurSampleRaw = NMF_alloc(g_nCurSampleRaw, 1, &g_pCurSampleRaw);

            if (g_pCurSampleRaw) {
                memcpy(g_pCurSampleRaw,
                        g_nAreaSlider[0]
                        + sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].location,
                        g_nCurSampleRaw);
            } else {
                Create_Message2(0, LANG_HUMA_OUT_OF_MEM, 1, 1, 0, NULL, NULL);
                g_nCurSampleRaw = 0;
            }
        }
        break;
    case SAMPLE_FUNCTION_USBSAMPLE:
        HideEffectIcons(-1);
        if (g_nSamplerType != 16) {
            int nDims[2];

            g_SampUSBSamp[0].nIdx = BF_IconPrint(g_SampUSBSamp[0].nIconOn, g_SampUSBSamp[0].nPosX,
                    g_SampUSBSamp[0].nPosY, 2700, 0x800000FF, 0);

            BF_IconGetSize(g_SampUSBSamp[0].nIconOn, nDims, &nDims[1]);
            g_SampUSBSamp[0].pButton = Create_Button(g_SampUSBSamp[0].nPosX, g_SampUSBSamp[0].nPosY, nDims[0], nDims[1],
                    SampUSBClick, NULL, NULL, NULL, 1, NULL, g_SampUSBSamp[0].tooltip);

            g_nSamplerType = 16;
            set_pointer_bounds(3424, 6528, 9792, 7616);
            g_nSampMode = SAMP_MODE_NONE;
            g_bSampRec = 0;
            usb_or_cd = 0;
            usb_plugged_in = -1;

            input_vol_vu_init();
            disable_sound_mixer();
            comms_usbsampler_open();
            set_sampler_callback(SampCallback);

            for (i = 0; i < 10; i++) {
                if (usb_plugged_in >= 0) {
                    break;
                }
                sceGsSyncV(0);
            }

            if (usb_plugged_in <= 0) {
                callback_nousb();
                Create_Message2(0, LANG_HUMA_PLUG_IN_USB, 1, 1, 0, NULL, NULL);

                SampUSBClose();
                ShowEffectIcons();
            }
        }

        break;
    case SAMPLE_FUNCTION_LOOPING:
        g_bSampleLoop = !g_bSampleLoop;
        ResetLoopIcon();
        sample_edit_mode = 2;
        break;
    default:
        ASSERT(0);
    }
}

/*
================
SampEditButtonRelease
================
*/
static void SampEditButtonRelease(BUTTON *pBtn)
{
    if (sample_zoom_mode == 3 || sample_zoom_mode == 4) {
        g_nZoomRepeat = 0;
        sample_edit_mode = 2;
        sample_zoom_mode = 0;
    }
}

/*
================
SampFXApply
================
*/
static void SampFXApply(void)
{
    CurToolClick(g_SampEditCurTool.pButton);
    allow_message_cancel = 1;
}

/*
================
SampFXCancel
================
*/
static void SampFXCancel(void)
{
    ShowEffectIcons();
    allow_message_cancel = 1;
}

/*
================
process_sample_edit_buttons
================
*/
static void process_sample_edit_buttons(void)
{
    int i;
    static int bScrollPlayedCant;

    if (controller1.ONLeft || controller1.ONRight) {
        bScrollPlayedCant = 0;
    }
    if (g_nCurrentFunction == -1) {
        int bBreak;

        bBreak = 0;

        for (i = 0; i < 8 && bBreak == 0; i++) {
            bBreak = Process_Button(g_SampEditDataGraphInfo[i].pButton) & 2;
        }
        for (i = 0; i < 20 && bBreak == 0; i++) {
            if (BF_IconGetSprite(g_SampEditDataMarkers[i].nIdx)->rgb.a) {
                bBreak = Process_Button(g_SampEditDataMarkers[i].pButton) & 2;
            }
        }
        if (bBreak == 0) {
            if (pointer.x >= 4208 && pointer.x < 7856 && pointer.y >= 3856 && pointer.y < 5760) {
                if ((controller1.Left || controller1.Right) && controller1.Start == 0) {
                    int nDir;
                    int nAmt;

                    nDir = controller1.Left ? -1 : 1;
                    nAmt = controller1.Left ? -(controller1.Left >> 4) : controller1.Right >> 4;

                    if (controller1.ONLeft || controller1.ONRight) {
                        g_nMarkerRepeat = 0;
                    }
                    if (sample_edit_mode & 0x10) {
                        int *pDst;
                        int nMin;
                        int nMax;

                        switch (sample_edit_mode) {
                        case 16:
                            pDst = g_nAreaSlider;
                            nMin = 0;
                            nMax = g_nAreaSlider[1] - 1;
                            break;
                        case 17:
                            pDst = &g_nAreaSlider[1];
                            nMin = g_nAreaSlider[0] + 1;
                            nMax = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length - 1;
                            break;
                        case 50:
                            pDst = g_nLoopSlider;
                            nMin = 0;
                            nMax = g_nLoopSlider[1] - 1;
                            break;
                        case 51:
                            pDst = &g_nLoopSlider[1];
                            nMin = g_nLoopSlider[0];
                            nMax = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length - 1;
                            break;
                        default:
                            ASSERT(0);
                        }
                        if (g_nMarkerRepeat == 0) {
                            *pDst += nDir;
                        }
                        if (++g_nMarkerRepeat >= 20) {
                            *pDst += nAmt;
                        }
                        *pDst = *pDst >= nMin ? MIN(*pDst, nMax) : nMin;
                        g_nLastX = ConvSampToSliderSpace(*pDst);
                        pointer.x = g_nLastX;
                    } else {
                        if (g_nMarkerRepeat == 0 || g_nMarkerRepeat >= 20) {
                            if ((view_window_start <= 0 && nDir < 0)
                                    || (sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length
                                    - 1 <= view_window_end && nDir > 0)) {
                                if (bScrollPlayedCant == 0) {
                                    comms_play_vag(0);
                                    g_nMarkerRepeat = 0;
                                    bScrollPlayedCant = 1;
                                }
                            } else {
                                view_window_start += (view_window_size >> 2) * nDir;
                                view_window_end += (view_window_size >> 2) * nDir;

                                if (view_window_start < 0) {
                                    view_window_start = 0;
                                    view_window_end = view_window_size;
                                }

                                if (view_window_end
                                        >= sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length) {
                                    view_window_end =
                                            sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length - 1;
                                    view_window_start = view_window_end - view_window_size;
                                }

                                view_window_size = view_window_end - view_window_start;

                                sample_edit_update_line_list();
                                sample_edit_mode = 2;
                            }
                        }

                        g_nMarkerRepeat++;
                    }
                } else if (controller1.ONStart && sample_edit_mode == 0) {
                    SampEditPreviewStop();
                    SampEditPreviewPlay(60, 1);
                }
            }
        }
    } else {
        for (i = 0; i < g_Sliders[g_nCurrentFunction].nNumSliders; i++) {
            if (get_slider_locked(g_nScrollId[i])) {
                break;
            }
        }
        if (i == g_Sliders[g_nCurrentFunction].nNumSliders) {
            set_pointer_bounds(3424, 6528, 9792, 7616);
        }
    }
    if (g_nSamplerType) {
        i = 17;
    } else if (g_nCurrentFunction > -1) {
        i = 22;
    } else {
        i = 0;
    }
    for (; i < SAMPLE_FUNCTION_NUM_FUNCS; i++) {
        if ((sample_zoom_mode == 3 && i == 17) || (sample_zoom_mode == 4 && i == 19)) {
            sample_edit_button_click(g_SampEditDataBot[i].pButton);
        }

        Process_Button(g_SampEditDataBot[i].pButton);
    }

    if (g_nSamplerType > 0) {
        if (*controller1.OFFcancel_btn) {
            if (g_nSamplerType == 16) {
                SampUSBClose();
            }

            ShowEffectIcons();
            *controller1.OFFcancel_btn = 0;
        } else if (g_nSamplerType == 16) {
            for (i = 0; i < 1; i++) {
                Process_Button(g_SampUSBSamp[i].pButton);
            }
        }

        return;
    }

    for (i = 0; i < 9; i++) {
        if (g_InstEditSlider[i].pButton && g_InstEditSlider[i].nIdx >= 0) {
            Process_Button(g_InstEditSlider[i].pButton);
        }
        if (g_nCurrentFunction == -1) {
            return;
        }
    }

    if (*controller1.OFFcancel_btn) {
        Create_Message2(1, APPLY_CHANGES, 1, 1, 1, SampFXApply, SampFXCancel);

        *controller1.OFFcancel_btn = 0;
        set_pointer_bounds_to_default();
    }

    g_Sliders[g_nCurrentFunction].pFunc(SLIDER_FUNC_RUN);
}

/*
================
movingsliders
================
*/
int movingsliders(void)
{
    return sample_edit_mode != 0;
}

/*
================
process_sample_edit_pad
================
*/
static void process_sample_edit_pad(void)
{
    int i;
    int bMoveIcons = sample_edit_mode != 0;

    if (sample_edit_mode && (*controller1.ONaction_btn || *controller1.OFFcancel_btn)) {
        switch (sample_edit_mode) {
        case 50:
            sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].loop_start = g_nLoopSlider[0];
            break;
        case 51:
            sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].loop_end = g_nLoopSlider[1];
            break;
        }
        if (*controller1.OFFcancel_btn) {
            comms_play_vag(16);
        }
        set_pointer_bounds_to_default();
        sample_edit_mode = 0;
        *controller1.ONaction_btn = *controller1.OFFcancel_btn = 0;
    }

    if (g_nLastX != pointer.x) {
        switch (sample_edit_mode) {
        case 16:
            g_nAreaSlider[0] = ConvSliderToSampSpace(MAX(sample_edit_window_x1, pointer.x));
            g_nAreaSlider[0] = g_nAreaSlider[0] >= 0 ? MIN(g_nAreaSlider[0], g_nAreaSlider[1] - 1) : 0;
            break;
        case 17:
            g_nAreaSlider[1] = ConvSliderToSampSpace(MIN(sample_edit_window_x2, pointer.x));
            g_nAreaSlider[1] = g_nAreaSlider[0] + 1 > g_nAreaSlider[1] ? g_nAreaSlider[0] + 1
                    : sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length - 1
                    < g_nAreaSlider[1] ? sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length
                    - 1 : g_nAreaSlider[1];
            break;
        case 50:
            g_nLoopSlider[0] = ConvSliderToSampSpace(MAX(sample_edit_window_x1, pointer.x));
            g_nLoopSlider[0] = g_nLoopSlider[0] >= 0 ? MIN(g_nLoopSlider[0], g_nLoopSlider[1]) : 0;
            break;
        case 51:
            g_nLoopSlider[1] = ConvSliderToSampSpace(MIN(sample_edit_window_x2, pointer.x));
            g_nLoopSlider[1] = g_nLoopSlider[1] < g_nLoopSlider[0] ? g_nLoopSlider[0]
                    : sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length - 1
                    < g_nLoopSlider[1] ? sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length
                    - 1 : g_nLoopSlider[1];
            break;
        }
    }

    if (bMoveIcons && mode_coordinates[current_mode].modecontrol_scrolling == 0) {
        int bDoGrav = ((sample_edit_mode >> 4) ^ 1) & 1;

        for (i = 0; i < 20; i++) {
            int nBaseX = GetSliderX(i / 5 * 5 + 2);
            int nCurX = GetSliderX(i);
            int nOffX;
            RGBAQ *pRgbaq;

            pRgbaq = &BF_IconGetSprite(g_SampEditDataMarkers[i].nIdx)->rgb;

            if (nBaseX + 8 < sample_edit_window_x1 >> 4 || nBaseX > sample_edit_window_x2 >> 4) {
                pRgbaq->a = 0;
            } else {
                unsigned int nColour = GetSliderColour(i, 128);

                pRgbaq->a = nColour >> 24;
                BF_IconEditXYZ(g_SampEditDataMarkers[i].nIdx, nCurX, g_SampEditDataMarkers[i].nPosY, GetSliderZ(i),
                        g_SampEditDataMarkers[i].nFlipType);

                if (g_SampEditDataMarkers[i].pButton) {
                    int nDims[2];

                    BF_IconGetSize(g_SampEditDataMarkers[i].nIconOn, nDims, &nDims[1]);
                    Change_Button_Parameters(g_SampEditDataMarkers[i].pButton, nCurX, g_SampEditDataMarkers[i].nPosY,
                            nDims[0], nDims[1], marker_edit_button_click, NULL, NULL, NULL, (char) bDoGrav, NULL);
                }
            }

            if (i == 3) {
                nOffX = nCurX + 1 - g_nSliderRendOffs[0] / 2;
                nOffX = nOffX << 4 >= sample_edit_window_x1 ? MIN(nOffX << 4, sample_edit_window_x2)
                        : sample_edit_window_x1;

                g_pSelectedSpr->sprite_set->sprite_list[0].xyz1.x = nOffX + 27648;
            } else if (i == 8) {
                nOffX = nCurX + 1 - g_nSliderRendOffs[1];
                nOffX = nOffX << 4 >= sample_edit_window_x1 ? MIN(nOffX << 4, sample_edit_window_x2)
                        : sample_edit_window_x1;

                g_pSelectedSpr->sprite_set->sprite_list[0].xyz2.x = nOffX + 27648;
            }
        }
        sample_draw_select_region(g_pSelectedSpr->sprite_set->sprite_list, g_pSampleDraw);
    }

    if (sample_edit_mode != 1 && sample_edit_mode != 2) {
        return;
    }
    sample_edit_mode = 0;
}

/*
================
DrawSampleText
================
*/
static void DrawSampleText(void)
{
    int i;
    char Buffer[32];
    int nValues[8] = { g_nLoopSlider[0], g_nLoopSlider[1], g_nLoopSlider[1] - g_nLoopSlider[0], view_window_start,
            view_window_end, g_nAreaSlider[0], g_nAreaSlider[1], g_nAreaSlider[1] - g_nAreaSlider[0] };

    for (i = 0; i < 8; i++) {
        int nXPos;

        nXPos = g_SampEditDataGraphInfo[i].nPosX + 20;

        sprintf(Buffer, "%06d\n", nValues[i]);
        BF_FntPrint(Buffer, nXPos, i * 13 + 239 + g_nYOffs, 1304, 0x80FFDF28, FONT_SIZE_SMALLER);
    }
}

/*
================
sampedit_loop
================
*/
int sampedit_loop(void)
{
    if (message_active == 0) {
        process_sample_edit_buttons();
        process_sample_edit_pad();
    } else if (g_nCurrentFunction > -1) {
        g_Sliders[g_nCurrentFunction].pFunc(SLIDER_FUNC_RUN);
    }
    draw_sample_data(g_pSampleDraw);
    DrawSampleText();
    render_sprite_list(g_pSelectedSpr);

    if (g_bSampPlaying) {
        unsigned int nPos = ConvSampToSliderSpace((unsigned int) ((channels[preview_sample_channel].position >> 11)
                + g_nAreaSlider[0]));

        if (nPos > sample_edit_window_x1 && nPos < sample_edit_window_x2) {
            g_pPlayline->line_set->line_list[0].xyz1.x = nPos + 27648;
            g_pPlayline->line_set->line_list[0].xyz2.x = g_pPlayline->line_set->line_list[0].xyz1.x;
            render_line_list(g_pPlayline);
        }
    }

    if (g_nSamplerType == 16) {
        input_vol_vu_update();

        if (usb_plugged_in == 0 && message_active == 0) {
            callback_nousb();
            Create_Message2(0, LANG_HUMA_PLUG_IN_USB, 1, 1, 0, NULL, NULL);

            if (g_bSampRec) {
                SampRecordEvent();
            } else {
                SampUSBClose();
                ShowEffectIcons();
            }
        }

        if (g_bSampRec) {
            RGBAQ *pRec = &BF_IconGetSprite(g_SampUSBSamp[0].nIdx)->rgb;

            pRec->a = (int) (sinf(g_SampTimes[0] * 3.1415927f * 0.04f) * 64.0f + 64.0f);

            if (++g_SampTimes[0] >= 26) {
                g_SampTimes[0] = 0;
            }
        } else {
            g_SampTimes[0] = 0;
        }
    }

    return 1;
}

/*
================
sample_edit_initialise
================
*/
void sample_edit_initialise(int x, int y, int w, int h)
{
    sample_edit_window_x1 = x << 4;
    sample_edit_window_y1 = y << 4;
    sample_edit_window_x2 = (x + w) << 4;
    sample_edit_window_y2 = (y + h) << 4;
    sample_edit_window_w = w << 4;
    sample_edit_window_h = h << 4;

    BF_IconGetSize(ICON_INST_POINTER1, g_nSliderRendOffs, NULL);
    g_nSliderRendOffs[0] = -g_nSliderRendOffs[0];

    sample_edit_mode = 0;
    memset(g_nScrollId, 255, sizeof(g_nScrollId));
    g_nCurrentFunction = -1;
}

/*
================
sample_edit_get_sample
================
*/
void sample_edit_get_sample(int nSampNum)
{
    if (nSampNum > 0) {
        ASSERT(sample_ptr[nSampNum].alloc_location);
        PutSampleIntoInst(instrument_ptr[current_instrument_nr]->key_assign.sample_nr, nSampNum);
        g_bSampleLoop = sample_ptr[nSampNum].loop_end != sample_ptr[nSampNum].loop_start;

        sample_edit_reset(1, 0);
        sample_edit_update_line_list();
    }
}

/*
================
sample_edit_update_line_list
================
*/
void sample_edit_update_line_list(void)
{
    if (g_pSampleDraw && sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].location) {
        update_line_list(sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].location,
                view_window_start, view_window_end, g_pSampleDraw);
    }
}

/*
================
sample_edit_reset
================
*/
static void sample_edit_reset(int bResetSliders, int bUR)
{
    ASSERT(sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].alloc_location);
    view_window_start = 0;
    view_window_end = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length;
    view_window_size = view_window_end - view_window_start;
    sample_edit_mode = 2;

    if (bResetSliders) {
        if (bUR == 0) {
            g_nAreaSlider[0] = 0;
            g_nAreaSlider[1] = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].length - 1;

            g_nLoopSlider[0] = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].loop_start;
            g_nLoopSlider[1] = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].loop_end;
        }
    }

    ResetLoopIcon();
}

/*
================
sampedit_init
================
*/
int sampedit_init(void)
{
    int i;
    int nDims[2];

    g_pSampleDraw = initialise_sample_draw(sample_edit_window_x1 >> 4, sample_edit_window_y1 >> 4,
            sample_edit_window_w >> 4, sample_edit_window_h >> 4, 1300, 62, 192, 64);

    sample_edit_get_sample(instrument_ptr[current_instrument_nr]->key_assign.sample_nr);

    for (i = 0; i < SAMPLE_FUNCTION_NUM_FUNCS; i++) {
        unsigned int nZVal = i < 17 ? 2700 : 1300;

        g_SampEditDataBot[i].nIdx = BF_IconPrint(g_SampEditDataBot[i].nIconOn, g_SampEditDataBot[i].nPosX,
                g_SampEditDataBot[i].nPosY, nZVal, 0x80FFDF28, g_SampEditDataBot[i].nFlipType);

        BF_IconGetSize(g_SampEditDataBot[i].nIconOn, nDims, &nDims[1]);
        g_SampEditDataBot[i].pButton = Create_Button(g_SampEditDataBot[i].nPosX, g_SampEditDataBot[i].nPosY, nDims[0],
                nDims[1], sample_edit_button_click, SampEditButtonRelease, NULL, NULL, 1, NULL,
                g_SampEditDataBot[i].tooltip);
    }

    for (i = 0; i < 8; i++) {
        g_SampEditDataGraphInfo[i].nIdx = BF_IconPrint(g_SampEditDataGraphInfo[i].nIconOn,
                g_SampEditDataGraphInfo[i].nPosX, g_SampEditDataGraphInfo[i].nPosY, 1303, 0x80FFDF28,
                g_SampEditDataGraphInfo[i].nFlipType);

        BF_IconGetSize(g_SampEditDataGraphInfo[i].nIconOn, nDims, &nDims[1]);
        g_SampEditDataGraphInfo[i].pButton = Create_Button(g_SampEditDataGraphInfo[i].nPosX,
                g_SampEditDataGraphInfo[i].nPosY, nDims[0], nDims[1], NULL, NULL, NULL, NULL, 1, NULL,
                g_SampEditDataGraphInfo[i].tooltip);
    }

    g_bSampleLoop = sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].loop_end
            != sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr].loop_start;
    ResetLoopIcon();

    for (i = 0; i < 20; i++) {
        int nCurX = GetSliderX(i);

        g_SampEditDataMarkers[i].nIdx = BF_IconPrint(g_SampEditDataMarkers[i].nIconOn, nCurX,
                g_SampEditDataMarkers[i].nPosY, GetSliderZ(i), GetSliderColour(i, 128),
                g_SampEditDataMarkers[i].nFlipType);

        if (g_SampEditDataMarkers[i].tooltip > 0) {
            BF_IconGetSize(g_SampEditDataMarkers[i].nIconOn, nDims, &nDims[1]);

            if (!g_SampEditDataMarkers[i].pButton) {
                g_SampEditDataMarkers[i].pButton = Create_Button(nCurX, g_SampEditDataMarkers[i].nPosY, nDims[0],
                        nDims[1], marker_edit_button_click, NULL, NULL, NULL, 1, NULL,
                        g_SampEditDataMarkers[i].tooltip);

                g_SampEditDataMarkers[i].pButton->data_store = &g_SampEditDataMarkers[i];
            } else {
                Change_Button_Parameters(g_SampEditDataMarkers[i].pButton, nCurX, g_SampEditDataMarkers[i].nPosY,
                        nDims[0], nDims[1], marker_edit_button_click, NULL, NULL, NULL, 1, NULL);
            }
        }
    }

    g_pSelectedSpr = create_sprite_list(1, 0, 0);
    *(int *) &g_pSelectedSpr->sprite_set->sprite_list[0].rgb = 0x1DFFFFFF;    // all four bytes at once
    g_pSelectedSpr->sprite_set->sprite_list[0].xyz1.x = ConvSampToSliderSpace(g_nAreaSlider[0]) + 27648;
    g_pSelectedSpr->sprite_set->sprite_list[0].xyz1.y = (242 << 4) + 28672;
    g_pSelectedSpr->sprite_set->sprite_list[0].xyz1.z = 1301;
    g_pSelectedSpr->sprite_set->sprite_list[0].xyz2.x = ConvSampToSliderSpace(g_nAreaSlider[1]) + 27648;
    g_pSelectedSpr->sprite_set->sprite_list[0].xyz2.y = (358 << 4) + 28672;
    g_pSelectedSpr->sprite_set->sprite_list[0].xyz2.z = 1301;
    sample_draw_select_region(g_pSelectedSpr->sprite_set->sprite_list, g_pSampleDraw);

    g_pPlayline = create_line_list(1);
    g_pPlayline->line_set->line_list[0].xyz1.y = sample_edit_window_y1 + 28672;
    g_pPlayline->line_set->line_list[0].xyz2.y = sample_edit_window_y2 + 28672;
    g_pPlayline->line_set->line_list[0].xyz1.z = 1302;
    g_pPlayline->line_set->line_list[0].xyz2.z = 1302;
    g_pPlayline->line_set->line_list[0].rgb.r = g_pCurIconCol->r;
    g_pPlayline->line_set->line_list[0].rgb.g = g_pCurIconCol->g;
    g_pPlayline->line_set->line_list[0].rgb.b = g_pCurIconCol->b;

    g_nSampMode = SAMP_MODE_NONE;
    g_bSampRec = 0;
    g_nSamplerType = 0;
    sample_edit_mode = 0;
    g_nLastX = -1;

    return 1;
}

/*
================
sampedit_close
================
*/
int sampedit_close(void)
{
    int i;

    for (i = 0; i < SAMPLE_FUNCTION_NUM_FUNCS; i++) {
        Destroy_Button(g_SampEditDataBot[i].pButton);
        g_SampEditDataBot[i].pButton = NULL;
        BF_IconUnPrint(&g_SampEditDataBot[i].nIdx);
    }

    for (i = 0; i < 20; i++) {
        Destroy_Button(g_SampEditDataMarkers[i].pButton);
        g_SampEditDataMarkers[i].pButton = NULL;
        BF_IconUnPrint(&g_SampEditDataMarkers[i].nIdx);
    }

    for (i = 0; i < 8; i++) {
        Destroy_Button(g_SampEditDataGraphInfo[i].pButton);
        g_SampEditDataGraphInfo[i].pButton = NULL;
        BF_IconUnPrint(&g_SampEditDataGraphInfo[i].nIdx);
    }

    for (i = 0; i < 9; i++) {
        Destroy_Button(g_InstEditSlider[i].pButton);
        g_InstEditSlider[i].pButton = NULL;
        BF_IconUnPrint(&g_InstEditSlider[i].nIdx);
    }

    BF_IconUnPrint(&g_SampEditCurTool.nIdx);
    Destroy_Button(g_SampEditCurTool.pButton);
    g_SampEditCurTool.pButton = NULL;

    SampUSBClose();

    set_pointer_bounds_to_default();
    sample_edit_mode = 0;
    g_nCurrentFunction = -1;

    if (g_pSelectedSpr) {
        free_sprite_list(g_pSelectedSpr);
        g_pSelectedSpr = NULL;
    }
    if (g_pPlayline) {
        free_line_list(g_pPlayline);
        g_pPlayline = NULL;
    }
    if (g_pCurSampleRaw) {
        NMF_free(g_pCurSampleRaw);
        g_pCurSampleRaw = NULL;
        g_nCurSampleRaw = 0;
    }
    if (g_pSampleDraw) {
        destroy_sample_draw(&g_pSampleDraw);
    }
    return 1;
}

/*
================
sampedit_bot_offs
================
*/
int sampedit_bot_offs(int x, int y, int z, unsigned char alpha)
{
    int i;

    g_nSampleOffX = (x << 4) + 27648;
    g_nSampleOffY = (y << 4) + 28672;
    g_bDrawSampleData = alpha >= 127;
    g_nYOffs = y;

    for (i = 17; i < SAMPLE_FUNCTION_NUM_FUNCS; i++) {
        BF_IconEdit(g_SampEditDataBot[i].nIdx, g_SampEditDataBot[i].nPosX + x, g_SampEditDataBot[i].nPosY + y, 1300,
                (alpha << 24) | 0xFFDF28, g_SampEditDataBot[i].nFlipType);
    }

    for (i = 0; i < 20; i++) {
        int nCurX = GetSliderX(i);

        BF_IconEdit(g_SampEditDataMarkers[i].nIdx, nCurX + x, g_SampEditDataMarkers[i].nPosY + y, GetSliderZ(i),
                GetSliderColour(i, alpha), g_SampEditDataMarkers[i].nFlipType);

        if (g_SampEditDataMarkers[i].pButton) {
            int nDims[2];

            BF_IconGetSize(g_SampEditDataMarkers[i].nIconOn, nDims, &nDims[1]);

            Change_Button_Parameters(g_SampEditDataMarkers[i].pButton, nCurX + x, g_SampEditDataMarkers[i].nPosY + y,
                    nDims[0], nDims[1], marker_edit_button_click, NULL, NULL, NULL, (char) g_bDrawSampleData, NULL);
        }
    }

    for (i = 0; i < 8; i++) {
        BF_IconEdit(g_SampEditDataGraphInfo[i].nIdx, g_SampEditDataGraphInfo[i].nPosX + x,
                g_SampEditDataGraphInfo[i].nPosY + y, 1303, (alpha << 24) | 0xFFDF28,
                g_SampEditDataGraphInfo[i].nFlipType);
    }

    g_pSelectedSpr->sprite_set->sprite_list[0].xyz1.y = (y << 4) + (242 << 4) + 28672;
    g_pSelectedSpr->sprite_set->sprite_list[0].xyz2.y = (y << 4) + (358 << 4) + 28672;

    return 1;
}

/*
================
sampedit_top_offs
================
*/
int sampedit_top_offs(int x, int y, int z, unsigned char alpha)
{
    return 1;
}

/*
================
sampedit_can_close
================
*/
int sampedit_can_close(void)
{
    if (sample_edit_mode) {
        return 0;
    } else if (g_nCurrentFunction != -1) {
        return 0;
    }
    return 1;
}

/*
================
sampedit_has_changed
================
*/
int sampedit_has_changed(void)
{
    SAMPLE *pCur = &sample_ptr[instrument_ptr[current_instrument_nr]->key_assign.sample_nr];

    if (pCur->alloc_location != g_OrigSamp.alloc_location) {
        return 1;
    } else if (pCur->location != g_OrigSamp.location) {
        return 1;
    } else if (pCur->length != g_OrigSamp.length) {
        return 1;
    } else if (pCur->loop_start != g_OrigSamp.loop_start) {
        return 1;
    } else if (pCur->loop_end != g_OrigSamp.loop_end) {
        return 1;
    } else if (pCur->recorded_rate != g_OrigSamp.recorded_rate) {
        return 1;
    } else if (pCur->modified != g_OrigSamp.modified) {
        return 1;
    } else if (strcmp(pCur->filename, g_OrigSamp.filename)) {
        return 1;
    } else if (g_bSampleLoop != g_bOrigLoop) {
        return 1;
    }
    return 0;
}
