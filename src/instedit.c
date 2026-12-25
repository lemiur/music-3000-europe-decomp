// instedit.c -- the instrument editor: a sample, three envelopes and four effects, as a row of buttons (the "pipeline")
// above the part that is being edited The editor works on a copy of the instrument. When it is closed, the copy takes
// the place of the original, or is thrown away.

#include "common.h"

static int instedit_has_changed(void);
static void pipeline_button_click(BUTTON *pButton);

GRID *g_pKeyboard = NULL;
GRID *g_pOctaves = NULL;
static int g_nOldInst = 0;
static int g_nDeleteSample = 0;
static icondata_t g_InstEditDataGraph[] = {
    { ICON_INST_TOPGRAPHHEAD, -1, 234, 241, NULL, -1, 0, NO_MESSAGE },
    { ICON_INST_MIDDLEGRAPHHEAD, -1, 234, 286, NULL, -1, 0, NO_MESSAGE },
    { ICON_INST_BOTTOMGRAPHHEAD, -1, 236, 331, NULL, -1, 0, NO_MESSAGE },
    { ICON_INST_TOPGRAPHHEAD, -1, 491, 241, NULL, -1, 2, NO_MESSAGE },
    { ICON_INST_MIDDLEGRAPHHEAD, -1, 491, 286, NULL, -1, 2, NO_MESSAGE },
    { ICON_INST_BOTTOMGRAPHHEAD, -1, 491, 331, NULL, -1, 2, NO_MESSAGE }
};
static icondata_t g_InstEditPipeline[] = {
    { ICON_INST_SAMPLEON, ICON_INST_SAMPLEOFF, 239, 109, NULL, -1, 0, TOOL_TIP_0068 },
    { ICON_INST_VOLON, ICON_INST_VOLOFF, 275, 109, NULL, -1, 0, TOOL_TIP_0069 },
    { ICON_INST_PANON, ICON_INST_PANOFF, 313, 109, NULL, -1, 0, TOOL_TIP_0070 },
    { ICON_INST_PITCHON, ICON_INST_PITCHOFF, 349, 109, NULL, -1, 0, TOOL_TIP_0071 },
    { ICON_INST_FX1ON, ICON_INST_FX1OFF, 386, 109, NULL, -1, 0, TOOL_TIP_0072 },
    { ICON_INST_FX2ON, ICON_INST_FX2OFF, 423, 109, NULL, -1, 0, TOOL_TIP_0073 },
    { ICON_INST_FX3ON, ICON_INST_FX3OFF, 461, 109, NULL, -1, 0, TOOL_TIP_0074 },
    { ICON_INST_FX4ON, ICON_INST_FX4OFF, 497, 109, NULL, -1, 0, TOOL_TIP_0075 },
    { ICON_INST_SPEAKER, ICON_INST_SPEAKER, 543, 95, NULL, -1, 0, TOOL_TIP_0076 }
};
static INST_MODE_FUNCTIONS g_ActualModes[3] = {
    {
        sampedit_init, sampedit_loop, sampedit_close, sampedit_can_close, sampedit_has_changed,
        { sampedit_top_offs, sampedit_bot_offs, NULL }
    },
    {
        envedit_init, envedit_loop, envedit_close, envedit_can_close, envedit_has_changed,
        { envedit_top_offs, envedit_bot_offs, NULL }
    },
    {
        sampfx_init, sampfx_loop, sampfx_close, sampfx_can_close, NULL, { sampfx_top_offs, sampfx_bot_offs, NULL }
    }
};
INST_MODE_FUNCTIONS *g_pCurMode = NULL;
int g_nPipeLineStates[9];
PALETTE *sample_palette;
int g_nSampToLoad;
char g_SampToLoad[128];
static int g_bAccept;
static SAMPLE g_OldSamp;
static short *g_pBupAlloc;
static INSTRUMENT g_OrigInst;
int g_nInstEditDataGraphBack[19][3];

/*
================
get_volenvelope_button

The tutorial points at these buttons
================
*/
BUTTON *get_volenvelope_button(void)
{
    return g_InstEditPipeline[1].pButton;
}

/*
================
get_panenvelope_button
================
*/
BUTTON *get_panenvelope_button(void)
{
    return g_InstEditPipeline[2].pButton;
}

/*
================
get_pitchenvelope_button
================
*/
BUTTON *get_pitchenvelope_button(void)
{
    return g_InstEditPipeline[3].pButton;
}

/*
================
get_vefx1_button
================
*/
BUTTON *get_vefx1_button(void)
{
    return g_InstEditPipeline[4].pButton;
}

