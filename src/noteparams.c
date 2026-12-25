// noteparams.c -- the parameters of a note in the riff editor: volume, pitch bend, start in the sample and the
// instrument's envelopes
//
// The six pages (current_parameter_mode) are 0 volume, 1 pitch bend, 2 sample offset, 3 to 5 the envelopes for volume,
// pitch and pan, which can only be looked at. parameters_mode is 0 while the page shows the note under the pointer, 1
// while one note is changed, and 4 while a selection is. Bits of area_parameters_changed: 1 volume, 2 mute, 4 pitch
// bend, 8 offset

#include "common.h"

enum {
    PARAMETER_ICON_LEFT_ARROW,
    PARAMETER_ICON_RIGHT_ARROW,
    PARAMETER_ICON_CURRENT,
    PARAMETER_ICON_TOP_BRACKET,
    PARAMETER_ICON_BOTTOM_BRACKET,
    NUM_MAIN_PARAMETER_ICONS
};
enum {
    PARAMETER_ICON_FRAME_LEFT, PARAMETER_ICON_FRAME_MID_1, PARAMETER_ICON_FRAME_MID_2, PARAMETER_ICON_FRAME_MID_3,
    PARAMETER_ICON_FRAME_MID_4, PARAMETER_ICON_FRAME_MID_5, PARAMETER_ICON_FRAME_MID_6, PARAMETER_ICON_FRAME_MID_7,
    PARAMETER_ICON_FRAME_MID_8, PARAMETER_ICON_FRAME_MID_9, PARAMETER_ICON_FRAME_MID_10, PARAMETER_ICON_FRAME_MID_11,
    PARAMETER_ICON_FRAME_MID_12, PARAMETER_ICON_FRAME_MID_13, PARAMETER_ICON_FRAME_MID_14, PARAMETER_ICON_FRAME_MID_15,
    PARAMETER_ICON_FRAME_MID_16, PARAMETER_ICON_FRAME_MID_17, PARAMETER_ICON_FRAME_MID_18, PARAMETER_ICON_FRAME_RIGHT,
    NUM_BOARDER_PARAMETER_ICONS
};
enum {
    VOLUME_PARAMETER_ICON_MUTE,
    NUM_VOLUME_PARAMETER_ICONS
};
enum {
    PARAMETER_ICON_SAMP_OFFSET, PARAMETER_ICON_OFFSET_FRAME_LEFT, PARAMETER_ICON_OFFSET_FRAME_MID_1,
    PARAMETER_ICON_OFFSET_FRAME_MID_2, PARAMETER_ICON_OFFSET_FRAME_MID_3, PARAMETER_ICON_OFFSET_FRAME_MID_4,
    PARAMETER_ICON_OFFSET_FRAME_MID_5, PARAMETER_ICON_OFFSET_FRAME_MID_6, PARAMETER_ICON_OFFSET_FRAME_MID_7,
    PARAMETER_ICON_OFFSET_FRAME_MID_8, PARAMETER_ICON_OFFSET_FRAME_MID_9, PARAMETER_ICON_OFFSET_FRAME_MID_10,
    PARAMETER_ICON_OFFSET_FRAME_MID_11, PARAMETER_ICON_OFFSET_FRAME_MID_12, PARAMETER_ICON_OFFSET_FRAME_MID_13,
    PARAMETER_ICON_OFFSET_FRAME_MID_14, PARAMETER_ICON_OFFSET_FRAME_MID_15, PARAMETER_ICON_OFFSET_FRAME_MID_16,
    PARAMETER_ICON_OFFSET_FRAME_MID_17, PARAMETER_ICON_OFFSET_FRAME_MID_18, PARAMETER_ICON_OFFSET_FRAME_RIGHT,
    NUM_OFFSET_PARAMETER_ICONS
};
enum {
    PARAMETER_ICON_ENV_FRAME_LEFT, PARAMETER_ICON_ENV_FRAME_MID_1, PARAMETER_ICON_ENV_FRAME_MID_2,
    PARAMETER_ICON_ENV_FRAME_MID_3, PARAMETER_ICON_ENV_FRAME_MID_4, PARAMETER_ICON_ENV_FRAME_MID_5,
    PARAMETER_ICON_ENV_FRAME_MID_6, PARAMETER_ICON_ENV_FRAME_MID_7, PARAMETER_ICON_ENV_FRAME_MID_8,
    PARAMETER_ICON_ENV_FRAME_MID_9, PARAMETER_ICON_ENV_FRAME_MID_10, PARAMETER_ICON_ENV_FRAME_MID_11,
    PARAMETER_ICON_ENV_FRAME_MID_12, PARAMETER_ICON_ENV_FRAME_MID_13, PARAMETER_ICON_ENV_FRAME_MID_14,
    PARAMETER_ICON_ENV_FRAME_MID_15, PARAMETER_ICON_ENV_FRAME_MID_16, PARAMETER_ICON_ENV_FRAME_MID_17,
    PARAMETER_ICON_ENV_FRAME_MID_18, PARAMETER_ICON_ENV_FRAME_RIGHT, NUM_ENV_PARAMETER_ICONS
};

