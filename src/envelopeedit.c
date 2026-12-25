// envelopeedit.c -- two parts of the instrument editor: the envelopes for volume, pitch and pan, and the levels of the
// effects An envelope has 2 to 32 points. It is drawn small when another part is being edited, and big in its own.

#include "common.h"

static int *GetCurrentEnvelopeIndex(void);
static void EnvGraphButtonClick(BUTTON *pBtn);
static void EnvelopeStats(int nMode);

static eEnvelopeTypes g_nCurEnvType = ENVELOPE_TYPE_NONE;
static int g_nLastURAction = -1;
static const enveditpos_t envelope_editor_position_small = { 33376, 35488, 37200, 36000 };
static const enveditpos_t envelope_editor_position_main = { 31840, 32544, 35488, 34400 };
static icondata_t g_SampFxEdit[] = {
    { ICON_INST_DELAYON, ICON_INST_DELAYOFF, 275, 250, NULL, -1, 0, TOOL_TIP_0172 },
    { ICON_INST_LOWPASSON, ICON_INST_LOWPASSOFF, 360, 250, NULL, -1, 0, TOOL_TIP_0173 },
    { ICON_INST_CHORUSON, ICON_INST_CHORUSOFF, 445, 250, NULL, -1, 0, TOOL_TIP_0174 },
    { ICON_INST_REVERBON, ICON_INST_REVERBOFF, 530, 250, NULL, -1, 0, TOOL_TIP_0175 }
};
static icondata_t g_EnvGraphIcon[] = {
    { ICON_ENV_NEXTPOINT, -1, 239, 277, NULL, -1, 0, TOOL_TIP_0242 },
    { ICON_ENV_PREVPOINT, -1, 239, 305, NULL, -1, 0, TOOL_TIP_0243 },
    { ICON_ENV_LOOPING, ICON_ENV_NOT_LOOPING, 498, 292, NULL, -1, 0, TOOL_TIP_0244 },
    { ICON_INST_INCTIME, -1, 531, 240, NULL, -1, 0, TOOL_TIP_0245 },
    { ICON_INST_DECTIME, -1, 537, 268, NULL, -1, 0, TOOL_TIP_0246 },
    { ICON_INST_INCPITCH, -1, 537, 296, NULL, -1, 0, TOOL_TIP_0247 },
    { ICON_INST_DECPITCH, -1, 531, 324, NULL, -1, 0, TOOL_TIP_0248 }
};
static icondata_t g_EnvStats[] = {
    { ICON_ENV_PITCH, -1, 349, 419, NULL, -1, 0, TOOL_TIP_0002 },
    { ICON_MIXER_RIFF_SELECTED, -1, 373, 423, NULL, -1, 0, NO_MESSAGE },
    { ICON_ENV_TIME, -1, 349, 443, NULL, -1, 0, TOOL_TIP_0249 },
    { ICON_MIXER_RIFF_SELECTED, -1, 373, 446, NULL, -1, 0, NO_MESSAGE },
    { ICON_ENV_X, -1, 468, 419, NULL, -1, 0, TOOL_TIP_0451 },
    { ICON_MIXER_RIFF_SELECTED, -1, 492, 423, NULL, -1, 0, NO_MESSAGE },
    { ICON_ENV_Y, -1, 468, 443, NULL, -1, 0, TOOL_TIP_0448 },
    { ICON_MIXER_RIFF_SELECTED, -1, 492, 446, NULL, -1, 0, NO_MESSAGE }
};
static icondata_t g_SampFxSlider[5] = {
    { ICON_INST_SCROLLARROWLEFT, -1, 397, 418, NULL, -1, 0, TOOL_TIP_0004 },
    { ICON_INST_SCROLLBLOB, -1, -1, 418, NULL, -1, 0, TOOL_TIP_0153 },
    { ICON_INST_SCROLLARROWRIGHT, -1, 551, 418, NULL, -1, 0, TOOL_TIP_0003 },
    { ICON_SAMPLEFX_DRY, -1, 351, 427, NULL, -1, 0, TOOL_TIP_0436 },
    { ICON_SAMPLEFX_WET, -1, 579, 427, NULL, -1, 0, TOOL_TIP_0437 }
};
ENVELOPE g_OrigVolE;
ENVELOPE g_OrigPitE;
ENVELOPE g_OrigPanE;
envparams_t g_EnvParams;
static LINE_LIST *g_pFxLines;
static LINE_LIST *envelope_lines;
static SPRITE_LIST *envelope_edit_sprites;
static BUTTON *envelope_edit_button[32];
static int nr_envelope_edit_buttons;
static int envelope_point_index;
static int envelope_point_highlight;
static int over_button_nr;
static int g_nCurEnvIcon;
static int g_nCurEnvIconRepeat;
static int g_nSampFxVal;
static int g_nFxIconDims[2];
static int g_nSampYOffs;
static int g_nSampAlpha;
static int g_nEnvYOffs;
static int g_nEnvAlpha;
static int g_bDrawEnv;
static int g_bJustSelectedPoint;
int g_nSampSlider;
static ENVELOPE g_UREnvelope;
static enveditpos_t *p_envelope_editor_position;

/*
================
get_vepoint_button

The tutorial points at these buttons
================
*/
BUTTON *get_vepoint_button(void)
{
    return envelope_edit_button[0];
}

/*
================
get_veinctime_button
================
*/
BUTTON *get_veinctime_button(void)
{
    return g_EnvGraphIcon[3].pButton;
}

/*
================
get_veloop_button
================
*/
BUTTON *get_veloop_button(void)
{
    return g_EnvGraphIcon[2].pButton;
}

/*
================
get_incpitchscale_button
================
*/
BUTTON *get_incpitchscale_button(void)
{
    return g_EnvGraphIcon[5].pButton;
}

/*
================
LoadEnvelope

Loads an envelope of the library, whose points are 0 to 255 in both directions, and fits it to the range and length of
the present one. Returns its number, or -1
================
*/
static int LoadEnvelope(char *pFilename, int nEnvType)
{
    int i;
    int nEnv;
    int nNum;
    SAVE_ENVELOPE Load;
    SAVE_ENVELOPE_POINTS LoadPoints[32];
    ENVELOPE_BD Points[32];
    char Buffer[128];

    strcpy(Buffer, pFilename);
    if (WadPositionFile(0, Buffer) <= 0) {
        scePrintf("Error opening %s\n", Buffer);
        return -1;
    }

    WadReadFile(0, (char *) &Load, sizeof(SAVE_ENVELOPE));
    ASSERT(strncmp((char const *) &Load, "test", 4));
    WadReadFile(0, (char *) LoadPoints, Load.nrpoints * 4);

    switch (nEnvType) {
    case ENVELOPE_TYPE_PITCH:
        Load.delay = 0;
        Load.sustain = 0;
        break;
    case ENVELOPE_TYPE_PAN:
        Load.delay = 0;
        Load.sustain = 0;
        break;
    case ENVELOPE_TYPE_VOLUME:
        Load.delay = 0;
        Load.sustain = 1;
        break;
    default:
        ASSERT(0);
    }
    nNum = *GetCurrentEnvelopeIndex();
    Load.NrCalls = envelope_ptr[nNum]->NrCalls;
    Load.HighValue = envelope_ptr[nNum]->HighValue;
    Load.LowValue = envelope_ptr[nNum]->LowValue;

    for (i = 0; Load.nrpoints > i; i++) {
        float fTemp;

        fTemp = LoadPoints[i].value * (1.0f / 255.0f);
        fTemp *= Load.HighValue - Load.LowValue;
        fTemp += Load.LowValue;

        Points[i].value = (int) (fTemp + 0.5f);
        Points[i].offset = (int) (LoadPoints[i].offset * Load.NrCalls * (1.0f / 255.0f));

        if (i > 0) {
            if (Points[i].offset == Points[i - 1].offset) {
                scePrintf("Potential problem with envelopes here, offset being bumped up\n");
                Points[i].offset++;
            }
        }
    }

    nEnv = new_envelope(Load.HighValue, Load.LowValue, Load.NrCalls, Load.nrpoints, (unsigned char) Load.delay,
            envelope_ptr[nNum]->loop, Load.sustain, Points);

    if (nEnv == -1) {
        return -1;
    }
    return nEnv;
}