/*
================
get_vefx2_button
================
*/
BUTTON *get_vefx2_button(void)
{
    return g_InstEditPipeline[5].pButton;
}

/*
================
get_vefx3_button
================
*/
BUTTON *get_vefx3_button(void)
{
    return g_InstEditPipeline[6].pButton;
}

/*
================
get_vefx4_button
================
*/
BUTTON *get_vefx4_button(void)
{
    return g_InstEditPipeline[7].pButton;
}

/*
================
modecontrol_change_local

Changes between the sample, the envelopes and the effects
================
*/
void modecontrol_change_local(int nNewMode)
{
    ASSERT(nNewMode < 3U);
    if (g_pCurMode == &g_ActualModes[nNewMode]) {
        return;
    }
    if (!g_pCurMode->can_close()) {
        return;
    }
    reset_undo_buffer();
    g_pCurMode->close();
    g_pCurMode = &g_ActualModes[nNewMode];
    g_pCurMode->initialise();
}

/*
================
GetCurrentInstMode
================
*/
int GetCurrentInstMode(void)
{
    if (g_pCurMode == g_ActualModes) {
        return 0;
    } else if (g_pCurMode == &g_ActualModes[1]) {
        return 1;
    } else if (g_pCurMode == &g_ActualModes[2]) {
        return 2;
    } else {
        return -1;
    }
}

/*
================
CreateGraphBack
================
*/
void CreateGraphBack(void)
{
    int i;
    int nCurX;
    int nWidth;

    for (i = 0; i < 6; i++) {
        g_InstEditDataGraph[i].nIdx = BF_IconPrint(g_InstEditDataGraph[i].nIconOn, g_InstEditDataGraph[i].nPosX,
                g_InstEditDataGraph[i].nPosY, 1302, 0x40FFDF28, g_InstEditDataGraph[i].nFlipType);
    }

    nCurX = 264;
    BF_IconGetSize(ICON_INST_TOPGRAPH, &nWidth, NULL);

    for (i = 0; i < 19; i++) {
        g_nInstEditDataGraphBack[i][0] = BF_IconPrint(ICON_INST_TOPGRAPH, nCurX, 241, 1302, 0x40FFDF28, 0);

        g_nInstEditDataGraphBack[i][1] = BF_IconPrint(ICON_INST_MIDDLEGRAPH, nCurX, 286, 1302, 0x40FFDF28, 0);

        g_nInstEditDataGraphBack[i][2] = BF_IconPrint(ICON_INST_BOTTOMGRAPH, nCurX, 331, 1302, 0x40FFDF28, 0);

        nCurX += nWidth;
    }
}

/*
================
DestroyGraphBack
================
*/
void DestroyGraphBack(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        BF_IconUnPrint(&g_InstEditDataGraph[i].nIdx);
    }
    for (i = 0; i < 19; i++) {
        BF_IconUnPrint(g_nInstEditDataGraphBack[i]);
        BF_IconUnPrint(&g_nInstEditDataGraphBack[i][1]);
        BF_IconUnPrint(&g_nInstEditDataGraphBack[i][2]);
    }
}

/*
================
LoadSampleIntoInst
================
*/
void LoadSampleIntoInst(void)
{
    int nSample;

    ASSERT(instrument_ptr[current_instrument_nr]);
    if (g_SampToLoad[0]) {
        nSample = load_sample(g_SampToLoad);
        add_item_to_palette(sample_palette, g_SampToLoad, (void *) nSample);
    } else {
        nSample = g_nSampToLoad;
    }
    if (nSample == -1) {
        scePrintf("Unable to load sample\n");
    } else {
        instrument_ptr[current_instrument_nr]->key_assign.sample_nr = nSample;
        instrument_ptr[current_instrument_nr]->key_assign.play_back_frequency = sample_ptr[nSample].recorded_rate;

        sample_edit_get_sample(nSample);
    }
}

/*
================
KeepInstr
================
*/
static void KeepInstr(void)
{
    g_bAccept = 1;
    modecontrol_change_mode(2);
}

/*
================
DontKeepInstr
================
*/
static void DontKeepInstr(void)
{
    g_bAccept = 0;
    modecontrol_change_mode(2);
}