ICON_INFO main_parameters_icon_info[NUM_MAIN_PARAMETER_ICONS] = {
    { 217, 427, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0098 },
    { 281, 427, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0099 },
    { 233, 421, ICON_NOTEP_VOLUME, NO_MESSAGE },
    { 224, 410, ICON_NOTEP_BRACKET, NO_MESSAGE },
    { 224, 448, ICON_NOTEP_BRACKET, NO_MESSAGE }
};
int parameter_mode_icons[] = { ICON_NOTEP_VOLUME, ICON_NOTEP_PITCHBEND, ICON_NOTEP_SAMPOFF, ICON_BIGENV_VOL, ICON_BIGENV_PITCH, ICON_BIGENV_PAN };
ICON_INFO boarder_parameters_icon_info[NUM_BOARDER_PARAMETER_ICONS] = {
    { 340, 421, ICON_NOTEP_FRAME_LEFT, NO_MESSAGE },
    { 353, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 367, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 381, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 395, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 409, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 423, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 437, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 451, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 465, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 479, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 493, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 507, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 521, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 535, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 549, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 563, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 577, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 591, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 605, 421, ICON_NOTEP_FRAME_RIGHT, NO_MESSAGE }
};
ICON_INFO volume_parameters_icon_info[NUM_VOLUME_PARAMETER_ICONS] = { { 559, 430, ICON_NOTEP_MUTE_ON, TOOL_TIP_0096 } };
ICON_INFO volume_parameters_slider_info[3] = {
    { 363, 434, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0093 },
    { 495, 434, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0094 },
    { 371, 434, ICON_HUM_SCROLLBAR, TOOL_TIP_0095 }
};
int volume_parameters_slider = -1;
ICON_INFO samp_offset_parameters_icon_info[NUM_OFFSET_PARAMETER_ICONS] = {
    { 353, 421, ICON_NOTEP_MARKER, TOOL_TIP_0097 },
    { 340, 421, ICON_NOTEP_GRAPH_LEFT, NO_MESSAGE },
    { 353, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 367, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 381, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 395, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 409, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 423, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 437, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 451, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 465, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 479, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 493, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 507, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 521, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 535, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 549, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 563, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 577, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 591, 421, ICON_NOTEP_GRAPH_MID, NO_MESSAGE },
    { 605, 421, ICON_NOTEP_GRAPH_RIGHT, NO_MESSAGE }
};
int samp_offset_parametrer_slider_x[2] = { 353, 605 };
int samp_offset_parametrer_slider_y[2] = { 421, 466 };
int current_parameter_mode = -1;
NOTE *parameters_note = NULL;
ICON_INFO env_parameters_icon_info[21] = {
    { 340, 421, ICON_NOTEP_FRAME_LEFT, NO_MESSAGE },
    { 353, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 367, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 381, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 395, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 409, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 423, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 437, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 451, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 465, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 479, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 493, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 507, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 521, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 535, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 549, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 563, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 577, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 591, 421, ICON_NOTEP_FRAME_MID, NO_MESSAGE },
    { 605, 421, ICON_NOTEP_FRAME_RIGHT, NO_MESSAGE }
};
int area_parameters_changed = 0;
NOTE undo_redo_parameters_note;
int main_parameters_icon_id[NUM_MAIN_PARAMETER_ICONS];
BUTTON *main_parameters_button[3];
int main_parameters_cursor_over[3];
int note_parameters_alpha;
int boarder_parameters_icon_id[NUM_BOARDER_PARAMETER_ICONS];
int volume_parameters_icon_id[NUM_VOLUME_PARAMETER_ICONS];
BUTTON *volume_parameters_button[NUM_VOLUME_PARAMETER_ICONS];
int volume_parameters_cursor_over[NUM_VOLUME_PARAMETER_ICONS];
int samp_offset_parameters_icon_id[NUM_OFFSET_PARAMETER_ICONS];
BUTTON *samp_offset_parameters_button;
int samp_offset_parameters_cursor_over;
NOTE parameter_note_editing_n;
int parameters_saved_row;
int parameters_saved_column;
int parameters_saved_note_nr;
sampdraw_t *parameter_sample_draw;
GRID *parameters_keyboard;
static GRID *parameters_octaves;
int env_parameters_icon_id[NUM_ENV_PARAMETER_ICONS];

/*
================
note_parameters_init

Sets up the arrows and the icon of the page
================
*/
void note_parameters_init(void)
{
    int i;

    for (i = 0; i < NUM_MAIN_PARAMETER_ICONS; i++) {
        if (i == PARAMETER_ICON_BOTTOM_BRACKET) {
            main_parameters_icon_id[i] = BF_IconPrint(main_parameters_icon_info[i].icon, main_parameters_icon_info[i].x,
                    main_parameters_icon_info[i].y, 2700, 0x80FFDF28, 3);
        } else {
            main_parameters_icon_id[i] = BF_IconPrint(main_parameters_icon_info[i].icon, main_parameters_icon_info[i].x,
                    main_parameters_icon_info[i].y, 2700, 0x80FFDF28, 0);
        }
    }
    for (i = 0; i < 3; i++) {
        int width;
        int height;

        BF_IconGetSize(main_parameters_icon_info[i].icon, &width, &height);

        if (i == 2) {
            main_parameters_button[i] = Create_Button(main_parameters_icon_info[i].x, main_parameters_icon_info[i].y,
                    width, height, NULL, NULL, set_cursor_over, reset_cursor_over, 1, NULL,
                    main_parameters_icon_info[i].tool_tip);
        } else {
            main_parameters_button[i] = Create_Button(main_parameters_icon_info[i].x, main_parameters_icon_info[i].y,
                    width, height, click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL,
                    main_parameters_icon_info[i].tool_tip);
        }

        main_parameters_button[i]->data_store = &main_parameters_cursor_over[i];
        main_parameters_cursor_over[i] = 0;
    }
}