/*
================
EnvelopeUR

Undoes or repeats a change: exchanges the envelope with the one that was kept
================
*/
static int EnvelopeUR(int a, int b, int c, int d, int e, int f)
{
    ENVELOPE TempEnv;
    ENVELOPE *pCurEnv = envelope_ptr[*GetCurrentEnvelopeIndex()];

    memcpy(&TempEnv, pCurEnv, sizeof(TempEnv));
    memcpy(pCurEnv, &g_UREnvelope, sizeof(*pCurEnv));
    memcpy(&g_UREnvelope, &TempEnv, sizeof(g_UREnvelope));

    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, EnvelopeUR, NULL, NULL, NULL);

    envelope_point_highlight = 0;
    envelope_editor_update(envelope_ptr[*GetCurrentEnvelopeIndex()], 1, g_nCurEnvType);

    return 1;
}

/*
================
EnvelopeURPrime

Keeps the envelope before a change. Several changes of the same kind in a row are undone together
================
*/
static void EnvelopeURPrime(int nCurAct)
{
    if (nCurAct == -1) {
        g_nLastURAction = -1;
    } else if (nCurAct == g_nLastURAction) {
        return;
    } else {
        g_nLastURAction = nCurAct;
    }
    reset_undo_buffer();
    memcpy(&g_UREnvelope, envelope_ptr[*GetCurrentEnvelopeIndex()], sizeof(g_UREnvelope));
    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, EnvelopeUR, NULL, NULL, NULL);
}

/*
================
GetCurrentEnvelopeIndex
================
*/
static int *GetCurrentEnvelopeIndex(void)
{
    static int nZero = 0;

    ASSERT(nZero == 0);
    switch (g_nCurEnvType) {
    case ENVELOPE_TYPE_PAN:
        return &instrument_ptr[current_instrument_nr]->pan_envelope;
    case ENVELOPE_TYPE_PITCH:
        return &instrument_ptr[current_instrument_nr]->pitch_envelope;
    case ENVELOPE_TYPE_VOLUME:
        return &instrument_ptr[current_instrument_nr]->volume_envelope;
    }
    return &nZero;
}

/*
================
SetEnvLoopIcon
================
*/
static void SetEnvLoopIcon(int bLoop)
{
    if (bLoop) {
        BF_IconEditIcon(g_EnvGraphIcon[2].nIdx, g_EnvGraphIcon[2].nIconOn);
    } else {
        BF_IconEditIcon(g_EnvGraphIcon[2].nIdx, g_EnvGraphIcon[2].nIconOff);
    }
}

/*
================
SetEnvelopeOffset

Moves a point in time. Returns 0 if it would fall on its neighbour
================
*/
static int SetEnvelopeOffset(ENVELOPE *pEnv, int nIdx, short nOffset)
{
    if (nIdx > 0) {
        if (nOffset == pEnv->points[nIdx - 1].offset) {
            return 0;
        }
    }
    if (pEnv->nrpoints - 1 > nIdx) {
        if (nOffset == pEnv->points[nIdx + 1].offset) {
            return 0;
        }
    }
    pEnv->points[nIdx].offset = nOffset;
    return 1;
}

/*
================
get_envelope_edit_button_index
================
*/
int get_envelope_edit_button_index(struct _BUTTON_ *btn)
{
    int i;

    for (i = 0; i < nr_envelope_edit_buttons; i++) {
        if (envelope_edit_button[i] == btn) {
            return i;
        }
    }
    return -1;
}

/*
================
process_envelope_edit_button_click

A click takes a point along with the pointer, the next one lets it go
================
*/
void process_envelope_edit_button_click(struct _BUTTON_ *btn)
{
    if (envelope_point_index == -1) {
        EnvelopeURPrime(-1);

        envelope_point_index = get_envelope_edit_button_index(btn);
        envelope_point_highlight = envelope_point_index;
        set_pointer_bounds(0x1070, 3856, 7856, 0x1680);

        g_bJustSelectedPoint = 1;
        *controller1.ONaction_btn = 0;
        comms_play_vag(5);
    } else {
        set_pointer_bounds_to_default();
        envelope_point_index = -1;
    }
}

/*
================
process_envelope_edit_button_over
================
*/
void process_envelope_edit_button_over(struct _BUTTON_ *btn)
{
    over_button_nr = get_envelope_edit_button_index(btn);
}

/*
================
process_envelope_edit_button_notover
================
*/
void process_envelope_edit_button_notover(struct _BUTTON_ *btn)
{
    over_button_nr = -1;
}

/*
================
envelope_library_click_action
================
*/
void envelope_library_click_action(char *fullpath, char *name, int index)
{
    int nNewEnv = LoadEnvelope(fullpath, g_nCurEnvType);

    if (nNewEnv > 0) {
        unused_env_keep = nNewEnv;
        EnvelopeURPrime(-1);
        *GetCurrentEnvelopeIndex() = CloneEnvelope(nNewEnv);
        envelope_point_highlight = 0;
        unused_env_keep = -1;

        SetEnvLoopIcon(envelope_ptr[*GetCurrentEnvelopeIndex()]->loop);
    }
}

/*
================
envelope_change_pos
================
*/
void envelope_change_pos(eEnvDrawType nWhich)
{
    int i;

    switch (nWhich) {
    case ENVDRAWTYPE_SMALL:
        p_envelope_editor_position = &envelope_editor_position_small;
        for (i = 0; i < 224; i++) {
            envelope_lines->line_set->line_list[i].xyz1.z = 2701;
            envelope_lines->line_set->line_list[i].xyz2.z = 2701;
        }

        for (i = 0; i < 64; i++) {
            envelope_edit_sprites->sprite_set->sprite_list[i].xyz2.z = 2701;
        }
        break;
    case ENVDRAWTYPE_BIG:
        p_envelope_editor_position = &envelope_editor_position_main;
        for (i = 0; i < 224; i++) {
            envelope_lines->line_set->line_list[i].xyz1.z = 1304;
            envelope_lines->line_set->line_list[i].xyz2.z = 1304;
        }

        for (i = 0; i < 64; i++) {
            envelope_edit_sprites->sprite_set->sprite_list[i].xyz2.z = 1305;
        }
        break;
    default:
        scePrintf("Bad drop thru @ %s, %d\n", "envelopeedit.c", 477);
    }
}