/*
================
SamplePalDeleteOk

Deletes a sample and every instrument that uses it
================
*/
static void SamplePalDeleteOk(void)
{
    int i;

    for (i = 0; i < 500; i++) {
        if (instrument_ptr[i]) {
            if (instrument_ptr[i]->key_assign.sample_nr == g_nDeleteSample) {
                delete_instrument_palette_index = find_palette_item(instrument_palette, (void *) i);
                instrument_palette_delete_ok();
            }
        }
    }

    if (sample_ptr[g_nDeleteSample].alloc_location) {
        free_sample(g_nDeleteSample);

        remove_item_from_palette(sample_palette, find_palette_item(sample_palette, (void *) g_nDeleteSample));
        refresh_palette_list();
    }

    g_nDeleteSample = 0;
}

/*
================
sample_palette_click_action
================
*/
void sample_palette_click_action(char *name, PALETTE *palette, int palette_index)
{
    if (message_active == 0) {
        g_nSampToLoad = (int) palette->items[palette_index].data;
        g_SampToLoad[0] = '\0';

        allow_message_cancel = 1;
        Create_Message2(1, LANG_INSTR_OVERWRITE_SAMPLE, 1, 1, 1, LoadSampleIntoInst, NULL);
    }
}

/*
================
sample_palette_click_accept
================
*/
void sample_palette_click_accept(char *name, PALETTE *palette, int palette_index)
{
    scePrintf("Palette Click Accept\n");
}

/*
================
sample_palette_delete
================
*/
void sample_palette_delete(char *name, PALETTE *palette, int palette_index)
{
    int nSampNum = (int) get_palette_item_data(palette, palette_index);

    if (nSampNum == instrument_ptr[current_instrument_nr]->key_assign.sample_nr
            || nSampNum == instrument_ptr[g_nOldInst]->key_assign.sample_nr) {
        comms_play_vag(0);
    } else {
        reset_undo_buffer();
        g_nDeleteSample = nSampNum;
        Create_Message2(0, DELETE_SAMPLE_ARE_YOU_SURE, 1, 1, 1, SamplePalDeleteOk, NULL);
    }
}

/*
================
sample_library_click_action
================
*/
void sample_library_click_action(char *fullpath, char *name, int index)
{
    if (message_active == 0) {
        strcpy(g_SampToLoad, fullpath);
        g_nSampToLoad = -1;

        Create_Message2(1, LANG_INSTR_OVERWRITE_SAMPLE, 1, 1, 1, LoadSampleIntoInst, NULL);
    }
}

/*
================
sample_library_click_accept
================
*/
void sample_library_click_accept(char *fullpath, char *name, int index)
{
    scePrintf("Sample Library Accept\n");
}

/*
================
sampfx_library_click_action
================
*/
void sampfx_library_click_action(char *fullpath, char *name, int index)
{
    scePrintf("SampFx library click - %s, %s, %d\n", fullpath, name, index);
}

/*
================
instr_edit_init_icons
================
*/
void instr_edit_init_icons(void)
{
    int i;
    int nDims[2];

    for (i = 0; i < 9; i++) {
        eIconTypes nIcon = g_nPipeLineStates[i] ? g_InstEditPipeline[i].nIconOn : g_InstEditPipeline[i].nIconOff;

        g_InstEditPipeline[i].nIdx = BF_IconPrint(nIcon, g_InstEditPipeline[i].nPosX, g_InstEditPipeline[i].nPosY, 1201,
                0x80FFDF28, g_InstEditPipeline[i].nFlipType);

        BF_IconGetSize(g_InstEditPipeline[i].nIconOn, nDims, &nDims[1]);

        g_InstEditPipeline[i].pButton = Create_Button(g_InstEditPipeline[i].nPosX, g_InstEditPipeline[i].nPosY,
                nDims[0], nDims[1], pipeline_button_click, NULL, NULL, NULL, 1, NULL, g_InstEditPipeline[i].tooltip);

        g_InstEditPipeline[i].pButton->data_store = &g_InstEditPipeline[i];
    }
}