/*
================
note_parameters_destroy
================
*/
void note_parameters_destroy(void)
{
    int i;

    for (i = 0; i < NUM_MAIN_PARAMETER_ICONS; i++) {
        BF_IconUnPrint(&main_parameters_icon_id[i]);
    }
    for (i = 0; i < 3; i++) {
        Destroy_Button(main_parameters_button[i]);
        main_parameters_button[i] = NULL;
    }

    parameters_mode = 0;
    current_parameter_mode = -1;
    parameters_note = NULL;
}

/*
================
parameter_keyboard_get_data

Colours a key of the pitch bend's keyboard: green for the note, red for the end of the bend, the others by their kind
================
*/
void parameter_keyboard_get_data(int key_nr, int offset, int width, int height, int screen_x, int screen_y,
        int sprite_nr, struct _grid_ *grid)
{
    int key = key_nr % 12;
    int column = -1;

    if (grid->overgrid.found == 1) {
        column = grid->overgrid.column;
    }
    if (parameters_note->key_nr == key_nr) {
        if (parameters_mode != 4) {
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = 40;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = 120;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = 40;
        }
    } else if (parameters_note->pitch_bend == key_nr) {
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = 200;
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = 0;
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = 0;
    } else if (keyboard[key]) {
        if (key_nr != column) {
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = 80;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = 80;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = 80;
        } else {
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = g_pCurIconCol->r;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = g_pCurIconCol->g;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = g_pCurIconCol->b;
        }
    } else if (key_nr != column) {
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = (int) (g_pCurIconCol->r * 0.3f);
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = (int) (g_pCurIconCol->g * 0.3f);
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = (int) (g_pCurIconCol->b * 0.3f);
    } else {
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = g_pCurIconCol->r;
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = g_pCurIconCol->g;
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = g_pCurIconCol->b;
    }
    grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.a = keyboard[key] - 128;
}

/*
================
undo_redo_parameter_volume

Undo and redo of the volume
================
*/
int undo_redo_parameter_volume(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, parameters_note->volume, 0, 0, 0, 0, 0, undo_redo_parameter_volume, NULL, NULL, NULL);

    parameters_note->volume = a;
    if (current_parameter_mode == 0) {
        set_slider_value(volume_parameters_slider, (short) (parameters_note->volume / 327));
    }
    return 0;
}

/*
================
undo_redo_parameter_pitch_bend

Undo and redo of the pitch bend
================
*/
int undo_redo_parameter_pitch_bend(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, parameters_note->pitch_bend, 0, 0, 0, 0, 0, undo_redo_parameter_pitch_bend, NULL, NULL, NULL);

    parameters_note->pitch_bend = a;
    return 0;
}

/*
================
undo_redo_parameter_sample_offset

Undo and redo of the start in the sample
================
*/
int undo_redo_parameter_sample_offset(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, parameters_note->sample_offset, 0, 0, 0, 0, 0, undo_redo_parameter_sample_offset,
            NULL, NULL, NULL);

    parameters_note->sample_offset = a;
    return 0;
}

/*
================
undo_redo_parameter_paste_note

Undo and redo of a whole note
================
*/
int undo_redo_parameter_paste_note(int a, int b, int c, int d, int e, int f)
{
    NOTE note;

    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, undo_redo_parameter_paste_note, NULL, NULL, NULL);

    memcpy(&note, note_ptr[parameters_saved_note_nr], sizeof(note));

    delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * parameters_saved_row, parameters_saved_column, 1);
    parameters_saved_note_nr = ChangeNoteProperties(&undo_redo_parameters_note, parameters_saved_note_nr);

    if (add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * parameters_saved_row, parameters_saved_note_nr)
            != -1) {
        create_fast_index();
    }

    memcpy(&undo_redo_parameters_note, &note, sizeof(undo_redo_parameters_note));

    parameters_note = note_ptr[parameters_saved_note_nr];

    return 0;
}

/*
================
note_parameters_vol_slider_callback

The volume slider was moved. It runs from 0 to 100
================
*/
void note_parameters_vol_slider_callback(int value)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
    }
    if (logit) {
        reset_undo_buffer();
        undoredo_add_item(2, parameters_note->volume, 0, 0, 0, 0, 0, undo_redo_parameter_volume, NULL, NULL, NULL);
    }

    parameters_note->volume = value * 327;
    area_parameters_changed |= 1;
}