/*
================
initialise_envelope_edit
================
*/
void initialise_envelope_edit(void)
{
    int i;

    envelope_lines = create_line_list(224);
    envelope_lines->nr_lines = 0;

    for (i = 0; i < 224; i++) {
        envelope_lines->line_set->line_list[i].rgb.r = 20;
        envelope_lines->line_set->line_list[i].rgb.g = 111;
        envelope_lines->line_set->line_list[i].rgb.b = 127;
    }

    envelope_edit_sprites = create_sprite_list(64, 4, 4);
    envelope_edit_sprites->nr_sprites = 0;

    for (i = 0; i < 64; i++) {
        envelope_edit_sprites->sprite_set->sprite_list[i].rgb.r = 40;
        envelope_edit_sprites->sprite_set->sprite_list[i].rgb.g = 223;
        envelope_edit_sprites->sprite_set->sprite_list[i].rgb.b = 255;
    }

    for (i = 0; i < 32; i++) {
        envelope_edit_button[i] = Create_Button(0, 0, 0, 0, process_envelope_edit_button_click, NULL,
                process_envelope_edit_button_over, process_envelope_edit_button_notover, 1, NULL, NO_MESSAGE);

        Button_Status(envelope_edit_button[i], 0);
    }

    envelope_change_pos(ENVDRAWTYPE_SMALL);

    nr_envelope_edit_buttons = 0;
    envelope_point_index = -1;
    envelope_point_highlight = 0;

    set_library_click_action(5, envelope_library_click_action);
}

/*
================
envelope_editor_update

Builds the picture of the envelope, and handles the pointer: moves the chosen point, makes a new one or deletes one.
With edit_or_view, and for the three default envelopes, nothing can be changed
================
*/
int envelope_editor_update(ENVELOPE *envelope, int edit_or_view, int envelope_type)
{
    int i;
    int x;
    int y;
    int bConstant;
    int pixW;
    int pixH;
    float vScale;
    float hScale;

    envelope_lines->nr_lines = 0;
    envelope_edit_sprites->nr_sprites = 0;

    if (!envelope || envelope_type == ENVELOPE_TYPE_NONE) {
        return 0;
    }
    if (edit_or_view || envelope == envelope_ptr[default_pitch_envelope]
            || envelope == envelope_ptr[default_pan_envelope] || envelope == envelope_ptr[default_volume_envelope]) {
        bConstant = 1;
    } else {
        bConstant = 0;
    }
    pixH = p_envelope_editor_position->y2 - p_envelope_editor_position->y1;
    pixW = p_envelope_editor_position->x2 - p_envelope_editor_position->x1;

    vScale = (float) pixH / (abs(envelope->HighValue) + abs(envelope->LowValue));
    hScale = (float) pixW / envelope->points[envelope->nrpoints - 1].offset;

    pixH = (int) (pixH + envelope->LowValue * vScale);
    x = 0;
    y = pixH;

    nr_envelope_edit_buttons = 0;
    for (i = 0; i < nr_envelope_edit_buttons; i++) {
        Button_Status(envelope_edit_button[i], 0);
    }
    for (i = 0; envelope->nrpoints > i; i++) {
        int line_count;
        int hcalc;
        int vcalc;
        int buttonX;
        int buttonY;

        hcalc = (int) (envelope->points[i].offset * hScale);
        vcalc = (int) (pixH - envelope->points[i].value * vScale);
        buttonX = p_envelope_editor_position->x1 - 27648 + hcalc;
        buttonY = p_envelope_editor_position->y1 - 28672 + vcalc;

        envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].xyz1.x = buttonX + 27616;
        envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].xyz1.y = ((buttonY - 24) >> 4)
                * 16 + 28672;
        envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].xyz2.x = buttonX + 27680;
        envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].xyz2.y = ((buttonY + 24) >> 4)
                * 16 + 28672;

        if (i == envelope_point_highlight) {
            envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].rgb.r = 255;
            envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].rgb.g = 0;
            envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].rgb.b = 0;
        } else {
            envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].rgb.r = 40;
            envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].rgb.g = 223;
            envelope_edit_sprites->sprite_set->sprite_list[envelope_edit_sprites->nr_sprites].rgb.b = 255;
        }

        envelope_edit_sprites->nr_sprites++;

        Change_Button_Parameters(envelope_edit_button[nr_envelope_edit_buttons], (buttonX - 64) >> 4,
                (buttonY - 48) >> 4, 8, 6, process_envelope_edit_button_click, NULL, process_envelope_edit_button_over,
                process_envelope_edit_button_notover, envelope_point_index == -1, NULL);

        Button_Status(envelope_edit_button[nr_envelope_edit_buttons], 1);
        nr_envelope_edit_buttons++;

        for (line_count = -1; line_count < 2; line_count++) {
            envelope_lines->line_set->line_list[envelope_lines->nr_lines].xyz1.x = p_envelope_editor_position->x1 + x;
            envelope_lines->line_set->line_list[envelope_lines->nr_lines].xyz1.y = p_envelope_editor_position->y1 + y
                    + (line_count << 4);
            envelope_lines->line_set->line_list[envelope_lines->nr_lines].xyz2.x = p_envelope_editor_position->x1
                    + hcalc;
            envelope_lines->line_set->line_list[envelope_lines->nr_lines].xyz2.y = p_envelope_editor_position->y1
                    + vcalc + (line_count << 4);

            envelope_lines->nr_lines++;
        }

        x = hcalc;
        y = vcalc;
    }

    if (envelope_point_index == -1) {
        int x1;
        int y1;
        int x2;
        int y2;
        int px;
        int py;

        if (*controller1.ONaction_btn) {
            if (envelope->nrpoints < 32) {
                x1 = p_envelope_editor_position->x1 - 27648;
                y1 = p_envelope_editor_position->y1 - 28672;
                x2 = p_envelope_editor_position->x2 - 27648;
                y2 = p_envelope_editor_position->y2 - 28672;
                px = pointer.x + 27648 - p_envelope_editor_position->x1;
                py = pointer.y + 28672 - p_envelope_editor_position->y1;

                if (pointer.x >= x1 && pointer.y >= y1 && pointer.x <= x2 && pointer.y <= y2) {
                    int min = x2 - x1;
                    int index;

                    for (i = 0; i < nr_envelope_edit_buttons; i++) {
                        int distance = envelope_edit_button[i]->x - pointer.x;

                        distance = abs(distance);
                        if (distance < min) {
                            min = distance;
                            index = i;
                        }
                    }

                    if (min >= 257) {
                        if (bConstant) {
                            bConstant = 2;
                        } else {
                            short nOffset;

                            EnvelopeURPrime(-1);

                            if (envelope_edit_button[index]->x > pointer.x) {
                                memmove(&envelope->points[index + 1], &envelope->points[index], (31 - index) * 4);
                                nOffset = (int) (px / hScale);
                                envelope->points[index].value = (int) ((p_envelope_editor_position->y2
                                        - p_envelope_editor_position->y1 - py) / vScale);
                                envelope->points[index].value += envelope->LowValue;
                                envelope->nrpoints++;

                                envelope_point_index = index;
                            } else {
                                memmove(&envelope->points[index + 2], &envelope->points[index + 1], (30 - index) * 4);
                                nOffset = (int) (px / hScale);
                                envelope->points[index + 1].value = (int) ((p_envelope_editor_position->y2
                                        - p_envelope_editor_position->y1 - py) / vScale);
                                envelope->points[index + 1].value += envelope->LowValue;
                                envelope->nrpoints++;

                                envelope_point_index = index + 1;
                            }

                            if (!SetEnvelopeOffset(envelope, envelope_point_index, nOffset)) {
                                scePrintf("Error creating envelope point\n");
                            }
                            set_pointer_bounds(0x1070, 3856, 7856, 5776);

                            comms_play_vag(5);
                            g_bJustSelectedPoint = 1;
                            envelope_point_highlight = envelope_point_index;
                        }
                    }
                }
            }
        } else if (*controller1.ONdelete_btn) {
            if (over_button_nr != -1 && over_button_nr && over_button_nr != envelope->nrpoints - 1) {
                if (bConstant) {
                    bConstant = 2;
                } else {
                    EnvelopeURPrime(-1);

                    memmove(&envelope->points[over_button_nr], &envelope->points[over_button_nr + 1],
                            (31 - over_button_nr) * 4);
                    envelope->nrpoints--;
                }

                envelope_point_highlight = over_button_nr - 1;
            }
        }
    } else {
        int x2;
        int y2;
        int px;
        int py;

        if (*controller1.OFFaction_btn && g_bJustSelectedPoint) {
            g_bJustSelectedPoint = 0;
        } else if (*controller1.ONaction_btn || *controller1.OFFcancel_btn) {
            callback_endmovept();
            envelope_point_index = -1;
            set_pointer_bounds_to_default();
            *controller1.ONaction_btn = *controller1.OFFcancel_btn = 0;
            comms_play_vag(16);
        }
        x2 = p_envelope_editor_position->x2 - p_envelope_editor_position->x1;
        y2 = p_envelope_editor_position->y2 - p_envelope_editor_position->y1;

        px = pointer.x + 27648 - p_envelope_editor_position->x1;
        py = pointer.y + 28672 - p_envelope_editor_position->y1;

        if (px < 0 && px >= -31) {
            px = 0;
        }
        if (py < 0 && py >= -31) {
            py = 0;
        }
        if (px > x2 && x2 - px < 32) {
            px = x2;
        }
        if (py > y2 && y2 - py < 32) {
            py = y2;
        }
        if (px >= 0 && py >= 0 && px <= x2 && py <= y2) {
            if (bConstant) {
                bConstant = 2;
            } else {
                if (envelope_point_index) {
                    if (envelope_point_index != envelope->nrpoints - 1) {
                        short nOffset;

                        if (px / hScale <= envelope->points[envelope_point_index - 1].offset) {
                            nOffset = envelope->points[envelope_point_index - 1].offset;
                        } else if (px / hScale >= envelope->points[envelope_point_index + 1].offset) {
                            nOffset = envelope->points[envelope_point_index + 1].offset;
                        } else {
                            nOffset = (int) (px / hScale);
                        }
                        SetEnvelopeOffset(envelope, envelope_point_index, nOffset);
                    }
                }

                if (envelope_point_index != envelope->nrpoints - 1 || envelope_type != ENVELOPE_TYPE_VOLUME) {
                    envelope->points[envelope_point_index].value = (int) ((y2 - py) / vScale);
                    envelope->points[envelope_point_index].value += envelope->LowValue;
                }
            }
        }
    }

    if (bConstant == 2) {
        scePrintf("Should create new envelope after this action\n");
        return 1;
    }

    return 0;
}