/*
================
instedit_mode_loop
================
*/
int instedit_mode_loop(void)
{
    int i;
    int nScrollX = 0;
    int column;

    prime_grid_scroll(g_pKeyboard);
    prime_grid_scroll(g_pOctaves);

    if (over_grid(g_pKeyboard, pointer.x >> 4, pointer.y >> 4) == 1) {
        if (controller1.Left) {
            nScrollX = -(controller1.Left >> 4);
        } else if (controller1.Right) {
            nScrollX = controller1.Right >> 4;
        }
    }
    g_pKeyboard->far_y_scroll = 0;
    g_pKeyboard->changed = 1;

    scroll_grid_position(g_pKeyboard, nScrollX, 0);

    g_pOctaves->last_x_scroll = g_pKeyboard->last_x_scroll;
    g_pOctaves->x_pos = g_pKeyboard->x_pos;
    g_pOctaves->changed = g_pKeyboard->changed;
    g_pOctaves->scrolled = g_pKeyboard->scrolled;

    update_grid_sprites(g_pKeyboard, pointer.x, pointer.y);
    update_grid_sprites(g_pOctaves, pointer.x, pointer.y);

    render_grid(g_pKeyboard, pointer.x, pointer.y);
    render_grid(g_pOctaves, pointer.x, pointer.y);
    VF_PrintKeyboard(g_pKeyboard, 0);

    if (controller1.Left == 0 && controller1.Right == 0) {
        int x;
        int y;
        int w;
        int h;

        if (grid_get_row_column_at_cursor(g_pKeyboard, pointer.x, pointer.y, NULL, &column, &x, &y, &w, &h) == 1) {
            if (keyboard[column % 12] == 0) {
                h -= 256;
            }
            check_gravity_point_manual(x - 27648, y - 28672, w, h);
        }
    }

    if (*controller1.ONaction_btn) {
        if (over_grid(g_pKeyboard, pointer.x >> 4, pointer.y >> 4) == 1) {
            if (grid_get_row_column_at_cursor(g_pKeyboard, pointer.x, pointer.y, NULL, &column, NULL, NULL, NULL, NULL)
                    == 1) {
                if (preview_sample_mode == 0) {
                    callback_seplaynote();
                    SampEditPreviewPlay(column, GetCurrentInstMode() == 0);
                }
            }
        }
    } else if (*controller1.OFFaction_btn) {
        if (preview_sample_mode == 1) {
            noteoff_preview_sample();
            SampEditPreviewStop();
        }
    }

    for (i = 0; i < 9; i++) {
        Process_Button(g_InstEditPipeline[i].pButton);
    }
    g_pCurMode->loop();

    if (*controller1.OFFcancel_btn && message_active == 0) {
        int bChanged = instedit_has_changed();

        *controller1.OFFcancel_btn = 0;

        if (bChanged == 0) {
            DontKeepInstr();
        } else {
            Create_Message2(1, LANG_INSTR_COMMIT_CHANGES, 1, 1, 1, KeepInstr, DontKeepInstr);
        }
    }

    return 1;
}

/*
================
instedit_rename_confirmed
================
*/
static void instedit_rename_confirmed(char *pText)
{
    if (pText) {
        strcpy(instrument_ptr[current_instrument_nr]->name, pText);
    }
    instedit_show_inst_name();
}

/*
================
instedit_rename
================
*/
static void instedit_rename(BUTTON *btn)
{
    qwerty_slide_out();
    qwerty_set_text(instrument_ptr[current_instrument_nr]->name);
    qwerty_set_confirm_callback(instedit_rename_confirmed);
    qwerty_set_max_chars(20);
}

/*
================
instedit_show_inst_name
================
*/
void instedit_show_inst_name(void)
{
    set_scroll_name(instrument_ptr[current_instrument_nr]->name);
    set_title_click_action(instedit_rename);
}