/*
================
edit_note_parameters_switch_mode

Removes the icons of the old page and sets up those of the new one
================
*/
void edit_note_parameters_switch_mode(int old_parmeter_mode, int new_parmeter_mode)
{
    int i;

    switch (old_parmeter_mode) {
    case 0:
        for (i = 0; i < NUM_VOLUME_PARAMETER_ICONS; i++) {
            BF_IconUnPrint(&volume_parameters_icon_id[i]);
        }
        for (i = 0; i < NUM_VOLUME_PARAMETER_ICONS; i++) {
            Destroy_Button(volume_parameters_button[i]);
            volume_parameters_button[i] = NULL;
        }
        for (i = 0; i < NUM_BOARDER_PARAMETER_ICONS; i++) {
            BF_IconUnPrint(&boarder_parameters_icon_id[i]);
        }
        destroy_slider(&volume_parameters_slider);
        break;
    case 1:
        for (i = 0; i < NUM_BOARDER_PARAMETER_ICONS; i++) {
            BF_IconUnPrint(&boarder_parameters_icon_id[i]);
        }
        break;
    case 2:
        g_bDrawSampleData = 0;
        for (i = 0; i < NUM_OFFSET_PARAMETER_ICONS; i++) {
            BF_IconUnPrint(&samp_offset_parameters_icon_id[i]);
        }
        Destroy_Button(samp_offset_parameters_button);
        samp_offset_parameters_button = NULL;
        destroy_sample_draw(&parameter_sample_draw);
        break;
    case 3:
    case 4:
    case 5:
        for (i = 0; i < NUM_ENV_PARAMETER_ICONS; i++) {
            BF_IconUnPrint(&env_parameters_icon_id[i]);
        }
        break;
    }

    switch (new_parmeter_mode) {
    case 0:
        for (i = 0; i < NUM_VOLUME_PARAMETER_ICONS; i++) {
            volume_parameters_icon_id[i] = BF_IconPrint(volume_parameters_icon_info[i].icon,
                    volume_parameters_icon_info[i].x, volume_parameters_icon_info[i].y, 2700, 0x80FFDF28, 0);
        }

        for (i = 0; i < NUM_VOLUME_PARAMETER_ICONS; i++) {
            int width;
            int height;

            BF_IconGetSize(volume_parameters_icon_info[i].icon, &width, &height);

            volume_parameters_button[i] = Create_Button(volume_parameters_icon_info[i].x,
                    volume_parameters_icon_info[i].y, width, height, click_fx_dummy, NULL, set_cursor_over,
                    reset_cursor_over, 1, NULL, volume_parameters_icon_info[i].tool_tip);

            volume_parameters_button[i]->data_store = &volume_parameters_cursor_over[i];
            volume_parameters_cursor_over[i] = 0;
        }

        volume_parameters_slider = create_slider(volume_parameters_slider_info[0].x, volume_parameters_slider_info[0].y,
                volume_parameters_slider_info[1].x, volume_parameters_slider_info[0].y, 2700, 0, 0, 100,
                (short) (parameters_note->volume / 327), note_parameters_vol_slider_callback,
                volume_parameters_slider_info[0].icon, volume_parameters_slider_info[0].tool_tip,
                volume_parameters_slider_info[1].icon, volume_parameters_slider_info[1].tool_tip,
                volume_parameters_slider_info[2].icon, volume_parameters_slider_info[2].tool_tip, 3);

        for (i = 0; i < NUM_BOARDER_PARAMETER_ICONS; i++) {
            boarder_parameters_icon_id[i] = BF_IconPrint(boarder_parameters_icon_info[i].icon,
                    boarder_parameters_icon_info[i].x, boarder_parameters_icon_info[i].y, 2700, 0x80FFDF28, 0);
        }

        main_parameters_button[PARAMETER_ICON_CURRENT]->tool_tip_index = TOOL_TIP_0469;
        break;
    case 1:
        for (i = 0; i < NUM_BOARDER_PARAMETER_ICONS; i++) {
            boarder_parameters_icon_id[i] = BF_IconPrint(boarder_parameters_icon_info[i].icon,
                    boarder_parameters_icon_info[i].x, boarder_parameters_icon_info[i].y, 2700, 0x80FFDF28, 0);
        }

        if (parameters_note->key_nr < 8) {
            parameters_keyboard->x_pos = 0;
        } else if (parameters_note->key_nr >= 81) {
            parameters_keyboard->x_pos = 1280;
        } else {
            parameters_keyboard->x_pos = (parameters_note->key_nr - 8) * 16;
        }
        parameters_keyboard->snap_to_x = parameters_keyboard->x_pos;

        main_parameters_button[PARAMETER_ICON_CURRENT]->tool_tip_index = TOOL_TIP_0467;
        break;
    case 2:
        {
            short *sample_location;
            int sample_length;

            for (i = 0; i < NUM_OFFSET_PARAMETER_ICONS; i++) {
                int sample_length =
                        sample_ptr[instrument_ptr[parameters_note->instrument]->key_assign.sample_nr].length;

                if (i == 0) {
                    samp_offset_parameters_icon_id[i] = BF_IconPrint(samp_offset_parameters_icon_info[i].icon,
                            (int) (samp_offset_parametrer_slider_x[0] + parameters_note->sample_offset
                            * ((float) (samp_offset_parametrer_slider_x[1] - samp_offset_parametrer_slider_x[0])
                            / sample_length)), samp_offset_parameters_icon_info[i].y, 2720, 0x800000C8, 0);
                } else {
                    samp_offset_parameters_icon_id[i] = BF_IconPrint(samp_offset_parameters_icon_info[i].icon,
                            samp_offset_parameters_icon_info[i].x, samp_offset_parameters_icon_info[i].y, 2700,
                            0x80FFDF28, 0);
                }
            }

            samp_offset_parameters_button = Create_Button(samp_offset_parametrer_slider_x[0],
                    samp_offset_parametrer_slider_y[0], samp_offset_parametrer_slider_x[1]
                    - samp_offset_parametrer_slider_x[0], samp_offset_parametrer_slider_y[1]
                    - samp_offset_parametrer_slider_y[0], click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 0,
                    NULL, TOOL_TIP_0100);

            samp_offset_parameters_button->data_store = &samp_offset_parameters_cursor_over;
            samp_offset_parameters_cursor_over = 0;

            parameter_sample_draw = initialise_sample_draw(samp_offset_parametrer_slider_x[0],
                    samp_offset_parametrer_slider_y[0], samp_offset_parametrer_slider_x[1]
                    - samp_offset_parametrer_slider_x[0], samp_offset_parametrer_slider_y[1]
                    - samp_offset_parametrer_slider_y[0], 2700, 62, 192, 64);

            for (i = 0; i < samp_offset_parametrer_slider_x[1] - samp_offset_parametrer_slider_x[0]; i++) {
                parameter_sample_draw->pLines->line_set->line_list[i].xyz1.z = 2710;
                parameter_sample_draw->pLines->line_set->line_list[i].xyz2.z = 2710;
            }
            sample_location = sample_ptr[instrument_ptr[parameters_note->instrument]->key_assign.sample_nr].location;
            sample_length = sample_ptr[instrument_ptr[parameters_note->instrument]->key_assign.sample_nr].length;
            update_line_list(sample_location, 0, sample_length, parameter_sample_draw);
            g_bDrawSampleData = 1;
            main_parameters_button[PARAMETER_ICON_CURRENT]->tool_tip_index = TOOL_TIP_0468;
        }
        break;
    case 3:
        {
            ENVELOPE *envelope;

            envelope = envelope_ptr[instrument_ptr[parameters_note->instrument]->volume_envelope];
            envelope_editor_update(envelope, 1, 1);
            for (i = 0; i < NUM_ENV_PARAMETER_ICONS; i++) {
                env_parameters_icon_id[i] = BF_IconPrint(env_parameters_icon_info[i].icon,
                        env_parameters_icon_info[i].x, env_parameters_icon_info[i].y, 2700, 0x80FFDF28, 0);
            }

            main_parameters_button[PARAMETER_ICON_CURRENT]->tool_tip_index = TOOL_TIP_0470;
        }
        break;
    case 4:
        {
            ENVELOPE *envelope;

            envelope = envelope_ptr[instrument_ptr[parameters_note->instrument]->pitch_envelope];
            envelope_editor_update(envelope, 1, 2);
            for (i = 0; i < NUM_ENV_PARAMETER_ICONS; i++) {
                env_parameters_icon_id[i] = BF_IconPrint(env_parameters_icon_info[i].icon,
                        env_parameters_icon_info[i].x, env_parameters_icon_info[i].y, 2700, 0x80FFDF28, 0);
            }

            main_parameters_button[PARAMETER_ICON_CURRENT]->tool_tip_index = TOOL_TIP_0471;
        }
        break;
    case 5:
        {
            ENVELOPE *envelope;

            envelope = envelope_ptr[instrument_ptr[parameters_note->instrument]->pan_envelope];
            envelope_editor_update(envelope, 1, 3);
            for (i = 0; i < NUM_ENV_PARAMETER_ICONS; i++) {
                env_parameters_icon_id[i] = BF_IconPrint(env_parameters_icon_info[i].icon,
                        env_parameters_icon_info[i].x, env_parameters_icon_info[i].y, 2700, 0x80FFDF28, 0);
            }

            main_parameters_button[PARAMETER_ICON_CURRENT]->tool_tip_index = TOOL_TIP_0472;
        }
        break;
    }
}