/*
================
render_envelope_edit
================
*/
void render_envelope_edit(void)
{
    int i;

    if (*GetCurrentEnvelopeIndex() > 0) {
        for (i = 0; i < nr_envelope_edit_buttons; i++) {
            Process_Button(envelope_edit_button[i]);
        }
    }
    render_line_list(envelope_lines);
    render_sprite_list(envelope_edit_sprites);
}

/*
================
SetNewEnvelope
================
*/
void SetNewEnvelope(eEnvelopeTypes nType)
{
    if (nType == g_nCurEnvType) {
        return;
    } else {
        if (*GetCurrentEnvelopeIndex()) {
            EnvelopeStats(2);
        }

        g_nCurEnvType = nType;
        if (*GetCurrentEnvelopeIndex()) {
            EnvelopeStats(0);
        } else {
            g_nCurEnvType = ENVELOPE_TYPE_NONE;
        }
        envelope_point_highlight = 0;
    }
}

/*
================
EnvelopeStatsBuildParams
================
*/
static void EnvelopeStatsBuildParams(void)
{
    ENVELOPE *pEnv = envelope_ptr[*GetCurrentEnvelopeIndex()];

    g_EnvParams.nTime = pEnv->HighValue;
    g_EnvParams.fTime1 = pEnv->NrCalls * 0.01f;

    if (envelope_point_highlight >= 0) {
        g_EnvParams.fTime2 = pEnv->points[envelope_point_highlight].offset * 0.01f;
        g_EnvParams.nPercent = pEnv->points[envelope_point_highlight].value * 100 / (pEnv->HighValue - pEnv->LowValue);

        if (g_nCurEnvType != ENVELOPE_TYPE_VOLUME) {
            g_EnvParams.nPercent += 50;
        }
    }
}

/*
================
EnvelopeParamChange
================
*/
static void EnvelopeParamChange(int nWhich, int nDiff)
{
    int nButton = -1;

    if (nWhich == 0) {
        if (nDiff > 0) {
            nButton = 5;
        }
    } else if (nWhich == 2) {
        if (nDiff > 0) {
            nButton = 3;
        }
    }
    ASSERT(nButton >= 0);
    EnvGraphButtonClick(g_EnvGraphIcon[nButton].pButton);
}