/*
================
prime_instrument_edit

Opens the editor for an instrument: makes the copy, and keeps the sample as it was
================
*/
void prime_instrument_edit(int instrument_nr)
{
    int i;
    int nInst;

    if (instrument_nr == -1) {
        return;
    }
    nInst = clone_instrument(instrument_nr);
    if (nInst > 0) {
        instrument_ptr[nInst]->volume_envelope = CloneEnvelope(instrument_ptr[nInst]->volume_envelope);
        instrument_ptr[nInst]->pitch_envelope = CloneEnvelope(instrument_ptr[nInst]->pitch_envelope);
        instrument_ptr[nInst]->pan_envelope = CloneEnvelope(instrument_ptr[nInst]->pan_envelope);

        if (instrument_ptr[nInst]->volume_envelope < 0 || instrument_ptr[nInst]->pitch_envelope < 0
                || instrument_ptr[nInst]->pan_envelope < 0) {
            free_instrument(nInst);
            nInst = -1;
        }
    }

    if (nInst > 0) {
        if (!modecontrol_change_mode(14)) {
            free_instrument(nInst);
            return;
        }
    } else {
        return;
    }
    g_nOldInst = instrument_nr;
    default_note.instrument = current_instrument_nr = nInst;

    memset(&g_OldSamp, 0, sizeof(g_OldSamp));
    {
        int nSamp = instrument_ptr[current_instrument_nr]->key_assign.sample_nr;

        g_pBupAlloc = NMF_alloc(sample_ptr[nSamp].length * 2, 1, &g_pBupAlloc);
        if (g_pBupAlloc) {
            memcpy(&g_OldSamp, &sample_ptr[nSamp], sizeof(g_OldSamp));
            g_OldSamp.alloc_location = g_pBupAlloc;
            g_OldSamp.location = NULL;
            NMF_update_ptr(g_OldSamp.alloc_location, &g_OldSamp);

            memcpy(g_OldSamp.alloc_location, sample_ptr[nSamp].location, g_OldSamp.length * 2);
        }
    }

    edit_note_parameters_switch_mode(current_parameter_mode, -1);
    parameters_note = NULL;

    g_pKeyboard->far_x_scroll = 0;
    g_pKeyboard->last_x_scroll = -1;
    g_pKeyboard->snap_to_x = g_pKeyboard->x_pos = keyboard_grid->snap_to_x;

    g_pCurMode = g_ActualModes;
    g_pCurMode->initialise();

    memset(g_nPipeLineStates, 0, sizeof(g_nPipeLineStates));
    g_nPipeLineStates[0] = 1;

    for (i = 4; i >= instrument_ptr[current_instrument_nr]->effect_chain_nr_1; i--) {
        g_nPipeLineStates[i + 4] = 1;
    }
    CreateGraphBack();
    instr_edit_init_icons();
    instedit_show_inst_name();

    memcpy(&g_OrigInst, instrument_ptr[instrument_nr], sizeof(g_OrigInst));
    memcpy(&g_OrigSamp, &sample_ptr[g_OrigInst.key_assign.sample_nr], sizeof(g_OrigSamp));
    memcpy(&g_OrigVolE, envelope_ptr[g_OrigInst.volume_envelope], sizeof(g_OrigVolE));
    memcpy(&g_OrigPitE, envelope_ptr[g_OrigInst.pitch_envelope], sizeof(g_OrigPitE));
    memcpy(&g_OrigPanE, envelope_ptr[g_OrigInst.pan_envelope], sizeof(g_OrigPanE));
    g_bOrigLoop = g_OrigSamp.loop_start != g_OrigSamp.loop_end;
}

/*
================
instedit_mode_init
================
*/
int instedit_mode_init(void)
{
    g_pKeyboard = create_grid(226, 164, 372, 42, 1, 96, 1, 48, 14, 42, 1159, &g_nZero, "instedit.c", 636);

    g_pKeyboard->precidence = 1;

    g_pKeyboard->rows->r = 0;
    g_pKeyboard->rows->g = 0;
    g_pKeyboard->rows->b = 0;

    g_pKeyboard->get_data = keyboard_get_data;
    g_pKeyboard->overgrid.update_if_changed = 1;
    g_pKeyboard->bDrawMainSpr = 0;

    g_pOctaves = create_grid(226, 152, 372, 12, 1, 8, 1, 3, 190, 8, 1159, &g_nZero, "instedit.c", 663);

    g_pOctaves->initialise_data = octave_count_reset_strings;
    g_pOctaves->get_data = octave_count_numbers;
    g_pOctaves->render_data = octave_count_render_strings;

    octave_count_set_colours(g_pOctaves);

    sample_edit_initialise(263, 241, 228, 119);

    memset(g_nInstEditDataGraphBack, 0, sizeof(g_nInstEditDataGraphBack));
    memset(g_nPipeLineStates, 0, sizeof(g_nPipeLineStates));

    sample_palette = create_palette();

    set_library_palette(2, sample_palette);

    set_palette_click_action(2, sample_palette_click_action);
    set_palette_click_accept(2, sample_palette_click_accept);
    set_palette_delete_action(2, sample_palette_delete);

    set_library_click_action(2, sample_library_click_action);
    set_library_click_accept(2, sample_library_click_accept);

    set_library_click_action(7, sampfx_library_click_action);

    return 1;
}