/*
================
edit_note_parameters_init

Starts to change the parameters of a note
================
*/
void edit_note_parameters_init(int note_nr, int col, int row)
{
    area_parameters_changed = 0;

    deactivate_all_icons_but_savesess();

    parameters_note = &parameter_note_editing_n;
    memcpy(parameters_note, note_ptr[note_nr], sizeof(*parameters_note));

    parameters_saved_row = row;
    parameters_saved_column = col;
    parameters_saved_note_nr = note_nr;

    parameters_mode = 1;

    if (current_parameter_mode >= 3) {
        edit_note_parameters_switch_mode(current_parameter_mode, 0);
        current_parameter_mode = 0;
    }
    {
        int width;
        int height;

        BF_IconGetSize(main_parameters_icon_info[PARAMETER_ICON_RIGHT_ARROW].icon, &width, &height);
        pointer_auto_move_set(main_parameters_icon_info[PARAMETER_ICON_RIGHT_ARROW].x + (width >> 1),
                main_parameters_icon_info[PARAMETER_ICON_RIGHT_ARROW].y + (height >> 1));
    }
    comms_play_vag(4);

    reset_undo_buffer();
}

/*
================
edit_note_parameters_area_init

Starts to change the parameters of all notes in the selection. What isn't touched stays as it is
================
*/
void edit_note_parameters_area_init(void)
{
    int col;
    int row;
    int note_nr;
    int column_start;
    int column_end;
    int row_start;
    int row_end;

    column_start = MIN(riff_grid->selection.column_end, riff_grid->selection.column_start);
    column_end = MAX(riff_grid->selection.column_end, riff_grid->selection.column_start);
    row_start = MIN(riff_grid->selection.row_end, riff_grid->selection.row_start);
    row_end = MAX(riff_grid->selection.row_end, riff_grid->selection.row_start);
    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0);
            if (note_nr != -1) {
                break;
            }
        }
        if (note_nr != -1) {
            riff_selection_mode = 0;
            break;
        }
    }

    if (note_nr == -1) {
        riff_selection_mode = 0;
        riff_grid->selection.selection_mode = 0;
        riff_grid->selection.sprite->nr_sprites = 0;
        update_grid(riff_grid);
    } else {
        parameters_note = &parameter_note_editing_n;
        memcpy(parameters_note, note_ptr[note_nr], sizeof(*parameters_note));

        parameters_note->volume = 0x4000;
        set_slider_value(volume_parameters_slider, (short) (parameters_note->volume / 327));
        parameters_note->mute = 0;
        parameters_note->pitch_bend = 255;
        parameters_note->sample_offset = 0;
        parameters_note->key_nr = 255;

        parameters_mode = 4;

        if (current_parameter_mode >= 3 || current_parameter_mode == -1) {
            edit_note_parameters_switch_mode(current_parameter_mode, 0);
            current_parameter_mode = 0;
        }
        area_parameters_changed = 0;
        deactivate_all_icons_but_savesess();
        {
            int width;
            int height;

            BF_IconGetSize(main_parameters_icon_info[PARAMETER_ICON_RIGHT_ARROW].icon, &width, &height);
            pointer_auto_move_set(main_parameters_icon_info[PARAMETER_ICON_RIGHT_ARROW].x + (width >> 1),
                    main_parameters_icon_info[PARAMETER_ICON_RIGHT_ARROW].y + (height >> 1));
        }
        comms_play_vag(4);

        reset_undo_buffer();
    }
}