/*
================
EnvGraphButtonClick

The seven buttons: next and previous point, loop, longer and shorter, larger and smaller pitch range. A length or range
that isn't in the table is taken for the nearest one
================
*/
static void EnvGraphButtonClick(BUTTON *pBtn)
{
    int i;
    ENVELOPE **ppEnv = &envelope_ptr[*GetCurrentEnvelopeIndex()];

    switch ((int) pBtn->data_store) {
    case 0:
        if (++envelope_point_highlight >= (*ppEnv)->nrpoints) {
            envelope_point_highlight = 0;
        }
        break;
    case 1:
        if (--envelope_point_highlight < 0) {
            envelope_point_highlight = (*ppEnv)->nrpoints - 1;
        }
        break;
    case 2:
        EnvelopeURPrime(1);
        (*ppEnv)->loop = !(*ppEnv)->loop;

        SetEnvLoopIcon((*ppEnv)->loop);
        break;
    case 3:
    case 4:
        {
            static const int nTimeValues[10] = { 13, 25, 50, 100, 200, 400, 800, 1600, 3200, 6400 };
            int nDir;
            int nError;
            int nBest;

            nDir = pBtn->data_store == (void *) 3 ? 1 : -1;

            EnvelopeURPrime(2);
            nError = (*ppEnv)->NrCalls - nTimeValues[0] < 0 ? nTimeValues[0] - (*ppEnv)->NrCalls
                    : (*ppEnv)->NrCalls - nTimeValues[0];
            nBest = 0;

            for (i = 0; i < 10; i++) {
                if ((*ppEnv)->NrCalls == nTimeValues[i]) {
                    break;
                } else {
                    if (((*ppEnv)->NrCalls - nTimeValues[i] < 0 ? nTimeValues[i] - (*ppEnv)->NrCalls
                            : (*ppEnv)->NrCalls - nTimeValues[i]) < nError) {
                        nError = (*ppEnv)->NrCalls - nTimeValues[i] < 0 ? nTimeValues[i] - (*ppEnv)->NrCalls
                                : (*ppEnv)->NrCalls - nTimeValues[i];
                        nBest = i;
                    }
                }
            }

            if (i == 10) {
                i = nBest - nDir < 0 ? 0 : nBest - nDir > 9 ? 9 : nBest - nDir;
            }

            if (nDir < 0 && i == 0) {
                i = 9;
            } else if (nDir > 0 && i == 9) {
                i = 0;
            } else {
                i += nDir;
            }
            {
                float fScale;
                ENVELOPE_BD Points[32];
                int nOldNrCalls;

                fScale = (float) nTimeValues[i] / (*ppEnv)->NrCalls;

                nOldNrCalls = (*ppEnv)->NrCalls;

                memcpy(Points, (*ppEnv)->points, sizeof(Points));
                (*ppEnv)->NrCalls = nTimeValues[i];

                for (i = 0; (*ppEnv)->nrpoints > i; i++) {
                    float fNewVal;

                    fNewVal = (*ppEnv)->points[i].offset * fScale;

                    if (!SetEnvelopeOffset(*ppEnv, i, fNewVal + 0.5f)) {
                        (*ppEnv)->NrCalls = nOldNrCalls;
                        memcpy((*ppEnv)->points, Points, sizeof((*ppEnv)->points));
                        comms_play_vag(0);
                        break;
                    }
                }
            }
        }
        break;
    case 5:
    case 6:
        {
            static const int nPitchValues[20] = { 16, 32, 64, 128, 256, 384, 512, 640, 768, 896, 1024, 1152, 1280, 1408,
                    1536, 3072, 4608, 6144, 7680, 9216 };
            int nDir;
            int nError;
            int nBest;
            int j;

            nDir = pBtn->data_store == (void *) 5 ? 1 : -1;

            EnvelopeURPrime(3);
            nError = (*ppEnv)->HighValue - nPitchValues[0] < 0 ? nPitchValues[0] - (*ppEnv)->HighValue
                    : (*ppEnv)->HighValue - nPitchValues[0];
            nBest = 0;

            for (i = 0; i < 20; i++) {
                if (nPitchValues[i] == (*ppEnv)->HighValue) {
                    break;
                } else {
                    if (((*ppEnv)->HighValue - nPitchValues[i] < 0 ? nPitchValues[i] - (*ppEnv)->HighValue
                            : (*ppEnv)->HighValue - nPitchValues[i]) < nError) {
                        nError = (*ppEnv)->HighValue - nPitchValues[i] < 0 ? nPitchValues[i] - (*ppEnv)->HighValue
                                : (*ppEnv)->HighValue - nPitchValues[i];
                        nBest = i;
                    }
                }
            }

            if (i == 20) {
                i = nBest - nDir < 0 ? 0 : nBest - nDir > 19 ? 19 : nBest - nDir;
            }

            if (nDir < 0 && i == 0) {
                i = 19;
            } else if (nDir > 0 && i == 19) {
                i = 0;
            } else {
                i += nDir;
            }
            {
                float fScale;

                fScale = (float) nPitchValues[i] / (*ppEnv)->HighValue;

                for (j = 0; (*ppEnv)->nrpoints > j; j++) {
                    (*ppEnv)->points[j].value = (int) ((*ppEnv)->points[j].value * fScale);
                }
                (*ppEnv)->HighValue = nPitchValues[i];
                (*ppEnv)->LowValue = -nPitchValues[i];
                break;
            }
        }
    default:
        scePrintf("Bad drop through @ %s, %d\n", "envelopeedit.c", 1083);
    }
}

/*
================
EnvStatButtonClick
================
*/
static void EnvStatButtonClick(BUTTON *pBtn)
{
    EnvelopeParamChange((int) pBtn->data_store, 1);
}

/*
================
EnvGraphButtonOver
================
*/
static void EnvGraphButtonOver(BUTTON *pBtn)
{
    g_nCurEnvIcon = (int) pBtn->data_store;
}

/*
================
EnvGraphButtonNotOver
================
*/
static void EnvGraphButtonNotOver(BUTTON *pBtn)
{
    g_nCurEnvIcon = -1;
    g_nCurEnvIconRepeat = 0;
}