/*
================
instedit_mode_close

Keeps the changes or restores the old state, then removes instruments and samples whose data is missing
================
*/
int instedit_mode_close(void)
{
    if (new_mode != 14 && new_mode != 15) {
        int i;
        int nPalIdx;

        for (i = 0; i < 9; i++) {
            BF_IconUnPrint(&g_InstEditPipeline[i].nIdx);
            Destroy_Button(g_InstEditPipeline[i].pButton);
            g_InstEditPipeline[i].pButton = NULL;
        }

        if (g_bAccept == 1) {
            INSTRUMENT **ppIns;

            ppIns = &instrument_ptr[current_instrument_nr];

            change_palette_data(instrument_palette, (void *) g_nOldInst, (void *) current_instrument_nr);

            (*ppIns)->volume_envelope = ChangeEnvelopeProperties(envelope_ptr[(*ppIns)->volume_envelope],
                    (*ppIns)->volume_envelope);
            (*ppIns)->pitch_envelope = ChangeEnvelopeProperties(envelope_ptr[(*ppIns)->pitch_envelope],
                    (*ppIns)->pitch_envelope);
            (*ppIns)->pan_envelope = ChangeEnvelopeProperties(envelope_ptr[(*ppIns)->pan_envelope],
                    (*ppIns)->pan_envelope);

            ChangeNoteInstrument(g_nOldInst, current_instrument_nr);
            Optimise_Instrument(g_nOldInst);

            if (g_OldSamp.alloc_location) {
                NMF_free(g_OldSamp.alloc_location);
            }
        } else {
            if (g_bAccept == 0) {
                char Buffer[64];
                int nUnwantedInst;
                int nIdx;

                nUnwantedInst = current_instrument_nr;

                UnUseEnvelope(0);
                current_instrument_nr = g_nOldInst;

                find_palette_item(sample_palette, (void *) instrument_ptr[nUnwantedInst]->key_assign.sample_nr);
                ASSERT(nIdx >= 0);    // BUG: nIdx was never set, the result of the line above is lost
                strcpy(Buffer, get_palette_item_text(sample_palette, nIdx));
                add_item_to_palette(sample_palette, Buffer,
                        (void *) instrument_ptr[current_instrument_nr]->key_assign.sample_nr);
                refresh_palette_list();

                Optimise_Instrument(nUnwantedInst);

                if (g_OldSamp.alloc_location) {
                    int nSamp;

                    nSamp = instrument_ptr[current_instrument_nr]->key_assign.sample_nr;

                    NMF_free(sample_ptr[nSamp].alloc_location);

                    memcpy(&sample_ptr[nSamp], &g_OldSamp, sizeof(sample_ptr[nSamp]));
                    sample_ptr[nSamp].location = sample_ptr[nSamp].alloc_location;
                    NMF_update_ptr(sample_ptr[nSamp].alloc_location, &sample_ptr[nSamp]);
                }
            } else {
                ASSERT(0);
            }
        }
        memset(&g_OldSamp, 0, sizeof(g_OldSamp));
        for (i = 0; i < 256; i++) {
            Optimise_Sample(i);
        }
        nPalIdx = find_palette_item(instrument_palette, (void *) current_instrument_nr);
        ASSERT(nPalIdx != -1);
        strcpy(get_palette_item_text(instrument_palette, nPalIdx), instrument_ptr[current_instrument_nr]->name);
        refresh_palette_list();

        riffedit_show_riff_name();
        default_note.instrument = current_instrument_nr;

        g_nReallyBadInstFix = 0;

        for (i = 0; i < 500; i++) {
            if (instrument_ptr[i]) {
                if (!sample_ptr[instrument_ptr[i]->key_assign.sample_nr].location) {
                    int nIdx;

                    nIdx = find_palette_item(instrument_palette, (void *) i);

                    if (nIdx >= 0) {
                        delete_instrument_palette_index = nIdx;
                        instrument_palette_delete_ok();

                        g_nReallyBadInstFix += 25;
                    }
                }
            }
        }

        for (i = 0; i < get_palette_nr_items(sample_palette); i++) {
            if (!sample_ptr[(int) get_palette_item_data(sample_palette, i)].location) {
                remove_item_from_palette(sample_palette, i--);
                g_nReallyBadInstFix += 25;
            }
        }

        if (g_nReallyBadInstFix) {
            scePrintf("Removed bad instrument(s) or sample(s) here - %s, %d\n", "instedit.c", 814);
        }

        if (!instrument_ptr[default_note.instrument]) {
            current_instrument_nr = 0;
            default_note.instrument = 0;
        }
        refresh_palette_list();
    }

    g_pCurMode->close();
    g_nOldInst = 0;
    DestroyGraphBack();
    ToolTip_SetMode(2, 2);

    return 1;
}