/*
================
edit_note_parameters_destroy

Back to the riff
================
*/
void edit_note_parameters_destroy(void)
{
    parameters_mode = 0;

    if (area_parameters_changed) {
        riff_editor_made_changes = 1;
    }
    reactivate_all_icons_but_savesess();

    pointer_auto_move_back();
    comms_play_vag(3);

    reset_undo_buffer();
}

/*
================
edit_note_parameters_msg_apply_changes_yes

Puts the changed parameters into the note, or into those of the selection
================
*/
void edit_note_parameters_msg_apply_changes_yes(void)
{
    if (parameters_mode != 4) {
        delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * parameters_saved_row,
                parameters_saved_column, 1);
        parameters_saved_note_nr = ChangeNoteProperties(parameters_note, parameters_saved_note_nr);

        if (add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * parameters_saved_row, parameters_saved_note_nr)
                != -1) {
            create_fast_index();
        }
    } else {
        int col;
        int row;
        int note_nr;
        int mult;
        int column_start;
        int column_end;
        int row_start;
        int row_end;

        reset_undo_buffer();

        column_start = MIN(riff_grid->selection.column_end, riff_grid->selection.column_start);
        column_end = MAX(riff_grid->selection.column_end, riff_grid->selection.column_start);
        row_start = MIN(riff_grid->selection.row_end, riff_grid->selection.row_start);
        row_end = MAX(riff_grid->selection.row_end, riff_grid->selection.row_start);

        for (row = row_start; row <= row_end; row++) {
            for (col = column_start; col <= column_end; col++) {
                note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0);
                if (note_nr != -1) {
                    mult = get_riff_zoom_multiplier(riff_edit_zoom);

                    if (delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0) != -1) {
                        NOTE temp_note;

                        memcpy(&temp_note, note_ptr[note_nr], sizeof(temp_note));

                        if (area_parameters_changed & 1) {
                            temp_note.volume = parameters_note->volume;
                        }
                        if (area_parameters_changed & 2) {
                            temp_note.mute = parameters_note->mute;
                        }
                        if (area_parameters_changed & 4) {
                            temp_note.pitch_bend = parameters_note->pitch_bend;
                        }
                        if (area_parameters_changed & 8) {
                            temp_note.sample_offset = parameters_note->sample_offset;
                        }
                        note_nr = ChangeNoteProperties(&temp_note, note_nr);

                        add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row, note_nr);
                    }
                }
            }
        }

        create_fast_index();

        riff_selection_mode = 0;
    }

    edit_note_parameters_destroy();
}