/*
================
EnvelopeStats

The numbers beside the envelope. nMode: 0 makes the icons, 1 shows the numbers, 2 removes the icons
================
*/
static void EnvelopeStats(int nMode)
{
    static const int nIcons[4][4] = { { 0 }, { 0, 1, 1, 1 }, { 1, 1, 1, 1 }, { 0, 1, 1, 1 } };
    int i;
    int nDims[2];
    char Buffer[32];

    if (nMode == 0) {
        for (i = 0; i < 8; i++) {
            if (nIcons[g_nCurEnvType][i >> 1] == 0) {
                g_EnvStats[i].nIdx = -1;
                g_EnvStats[i].pButton = NULL;
            } else {
                unsigned int nColour;

                nColour = i & 1 ? 0x20FFDF28 : 0x80FFDF28;

                g_EnvStats[i].nIdx = BF_IconPrint(g_EnvStats[i].nIconOn, g_EnvStats[i].nPosX, g_EnvStats[i].nPosY, 2701,
                        nColour, g_EnvStats[i].nFlipType);

                BF_IconGetSize(g_EnvStats[i].nIconOn, nDims, &nDims[1]);

                if (!(i & 1)) {
                    int bDoFunc;
                    int nToolTip;

                    bDoFunc = i < 4;
                    nToolTip = g_EnvStats[i].tooltip;

                    if (i == 6) {
                        if (g_nCurEnvType == ENVELOPE_TYPE_PITCH) {
                            nToolTip++;
                        } else if (g_nCurEnvType == ENVELOPE_TYPE_PAN) {
                            nToolTip += 2;
                        }
                    }

                    g_EnvStats[i].pButton = Create_Button(g_EnvStats[i].nPosX, g_EnvStats[i].nPosY, nDims[0], nDims[1],
                            bDoFunc ? EnvStatButtonClick : NULL, NULL, bDoFunc ? EnvGraphButtonOver : NULL,
                            bDoFunc ? EnvGraphButtonNotOver : NULL, 1, NULL, nToolTip);

                    g_EnvStats[i].pButton->data_store = (void *) i;
                }
            }
        }

        if (g_nCurEnvType == ENVELOPE_TYPE_PITCH) {
            BF_IconEditRGBA(g_EnvGraphIcon[5].nIdx, 0x80FFDF28);
            BF_IconEditRGBA(g_EnvGraphIcon[6].nIdx, 0x80FFDF28);
        } else {
            BF_IconEditRGBA(g_EnvGraphIcon[5].nIdx, 0x40FFDF28);
            BF_IconEditRGBA(g_EnvGraphIcon[6].nIdx, 0x40FFDF28);
        }

        SetEnvLoopIcon(envelope_ptr[*GetCurrentEnvelopeIndex()]->loop);

        current_library = 5;
        switch ((int) g_nCurEnvType) {
        case ENVELOPE_TYPE_PITCH:
            bass_button_click(NULL);
            break;
        case ENVELOPE_TYPE_PAN:
            melody_button_click(NULL);
            break;
        case ENVELOPE_TYPE_VOLUME:
            rhythm_button_click(NULL);
            break;
        }
        return;
    } else if (nMode == 2) {
        for (i = 0; i < 8; i++) {
            BF_IconUnPrint(&g_EnvStats[i].nIdx);
            Destroy_Button(g_EnvStats[i].pButton);
            g_EnvStats[i].pButton = NULL;
        }

        return;
    }

    for (i = 0; i < 8; i++) {
        if (g_EnvStats[i].pButton) {
            Process_Button(g_EnvStats[i].pButton);
        }
    }

    EnvelopeStatsBuildParams();
    switch ((int) g_nCurEnvType) {
    case ENVELOPE_TYPE_PITCH:
        if (g_EnvParams.nTime < 128) {
            sprintf(Buffer, "1/%d", 128 / g_EnvParams.nTime);
        } else {
            sprintf(Buffer, "%d", g_EnvParams.nTime >> 7);
        }
        BF_FntPrint(Buffer, g_EnvStats[0].nPosX + 28, g_EnvStats[0].nPosY + g_nEnvYOffs, 2701,
                (g_nEnvAlpha << 24) | 0xFFDF28, FONT_SIZE_NORM);
        // fall through
    case ENVELOPE_TYPE_VOLUME:
    case ENVELOPE_TYPE_PAN:
        if (g_EnvParams.fTime1 < 0.14f) {
            sprintf(Buffer, ".125sec");
        } else if (g_EnvParams.fTime1 < 0.999f) {
            sprintf(Buffer, "0.%dsec", (int) ((g_EnvParams.fTime1 + 0.005f) * 100.0f));
        } else {
            sprintf(Buffer, "%.0f sec", g_EnvParams.fTime1);
        }
        BF_FntPrint(Buffer, g_EnvStats[2].nPosX + 28, g_EnvStats[2].nPosY + g_nEnvYOffs, 2701,
                (g_nEnvAlpha << 24) | 0xFFDF28, FONT_SIZE_NORM);

        if (envelope_point_highlight >= 0) {
            sprintf(Buffer, "%2.2f sec", g_EnvParams.fTime2);

            BF_FntPrint(Buffer, g_EnvStats[4].nPosX + 28, g_EnvStats[4].nPosY + g_nEnvYOffs, 2701,
                    (g_nEnvAlpha << 24) | 0xFFDF28, FONT_SIZE_NORM);

            if (g_nCurEnvType == ENVELOPE_TYPE_PAN) {
                if (g_EnvParams.nPercent < 50) {
                    sprintf(Buffer, "%d%% %s", 100 - g_EnvParams.nPercent * 2, language[LANG_RIGHT].string);
                } else if (g_EnvParams.nPercent >= 51) {
                    sprintf(Buffer, "%d%% %s", g_EnvParams.nPercent * 2 - 100, language[LANG_LEFT].string);
                } else {
                    sprintf(Buffer, "0%%");
                }
            } else {
                sprintf(Buffer, "%d%%", g_EnvParams.nPercent);
            }
            BF_FntPrint(Buffer, g_EnvStats[6].nPosX + 28, g_EnvStats[6].nPosY + g_nEnvYOffs, 2701,
                    (g_nEnvAlpha << 24) | 0xFFDF28, FONT_SIZE_NORM);
        }

        break;
    }
}

/*
================
envedit_init
================
*/
int envedit_init(void)
{
    int i;
    int nDims[2];

    for (i = 0; i < 7; i++) {
        BF_IconGetSize(g_EnvGraphIcon[i].nIconOn, nDims, &nDims[1]);

        g_EnvGraphIcon[i].nIdx = BF_IconPrint(g_EnvGraphIcon[i].nIconOn, g_EnvGraphIcon[i].nPosX,
                g_EnvGraphIcon[i].nPosY, 1302, 0x80FFDF28, g_EnvGraphIcon[i].nFlipType);

        g_EnvGraphIcon[i].pButton = Create_Button(g_EnvGraphIcon[i].nPosX, g_EnvGraphIcon[i].nPosY, nDims[0], nDims[1],
                EnvGraphButtonClick, NULL, EnvGraphButtonOver, EnvGraphButtonNotOver, 1, NULL,
                g_EnvGraphIcon[i].tooltip);

        g_EnvGraphIcon[i].pButton->data_store = (void *) i;
    }

    if (g_nCurEnvType == ENVELOPE_TYPE_PITCH) {
        BF_IconEditRGBA(g_EnvGraphIcon[5].nIdx, 0x80FFDF28);
        BF_IconEditRGBA(g_EnvGraphIcon[6].nIdx, 0x80FFDF28);
    } else {
        BF_IconEditRGBA(g_EnvGraphIcon[5].nIdx, 0x40FFDF28);
        BF_IconEditRGBA(g_EnvGraphIcon[6].nIdx, 0x40FFDF28);
    }

    SetEnvLoopIcon(envelope_ptr[*GetCurrentEnvelopeIndex()]->loop);
    envelope_change_pos(ENVDRAWTYPE_BIG);

    g_nCurEnvIcon = -1;
    g_nCurEnvIconRepeat = 0;
    g_bDrawEnv = 1;
    g_nEnvYOffs = 0;
    g_nEnvAlpha = 128;

    return 1;
}

/*
================
envedit_loop
================
*/
int envedit_loop(void)
{
    int i;

    if (g_bDrawEnv == 0) {
        envelope_change_pos(ENVDRAWTYPE_SMALL);
        envelope_editor_update(NULL, 0, 0);
    } else {
        envelope_editor_update(envelope_ptr[*GetCurrentEnvelopeIndex()], 0, g_nCurEnvType);
        render_envelope_edit();
    }

    EnvelopeStats(1);

    for (i = 0; i < 7; i++) {
        if (g_nCurEnvType != ENVELOPE_TYPE_PITCH && i >= 5) {
            break;
        }
        if (g_EnvGraphIcon[i].pButton) {
            Process_Button(g_EnvGraphIcon[i].pButton);
        }
    }
    if (*controller1.OFFcancel_btn) {
        if (modecontrol_change_mode(14) == 1) {
            *controller1.OFFcancel_btn = 0;
        }
    }
    return 1;
}

/*
================
envedit_close
================
*/
int envedit_close(void)
{
    int i;

    for (i = 0; i < 7; i++) {
        BF_IconUnPrint(&g_EnvGraphIcon[i].nIdx);
    }
    envelope_change_pos(ENVDRAWTYPE_SMALL);
    envelope_editor_update(envelope_ptr[*GetCurrentEnvelopeIndex()], 0, g_nCurEnvType);

    SetNewEnvelope(ENVELOPE_TYPE_NONE);
    g_bDrawEnv = 0;
    envelope_point_index = -1;
    envelope_point_highlight = -1;
    g_nLastURAction = -1;
    g_bJustSelectedPoint = 0;

    set_pointer_bounds_to_default();

    return 1;
}

/*
================
envedit_can_close
================
*/
int envedit_can_close(void)
{
    if (envelope_point_index != -1) {
        return 0;
    }
    return 1;
}