/*
================
instedit_has_changed
================
*/
static int instedit_has_changed(void)
{
    INSTRUMENT *pInst = instrument_ptr[current_instrument_nr];

    if (pInst->sample_offset_envelope != g_OrigInst.sample_offset_envelope) {
        return 1;
    } else if (pInst->effect_chain_nr_1 != g_OrigInst.effect_chain_nr_1) {
        return 1;
    } else if (pInst->effect_chain_vol_1L != g_OrigInst.effect_chain_vol_1L) {
        return 1;
    } else if (pInst->effect_chain_vol_1R != g_OrigInst.effect_chain_vol_1R) {
        return 1;
    } else if (pInst->effect_chain_nr_2 != g_OrigInst.effect_chain_nr_2) {
        return 1;
    } else if (pInst->effect_chain_vol_2L != g_OrigInst.effect_chain_vol_2L) {
        return 1;
    } else if (pInst->effect_chain_vol_2R != g_OrigInst.effect_chain_vol_2R) {
        return 1;
    } else if (strcmp(pInst->filename, g_OrigInst.filename)) {
        return 1;
    } else if (strcmp(pInst->name, g_OrigInst.name)) {
        return 1;
    } else if (pInst->key_assign.play_back_frequency != g_OrigInst.key_assign.play_back_frequency) {
        return 1;
    } else if (pInst->key_assign.sample_nr != g_OrigInst.key_assign.sample_nr) {
        return 1;
    } else {
        return g_ActualModes[0].has_changed() || g_ActualModes[1].has_changed();
    }
}

/*
================
instedit_mode_can_close
================
*/
int instedit_mode_can_close(void)
{
    if (options.riff_scroll_v_h == 0) {
        // nothing under this test in the release
    }

    if (preview_sample_mode == 1) {
        return 0;
    }
    return g_pCurMode->can_close();
}

/*
================
PipelineUR

Undoes or repeats a change of the number of effects
================
*/
static int PipelineUR(int a, int b, int c, int d, int e, int f)
{
    int i;

    undoredo_add_item(2, instrument_ptr[current_instrument_nr]->effect_chain_nr_1, 0, 0, 0, 0, 0, PipelineUR,
            NULL, NULL, NULL);

    instrument_ptr[current_instrument_nr]->effect_chain_nr_1 = a;

    for (i = 0; i < instrument_ptr[current_instrument_nr]->effect_chain_nr_1; i++) {
        g_nPipeLineStates[i + 4] = 0;
    }
    for (i = instrument_ptr[current_instrument_nr]->effect_chain_nr_1 + 4; i < 9; i++) {
        g_nPipeLineStates[i] = 1;
    }
    for (i = 0; i < 8; i++) {
        if (g_nPipeLineStates[i]) {
            BF_IconEditIcon(g_InstEditPipeline[i].nIdx, g_InstEditPipeline[i].nIconOn);
        } else {
            BF_IconEditIcon(g_InstEditPipeline[i].nIdx, g_InstEditPipeline[i].nIconOff);
        }
    }
    return 1;
}