/*
================
edit_note_parameters_render

Draws the page, or nothing without a note
================
*/
void edit_note_parameters_render(void)
{
    int i;

    if (!parameters_note) {
        note_parameters_alpha = 0;
        set_slider_visibleyn(volume_parameters_slider, 0);
    } else {
        note_parameters_alpha = 128;
        set_slider_visibleyn(volume_parameters_slider, 1);
    }

    for (i = 0; i < NUM_MAIN_PARAMETER_ICONS; i++) {
        BF_IconEditRGBA(main_parameters_icon_id[i], (note_parameters_alpha << 24) | 0xFFDF28);
    }
    switch (current_parameter_mode) {
    case 0:
        for (i = 0; i < NUM_VOLUME_PARAMETER_ICONS; i++) {
            BF_IconEditRGBA(volume_parameters_icon_id[i], (note_parameters_alpha << 24) | 0xFFDF28);
        }
        for (i = 0; i < NUM_BOARDER_PARAMETER_ICONS; i++) {
            BF_IconEditRGBA(boarder_parameters_icon_id[i], (note_parameters_alpha << 24) | 0xFFDF28);
        }
        break;
    case 1:
        for (i = 0; i < NUM_BOARDER_PARAMETER_ICONS; i++) {
            BF_IconEditRGBA(boarder_parameters_icon_id[i], (note_parameters_alpha << 24) | 0xFFDF28);
        }
        break;
    case 2:
        for (i = 0; i < NUM_OFFSET_PARAMETER_ICONS; i++) {
            BF_IconEditRGBA(samp_offset_parameters_icon_id[i], (note_parameters_alpha << 24) | 0xFFDF28);
        }
        BF_IconEditRGBA(samp_offset_parameters_icon_id[PARAMETER_ICON_SAMP_OFFSET],
                (note_parameters_alpha << 24) | 0xC8);
        break;
    }

    BF_IconEditIcon(main_parameters_icon_id[PARAMETER_ICON_CURRENT], parameter_mode_icons[current_parameter_mode]);

    if (parameters_note) {
        switch (current_parameter_mode) {
        case 0:
            BF_IconEditIcon(volume_parameters_icon_id[VOLUME_PARAMETER_ICON_MUTE],
                    parameters_note->mute ? ICON_NOTEP_MUTE_ON : ICON_NOTEP_MUTE_OFF);
            if (parameters_mode == 1 || parameters_mode == 4) {
                set_slider_enabledyn(volume_parameters_slider, 1);
            } else {
                set_slider_enabledyn(volume_parameters_slider, 0);
            }
            break;
        case 1:
            {
                int nScrollX = 0;

                prime_grid_scroll(parameters_keyboard);
                prime_grid_scroll(parameters_octaves);

                if (over_grid(parameters_keyboard, pointer.x >> 4, pointer.y >> 4) == 1) {
                    if (controller1.Left) {
                        nScrollX = -(controller1.Left >> 4);
                    } else if (controller1.Right) {
                        nScrollX = controller1.Right >> 4;
                    }
                }
                parameters_keyboard->far_y_scroll = 0;
                parameters_keyboard->changed = 1;

                scroll_grid_position(parameters_keyboard, nScrollX, 0);

                parameters_octaves->last_x_scroll = parameters_keyboard->last_x_scroll;
                parameters_octaves->x_pos = parameters_keyboard->x_pos;
                parameters_octaves->changed = parameters_keyboard->changed;
                parameters_octaves->scrolled = parameters_keyboard->scrolled;

                update_grid_sprites(parameters_keyboard, pointer.x, pointer.y);
                update_grid_sprites(parameters_octaves, pointer.x, pointer.y);

                render_grid(parameters_keyboard, pointer.x, pointer.y);
                render_grid(parameters_octaves, pointer.x, pointer.y);

                VF_PrintKeyboard(parameters_keyboard, 1);
            }
            break;
        case 2:
            {
                int sample_length;
                int width;
                int height;

                sample_length = sample_ptr[instrument_ptr[parameters_note->instrument]->key_assign.sample_nr].length;

                BF_IconGetSize(samp_offset_parameters_icon_info[PARAMETER_ICON_SAMP_OFFSET].icon, &width, &height);
                BF_IconEditXYZ(samp_offset_parameters_icon_id[PARAMETER_ICON_SAMP_OFFSET],
                        (int) (samp_offset_parametrer_slider_x[0] - width + parameters_note->sample_offset
                        * ((float) (samp_offset_parametrer_slider_x[1] - samp_offset_parametrer_slider_x[0])
                        / sample_length)), samp_offset_parameters_icon_info[PARAMETER_ICON_SAMP_OFFSET].y, 2720, 0);

                draw_sample_data(parameter_sample_draw);
            }
            break;
        case 3:
            render_envelope_edit();
            break;
        case 4:
            render_envelope_edit();
            break;
        case 5:
            render_envelope_edit();
            break;
        }
    }
}