/*
================
envedit_has_changed
================
*/
int envedit_has_changed(void)
{
    int i;
    int j;
    INSTRUMENT *pInst;
    ENVELOPE *pEnv;
    ENVELOPE *pOrig;

    pInst = instrument_ptr[current_instrument_nr];

    for (i = 0; i < 3; i++) {
        if (i == 0) {
            pOrig = &g_OrigVolE;
            pEnv = envelope_ptr[pInst->volume_envelope];
        } else if (i == 1) {
            pOrig = &g_OrigPitE;
            pEnv = envelope_ptr[pInst->pitch_envelope];
        } else if (i == 2) {
            pOrig = &g_OrigPanE;
            pEnv = envelope_ptr[pInst->pan_envelope];
        }
        if (pEnv->HighValue != pOrig->HighValue) {
            return 1;
        } else if (pEnv->LowValue != pOrig->LowValue) {
            return 1;
        } else if (pEnv->NrCalls != pOrig->NrCalls) {
            return 1;
        } else if (pEnv->sustain != pOrig->sustain) {
            return 1;
        } else if (pEnv->nrpoints != pOrig->nrpoints) {
            return 1;
        } else if (pEnv->loop != pOrig->loop) {
            return 1;
        } else if (pEnv->delay != pOrig->delay) {
            return 1;
        }
        for (j = 0; pEnv->nrpoints > j; j++) {
            if (pEnv->points[j].offset != pOrig->points[j].offset) {
                return 1;
            } else if (pEnv->points[j].value != pOrig->points[j].value) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
envedit_top_offs
================
*/
int envedit_top_offs(int x, int y, int z, unsigned char alpha)
{
    return 1;
}

/*
================
envedit_bot_offs
================
*/
int envedit_bot_offs(int x, int y, int z, unsigned char alpha)
{
    int i;

    g_bDrawEnv = alpha >= 127;
    g_nEnvAlpha = alpha;
    g_nEnvYOffs = y;

    for (i = 0; i < 7; i++) {
        BF_IconEdit(g_EnvGraphIcon[i].nIdx, g_EnvGraphIcon[i].nPosX, g_EnvGraphIcon[i].nPosY + y, 1302,
                (alpha << 24) | 0xFFDF28, 0);
    }

    for (i = 0; i < 8; i++) {
        BF_IconEditRGBA(g_EnvStats[i].nIdx, (alpha << 24) | 0xFFDF28);
    }
    return 1;
}

/*
================
SampFxUR
================
*/
static int SampFxUR(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, g_nSampFxVal, 0, 0, 0, 0, 0, SampFxUR, NULL, NULL, NULL);

    g_nSampFxVal = a;
    set_slider_value(g_nSampSlider, g_nSampFxVal);

    return 1;
}

/*
================
SampFxSliderCB
================
*/
static void SampFxSliderCB(int nValue)
{
    if (*controller1.ONaction_btn) {
        reset_undo_buffer();
        undoredo_add_item(2, g_nSampFxVal, 0, 0, 0, 0, 0, SampFxUR, NULL, NULL, NULL);
    }

    g_nSampFxVal = nValue;
}

/*
================
sampfx_init
================
*/
int sampfx_init(void)
{
    int i;
    int nDims[2];

    DestroyGraphBack();
    g_nSampFxVal = (int) (instrument_ptr[current_instrument_nr]->effect_chain_vol_1L * 100.0f / 32767.0f + 0.5f);
    g_nSampAlpha = 128;

    for (i = 0; i < 4; i++) {
        g_SampFxEdit[i].nIdx = BF_IconPrint(g_SampFxEdit[i].nIconOn, g_SampFxEdit[i].nPosX, g_SampFxEdit[i].nPosY, 1305,
                0x80FFDF28, 0);

        BF_IconGetSize(g_SampFxEdit[i].nIconOn, nDims, &nDims[1]);
        g_SampFxEdit[i].pButton = Create_Button(g_SampFxEdit[i].nPosX, g_SampFxEdit[i].nPosY, nDims[0], nDims[1], NULL,
                NULL, NULL, NULL, 1, NULL, g_SampFxEdit[i].tooltip);
    }

    for (i = 0; i < 5; i++) {
        if (i < 2) {
            continue;
        } else if (i == 2) {
            g_nSampSlider = create_slider(g_SampFxSlider[0].nPosX, g_SampFxSlider[0].nPosY, g_SampFxSlider[2].nPosX,
                    g_SampFxSlider[0].nPosY, 2700, 0, 0, 100, g_nSampFxVal, SampFxSliderCB, g_SampFxSlider[0].nIconOn,
                    g_SampFxSlider[0].tooltip, g_SampFxSlider[2].nIconOn, g_SampFxSlider[2].tooltip,
                    g_SampFxSlider[1].nIconOn, g_SampFxSlider[1].tooltip, 0);
        } else {
            g_SampFxSlider[i].nIdx = BF_IconPrint(g_SampFxSlider[i].nIconOn, g_SampFxSlider[i].nPosX,
                    g_SampFxSlider[i].nPosY, 2700, 0x80FFDF28, 0);

            BF_IconGetSize(g_SampFxSlider[i].nIconOn, nDims, &nDims[1]);
            g_SampFxSlider[i].pButton = Create_Button(g_SampFxSlider[i].nPosX, g_SampFxSlider[i].nPosY, nDims[0],
                    nDims[1], NULL, NULL, NULL, NULL, 1, NULL, g_SampFxSlider[i].tooltip);

            g_SampFxSlider[i].pButton->data_store = (void *) (i != 0);
        }
    }
    g_pFxLines = create_line_list(12);
    for (i = 0; i < g_pFxLines->max_lines; i++) {
        g_pFxLines->line_set->line_list[i].xyz1.z = 1305;
        g_pFxLines->line_set->line_list[i].xyz2.z = 1305;
    }

    BF_IconGetSize(ICON_INST_TRIMON, g_nFxIconDims, &g_nFxIconDims[1]);

    return 1;
}

/*
================
RenderSfxDisplay

Draws the four effects with their values, and lines between those that are on
================
*/
static void RenderSfxDisplay(void)
{
    int i;
    int j;
    unsigned int nYBase;

    nYBase = (g_nSampYOffs << 4) + 28672;

    g_pFxLines->nr_lines = 0;

    for (i = 0; i < 4; i++) {
        unsigned char nAlpha;

        if (g_nPipeLineStates[i + 4]) {
            nAlpha = 128;
            BF_IconEditIcon(g_SampFxEdit[i].nIdx, g_SampFxEdit[i].nIconOn);
        } else {
            nAlpha = 40;
            BF_IconEditIcon(g_SampFxEdit[i].nIdx, g_SampFxEdit[i].nIconOff);
        }

        nAlpha = MIN(g_nSampAlpha, nAlpha);

        if (g_nPipeLineStates[i + 4]) {
            int nLineWidth = (g_SampFxEdit[1].nPosX - (g_SampFxEdit[0].nPosX + g_nFxIconDims[0])) >> 1;
            int nYOffs = g_nFxIconDims[1] >> 1;

            if (g_pFxLines->nr_lines == 0 && i > 0) {
                g_pFxLines->line_set->line_list[0].xyz1.x = ((g_SampFxEdit[i].nPosX - nLineWidth) << 4) + 27648;
                g_pFxLines->line_set->line_list[0].xyz1.y = nYBase + ((g_SampFxEdit[i].nPosY - nYOffs) << 4);

                g_pFxLines->line_set->line_list[0].xyz2.x = g_pFxLines->line_set->line_list[0].xyz1.x;
                g_pFxLines->line_set->line_list[0].xyz2.y = nYBase + ((g_SampFxEdit[i].nPosY + nYOffs) << 4);

                g_pFxLines->nr_lines++;
            }

            if (i > 0) {
                g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz1.x = ((g_SampFxEdit[i].nPosX - nLineWidth)
                        << 4) + 27648;
                g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz1.y = nYBase
                        + ((g_SampFxEdit[i].nPosY + nYOffs) << 4);

                g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz2.x = (g_SampFxEdit[i].nPosX << 4) + 27648;
                g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz2.y =
                        g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz1.y;

                g_pFxLines->nr_lines++;
            }

            if (i < 3) {
                g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz1.x = ((g_SampFxEdit[i].nPosX
                        + g_nFxIconDims[0]) << 4) + 27648;
                g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz1.y = nYBase
                        + ((g_SampFxEdit[i].nPosY + nYOffs) << 4);

                g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz2.x = ((g_SampFxEdit[i].nPosX
                        + g_nFxIconDims[0] + nLineWidth) << 4) + 27648;
                g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz2.y =
                        g_pFxLines->line_set->line_list[g_pFxLines->nr_lines].xyz1.y;

                g_pFxLines->nr_lines++;
            }
        }

        for (j = 0; j < 2; j++) {
            static const int nTable[4][2] = { { 689, 690 }, { 691, 692 }, { 693, 692 }, { 694, 693 } };
            char Buffer[32];
            int nBaseY;

            nBaseY = j ? 288 : 276;

            sprintf(Buffer, "%d%%", fx_parameters[i].slider_value[j]);
            BF_FntPrintCentre(Buffer, i * 85 + 262, i * 85 + 312, j * 24 + nBaseY + g_nSampYOffs, 1302,
                    (g_nSampAlpha << 24) | 0xFFFFFF, FONT_SIZE_SMALLER);

            BF_FntPrintCentre(language[nTable[i][j]].string, i * 85 + 262, i * 85 + 312,
                    (j * 2 + 1) * 12 + nBaseY + g_nSampYOffs, 1302, (g_nSampAlpha << 24) | 0xFFFFFF, FONT_SIZE_SMALLER);
        }
    }

    for (i = 0; i < g_pFxLines->nr_lines; i++) {
        memcpy(&g_pFxLines->line_set->line_list[i + g_pFxLines->nr_lines], &g_pFxLines->line_set->line_list[i],
                sizeof(g_pFxLines->line_set->line_list[i + g_pFxLines->nr_lines]));

        if (g_pFxLines->line_set->line_list[i].xyz1.x == g_pFxLines->line_set->line_list[i].xyz2.x) {
            g_pFxLines->line_set->line_list[i + g_pFxLines->nr_lines].xyz1.x += 16;
            g_pFxLines->line_set->line_list[i + g_pFxLines->nr_lines].xyz2.x += 16;
        } else {
            g_pFxLines->line_set->line_list[i + g_pFxLines->nr_lines].xyz1.y += 16;
            g_pFxLines->line_set->line_list[i + g_pFxLines->nr_lines].xyz2.y += 16;
        }
    }

    g_pFxLines->nr_lines <<= 1;
    render_line_list(g_pFxLines);
}

/*
================
DoSampFxSlider
================
*/
static void DoSampFxSlider(void)
{
    int nPosX;
    char Buffer[32];

    nPosX = (int) (g_nSampFxVal * 116 / 100.0f + 0.5f);
    nPosX += 9 + g_SampFxSlider[0].nPosX;

    sprintf(Buffer, "%d%%", g_nSampFxVal);
    BF_FntPrintCentre(Buffer, g_SampFxSlider[0].nPosX + 9, g_SampFxSlider[2].nPosX, 435, 2702,
            (g_nSampAlpha << 24) | 0xFFFFFF, FONT_SIZE_NORM);

    BF_FntPrintCentre(language[WET_RATIO].string, g_SampFxSlider[0].nPosX + 9, g_SampFxSlider[2].nPosX, 450, 2702,
            (g_nSampAlpha << 24) | 0xFFFFFF, FONT_SIZE_NORM);

    instrument_ptr[current_instrument_nr]->effect_chain_vol_1L = (int) (g_nSampFxVal * 32767 / 100.0f + 0.5f);
    instrument_ptr[current_instrument_nr]->effect_chain_vol_2L = 0x7FFF
            - instrument_ptr[current_instrument_nr]->effect_chain_vol_1L;

    instrument_ptr[current_instrument_nr]->effect_chain_vol_1R =
            instrument_ptr[current_instrument_nr]->effect_chain_vol_1L;
    instrument_ptr[current_instrument_nr]->effect_chain_vol_2R =
            instrument_ptr[current_instrument_nr]->effect_chain_vol_2L;
}

/*
================
sampfx_loop
================
*/
int sampfx_loop(void)
{
    int i;

    for (i = 3; i < 5; i++) {
        Process_Button(g_SampFxSlider[i].pButton);
    }
    for (i = 0; i < 4; i++) {
        Process_Button(g_SampFxEdit[i].pButton);
    }
    RenderSfxDisplay();
    DoSampFxSlider();

    return 1;
}

/*
================
sampfx_close
================
*/
int sampfx_close(void)
{
    int i;

    CreateGraphBack();

    for (i = 0; i < 4; i++) {
        BF_IconUnPrint(&g_SampFxEdit[i].nIdx);
        Destroy_Button(g_SampFxEdit[i].pButton);
        g_SampFxEdit[i].pButton = NULL;
    }

    for (i = 3; i < 5; i++) {
        BF_IconUnPrint(&g_SampFxSlider[i].nIdx);
        Destroy_Button(g_SampFxSlider[i].pButton);
        g_SampFxSlider[i].pButton = NULL;
    }

    destroy_slider(&g_nSampSlider);

    return 1;
}

/*
================
sampfx_can_close
================
*/
int sampfx_can_close(void)
{
    return 1;
}

/*
================
sampfx_top_offs
================
*/
int sampfx_top_offs(int x, int y, int z, unsigned char alpha)
{
    return 1;
}

/*
================
sampfx_bot_offs
================
*/
int sampfx_bot_offs(int x, int y, int z, unsigned char alpha)
{
    int i;

    for (i = 0; i < 4; i++) {
        BF_IconEdit(g_SampFxEdit[i].nIdx, g_SampFxEdit[i].nPosX + x, g_SampFxEdit[i].nPosY + y, 1300,
                (alpha << 24) | 0xFFDF28, 0);
    }

    for (i = 3; i < 5; i++) {
        BF_IconEditRGBA(g_SampFxSlider[i].nIdx, (alpha << 24) | 0xFFDF28);
    }
    g_nSampYOffs = y;
    g_nSampAlpha = alpha;

    for (i = 0; i < g_pFxLines->max_lines; i++) {
        g_pFxLines->line_set->line_list[i].rgb.a = alpha;
    }
    return 1;
}