/*
================
pipeline_button_click

Shows the part that was clicked. A click on an effect sets how many of them the sound goes through
================
*/
static void pipeline_button_click(BUTTON *pButton)
{
    int i;
    int nPipeState = -1;
    int nOldPipeState;
    icondata_t *pIcon = pButton->data_store;

    switch (pIcon->nIconOn) {
    case ICON_INST_SAMPLEON:
        modecontrol_change_local(MODE_LOCAL_SAMPEDIT);
        nPipeState = 0;
        break;
    case ICON_INST_VOLON:
        SetNewEnvelope(ENVELOPE_TYPE_VOLUME);
        modecontrol_change_local(MODE_LOCAL_ENVEDIT);
        nPipeState = 1;
        break;
    case ICON_INST_PANON:
        SetNewEnvelope(ENVELOPE_TYPE_PAN);
        modecontrol_change_local(MODE_LOCAL_ENVEDIT);
        nPipeState = 2;
        break;
    case ICON_INST_PITCHON:
        SetNewEnvelope(ENVELOPE_TYPE_PITCH);
        modecontrol_change_local(MODE_LOCAL_ENVEDIT);
        nPipeState = 3;
        break;
    case ICON_INST_FX1ON:
        modecontrol_change_local(MODE_LOCAL_FXEDIT);
        nPipeState = 4;
        break;
    case ICON_INST_FX2ON:
        modecontrol_change_local(MODE_LOCAL_FXEDIT);
        nPipeState = 5;
        break;
    case ICON_INST_FX3ON:
        modecontrol_change_local(MODE_LOCAL_FXEDIT);
        nPipeState = 6;
        break;
    case ICON_INST_FX4ON:
        modecontrol_change_local(MODE_LOCAL_FXEDIT);
        nPipeState = 7;
        break;
    case ICON_INST_SPEAKER:
        modecontrol_change_local(MODE_LOCAL_FXEDIT);
        nPipeState = 8;
        break;
    default:
        scePrintf("Uh oh @ %s, %d\n", "instedit.c", 964);
        return;
    }

    for (i = 0; i < 9; i++) {
        if (g_nPipeLineStates[i]) {
            nOldPipeState = i;
            break;
        }
    }

    for (i = 0; i < 4; i++) {
        g_nPipeLineStates[i] = 0;
    }
    if (nPipeState >= 4) {
        int nPrevChain = instrument_ptr[current_instrument_nr]->effect_chain_nr_1;

        if (nOldPipeState >= 4) {
            if (nPipeState >= 4) {
                if (g_nPipeLineStates[nPipeState] && g_nPipeLineStates[nPipeState - 1] == 0) {
                    nPipeState++;
                }
            } else if (g_nPipeLineStates[nPipeState]) {
                nPipeState++;
            }
        }
        for (i = nPipeState; i < 8; i++) {
            g_nPipeLineStates[i] = 1;
        }
        for (i = 4; i < nPipeState; i++) {
            g_nPipeLineStates[i] = 0;
        }
        if (nPrevChain != nPipeState - 4) {
            reset_undo_buffer();
            undoredo_add_item(2, instrument_ptr[current_instrument_nr]->effect_chain_nr_1, 0, 0, 0, 0, 0, PipelineUR,
                    NULL, NULL, NULL);
        }

        instrument_ptr[current_instrument_nr]->effect_chain_nr_1 = nPipeState - 4;
        instrument_ptr[current_instrument_nr]->effect_chain_nr_2 = 4;
    } else if (nPipeState >= 0) {
        g_nPipeLineStates[nPipeState] = 1;
    }
    for (i = 0; i < 8; i++) {
        if (g_nPipeLineStates[i]) {
            BF_IconEditIcon(g_InstEditPipeline[i].nIdx, g_InstEditPipeline[i].nIconOn);
        } else {
            BF_IconEditIcon(g_InstEditPipeline[i].nIdx, g_InstEditPipeline[i].nIconOff);
        }
    }
}

/*
================
instedit_top_offs

Moves the upper half, when the editor slides in or out
================
*/
int instedit_top_offs(int x, int y, int z, unsigned char alpha)
{
    int i;

    for (i = 0; i < 9; i++) {
        BF_IconEdit(g_InstEditPipeline[i].nIdx, g_InstEditPipeline[i].nPosX + x, g_InstEditPipeline[i].nPosY + y, 1201,
                (alpha << 24) | 0xFFDF28, g_InstEditPipeline[i].nFlipType);
    }

    g_pOctaves->x = x + 229;
    g_pOctaves->y = y + 152;
    g_pOctaves->changed = 1;

    g_pKeyboard->x = g_pOctaves->x;
    g_pKeyboard->y = g_pOctaves->y + 12;
    g_pKeyboard->changed = 1;

    g_pCurMode->xyzaoffset[0](x, y, z, alpha);

    return 1;
}

/*
================
instedit_bot_offs
================
*/
int instedit_bot_offs(int x, int y, int z, unsigned char alpha)
{
    int i;
    int nWidth;
    int nCurX;

    g_pCurMode->xyzaoffset[1](x, y, z, alpha);

    alpha >>= 1;

    nCurX = 264;
    BF_IconGetSize(ICON_INST_TOPGRAPH, &nWidth, NULL);

    for (i = 0; i < 19; i++) {
        BF_IconEdit(g_nInstEditDataGraphBack[i][0], nCurX + x, y + 241, 1302,
                ((alpha << 24) & ~0xFFFFFF) | 0xFFDF28, 0);

        BF_IconEdit(g_nInstEditDataGraphBack[i][1], nCurX + x, y + 286, 1302,
                ((alpha << 24) & ~0xFFFFFF) | 0xFFDF28, 0);

        BF_IconEdit(g_nInstEditDataGraphBack[i][2], nCurX + x, y + 331, 1302,
                ((alpha << 24) & ~0xFFFFFF) | 0xFFDF28, 0);

        nCurX += nWidth;
    }

    for (i = 0; i < 6; i++) {
        BF_IconEdit(g_InstEditDataGraph[i].nIdx, g_InstEditDataGraph[i].nPosX + x, g_InstEditDataGraph[i].nPosY + y,
                1302, (alpha << 24) | 0xFFDF28, g_InstEditDataGraph[i].nFlipType);
    }

    return 1;
}