/*
================
edit_note_parameters_loop

One frame of the parameters: finds the note, asks the arrows and the controls of the page
================
*/
void edit_note_parameters_loop(void)
{
    int i;
    int row;
    int column;

    if (message_active == 0) {
        if (parameters_mode == 0) {
            if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)) {
                int note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);

                if (note_nr != -1) {
                    if (parameters_note != note_ptr[note_nr]) {
                        parameters_note = note_ptr[note_nr];
                        edit_note_parameters_switch_mode(current_parameter_mode,
                                current_parameter_mode != -1 ? current_parameter_mode : 0);
                        if (current_parameter_mode == -1) {
                            current_parameter_mode = 0;
                        }
                    }
                }
            }
        } else if (parameters_mode != 1 && parameters_mode != 4) {
            parameters_note = NULL;
        }

        if (parameters_note) {
            for (i = 0; i < 3; i++) {
                Process_Button(main_parameters_button[i]);
            }
            if (*controller1.OFFaction_btn) {
                int max;

                if (parameters_mode == 1 || parameters_mode == 4) {
                    max = 3;
                } else {
                    max = 6;
                }
                if (main_parameters_cursor_over[PARAMETER_ICON_RIGHT_ARROW]) {
                    int new_parameter_mode = current_parameter_mode;

                    new_parameter_mode++;
                    if (new_parameter_mode >= max) {
                        new_parameter_mode = 0;
                    }
                    edit_note_parameters_switch_mode(current_parameter_mode, new_parameter_mode);
                    current_parameter_mode = new_parameter_mode;
                }
                if (main_parameters_cursor_over[PARAMETER_ICON_LEFT_ARROW]) {
                    int new_parameter_mode = current_parameter_mode;

                    new_parameter_mode--;
                    if (new_parameter_mode < 0) {
                        new_parameter_mode = max - 1;
                    }
                    edit_note_parameters_switch_mode(current_parameter_mode, new_parameter_mode);
                    current_parameter_mode = new_parameter_mode;
                }
            }

            if (parameters_mode == 1 || parameters_mode == 4) {
                NOTE note;

                memcpy(&note, parameters_note, sizeof(note));

                switch (current_parameter_mode) {
                case 0:
                    for (i = 0; i < NUM_VOLUME_PARAMETER_ICONS; i++) {
                        Process_Button(volume_parameters_button[i]);
                    }
                    if (*controller1.OFFaction_btn) {
                        if (volume_parameters_cursor_over[VOLUME_PARAMETER_ICON_MUTE]) {
                            note.mute = !note.mute;
                            area_parameters_changed |= 2;
                        }
                    }
                    break;
                case 1:
                    {
                        int x;
                        int y;
                        int w;
                        int h;
                        int column;

                        if (controller1.Left == 0 && controller1.Right == 0) {
                            if (grid_get_row_column_at_cursor(parameters_keyboard, pointer.x, pointer.y, NULL, &column,
                                    &x, &y, &w, &h) == 1) {
                                if (keyboard[column % 12] == 0) {
                                    h -= 128;
                                }
                                if (parameters_keyboard->x_pos == parameters_keyboard->snap_to_x
                                        && parameters_keyboard->y_pos == parameters_keyboard->snap_to_y) {
                                    check_gravity_point_manual(x - 27648, y - 28672, w, h);
                                }
                            }
                        }

                        if (*controller1.OFFaction_btn) {
                            if (parameters_keyboard->overgrid.found) {
                                reset_undo_buffer();
                                undoredo_add_item(2, note.pitch_bend, 0, 0, 0, 0, 0, undo_redo_parameter_pitch_bend,
                                        NULL, NULL, NULL);

                                if (note.pitch_bend != parameters_keyboard->overgrid.column) {
                                    note.pitch_bend = parameters_keyboard->overgrid.column;
                                } else {
                                    note.pitch_bend = 255;
                                }
                                if (parameters_mode != 4) {
                                    PS_trigger_note(&note, 0);
                                }
                                area_parameters_changed |= 4;
                            }
                        }
                    }
                    break;
                case 2:
                    Process_Button(samp_offset_parameters_button);
                    if (samp_offset_parameters_cursor_over) {
                        int sample_length;

                        sample_length =
                                sample_length =
                                sample_ptr[instrument_ptr[parameters_note->instrument]->key_assign.sample_nr].length;
                        if (controller1.ONRight || controller1.ONLeft || *controller1.OFFaction_btn) {
                            reset_undo_buffer();
                            undoredo_add_item(2, note.sample_offset, 0, 0, 0, 0, 0, undo_redo_parameter_sample_offset,
                                    NULL, NULL, NULL);

                            area_parameters_changed |= 8;
                        }
                        if (*controller1.OFFaction_btn) {
                            note.sample_offset = ((pointer.x >> 4) - samp_offset_parametrer_slider_x[0]) * sample_length
                                    / (samp_offset_parametrer_slider_x[1] - samp_offset_parametrer_slider_x[0]);
                        }
                        if (controller1.Right) {
                            note.sample_offset += (controller1.Right >> 5) * (sample_length / 100);
                            if (note.sample_offset >= sample_length) {
                                note.sample_offset = sample_length;
                            }
                        }
                        if (controller1.Left) {
                            note.sample_offset -= (controller1.Left >> 5) * (sample_length / 100);
                            if (note.sample_offset < 0) {
                                note.sample_offset = 0;
                            }
                        }
                    }
                    break;
                case 3:
                    break;
                case 4:
                    break;
                case 5:
                    break;
                }

                if (controller1.OFFStart) {
                    if (parameters_mode != 4) {
                        PS_trigger_note(&note, 0);
                    }
                }

                memcpy(parameters_note, &note, sizeof(*parameters_note));

                if (*controller1.OFFcancel_btn) {
                    if (area_parameters_changed) {
                        Create_Message2(1, APPLY_CHANGES, 1, 1, 1, edit_note_parameters_msg_apply_changes_yes,
                                edit_note_parameters_destroy);
                    } else {
                        edit_note_parameters_destroy();
                    }
                    *controller1.OFFcancel_btn = 0;
                }
            }
        }
    }
    edit_note_parameters_render();
}

static int nOctaveY = 425;

/*
================
note_parameters_keyboard_init

Sets up the keyboard of the pitch bend
================
*/
void note_parameters_keyboard_init(void)
{
    parameters_keyboard = create_grid(353, nOctaveY + 8, 252, 37, 1, 96, 1, 73, 14, 25, 2700, &g_nZero,
            "noteparams.c", 1286);

    parameters_keyboard->precidence = 1;

    parameters_keyboard->rows->r = 0;
    parameters_keyboard->rows->g = 0;
    parameters_keyboard->rows->b = 0;

    parameters_keyboard->get_data = parameter_keyboard_get_data;
    parameters_keyboard->overgrid.update_if_changed = 1;
    parameters_keyboard->bDrawMainSpr = 0;

    parameters_octaves = create_grid(353, nOctaveY, 252, 8, 1, 8, 1, 3, 190, 8, 2710, &g_nZero, "noteparams.c", 1312);

    parameters_octaves->initialise_data = octave_count_reset_strings;
    parameters_octaves->get_data = octave_count_numbers;
    parameters_octaves->render_data = octave_count_render_strings;
    parameters_octaves->bgnd_a = 0;

    octave_count_set_colours(parameters_octaves);
}
