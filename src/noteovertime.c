// noteovertime.c -- the riff editor's panel for a selection of notes (parameters_mode 3): fills it with an arpeggio, or
// changes the volume or the sample offset of its notes over time

#include "common.h"

enum {
    NOT_FUNCTION_LEFT, NOT_FUNCTION_RIGHT, NOT_FUNCTION_ICON, NOT_FUNCTION_TOP, NOT_FUNCTION_BOTTOM, NOT_RAMP1,
    NOT_RAMP2, NOT_RAMP3, NOT_ICONS
};

int not_function = 0;
int not_pattern_slider = -1;
int not_timing_slider = -1;
int not_vfrom_slider = -1;
int not_vto_slider = -1;
int not_ofrom_slider = -1;
int not_oto_slider = -1;
ARPEGGIATOR_DATA arpeggiator_data[15] = {
    { "Arpeggiator 01", 3, { 0, 4, 7 } },
    { "Arpeggiator 02", 3, { 0, 3, 7 } },
    { "Arpeggiator 03", 4, { 0, 4, 7, 10 } },
    { "Arpeggiator 04", 4, { 0, 3, 7, 10 } },
    { "Arpeggiator 05", 4, { 0, 4, 7, 11 } },
    { "Arpeggiator 06", 3, { 0, 4, 9 } },
    { "Arpeggiator 07", 3, { 0, 3, 9 } },
    { "Arpeggiator 08", 3, { 0, 4, 8 } },
    { "Arpeggiator 09", 4, { 0, 3, 6, 9 } },
    { "Arpeggiator 10", 3, { 0, 5, 7 } },
    { "Arpeggiator 11", 3, { 0, 2, 7 } },
    { "Arpeggiator 12", 4, { 0, 3, 6, 14 } },
    { "Arpeggiator 13", 5, { 0, 4, 7, 10, 14 } },
    { "Arpeggiator 14", 5, { 0, 3, 7, 10, 14 } },
    { "Arpeggiator 15", 6, { 0, 4, 7, 10, 14, 17 } }
};
int not_from_key;
int not_from_row;
int not_to_key;
int not_to_row;
int not_old_parameters_mode;
int not_arpeggiator_pattern;
int not_arpeggiator_timing;
int not_from[2];
int not_to[2];
int not_ramp[2];
NOT_ICON not_icon[NOT_ICONS];

/*
================
over_not_icon

Is the pointer over one of the panel's icons? On request, the icon attracts the pointer
================
*/
int over_not_icon(int icon, int apply_gravity)
{
    int px;
    int py;

    px = pointer.x >> 4;
    py = pointer.y >> 4;
    if (px >= not_icon[icon].x && px <= not_icon[icon].x + not_icon[icon].w && py >= not_icon[icon].y
            && py <= not_icon[icon].y + not_icon[icon].h) {
        if (apply_gravity) {
            check_gravity_point_manual(not_icon[icon].x << 4, not_icon[icon].y << 4, not_icon[icon].w << 4,
                    not_icon[icon].h << 4);
        }
        return 1;
    }
    return 0;
}

/*
================
not_close

Removes the panel's icons and sliders and goes back to the parameters that were there before
================
*/
void not_close(void)
{
    int i;

    if (parameters_mode != 3) {
        return;
    }

    riff_selection_mode = 0;

    for (i = 0; i < NOT_ICONS; i++) {
        BF_IconUnPrint(&not_icon[i].iconhandle);
        Destroy_Button(not_icon[i].buttonhandle);
        not_icon[i].buttonhandle = NULL;
    }

    destroy_slider(&not_pattern_slider);
    destroy_slider(&not_timing_slider);
    destroy_slider(&not_vfrom_slider);
    destroy_slider(&not_vto_slider);
    destroy_slider(&not_ofrom_slider);
    destroy_slider(&not_oto_slider);

    pointer_auto_move_back();

    reset_undo_buffer();

    parameters_mode = not_old_parameters_mode;
}

/*
================
not_apply_changes

Function 0 adds the notes of the arpeggio wherever the selection has room for them. The others give each selected note a
volume or a sample offset between "from" and "to", along the ramp: straight, or one of the factory envelopes 3 to 6.
Then closes the panel
================
*/
void not_apply_changes(void)
{
    int note_nr;
    int len;
    int max_len;
    int key;
    int row;
    int pos;
    int n;
    int r;
    float f1;
    float f2;
    float f3;
    NOTE note;

    if (not_function == 0) {
        len = 32;
        row = not_from_row - 1 - not_arpeggiator_timing;
        pos = -1;

        while (1) {
            pos = (pos + 1) % arpeggiator_data[not_arpeggiator_pattern].nr_positions;
            row += not_arpeggiator_timing + 1;
            if (row > not_to_row) {
                break;
            }

            key = not_from_key + arpeggiator_data[not_arpeggiator_pattern].positions[pos];
            if (key > not_to_key) {
                continue;
            }

            note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, key, 1);
            if (note_nr != -1) {
                continue;
            }

            max_len = get_max_note_length(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, key);
            if (max_len < len) {
                continue;
            }

            memset(&note, 0, sizeof(note));
            note.instrument = default_note.instrument;
            note.key_nr = key;
            note.length = len;
            note.volume = default_note.volume;
            note.pitch_bend = default_note.pitch_bend;
            note.mute = default_note.mute;
            note_nr = NewNote(&note);
            if (note_nr == -1) {
                continue;
            }

            riff_editor_made_changes = 1;

            if (add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row, note_nr) == -1) {
                continue;
            }

            use_instrument(note.instrument);
            UseNote(note_nr);
            create_fast_index();
        }
    } else {
        for (n = 0; n < work_riff->nr_notes; n++) {
            if (note_ptr[work_riff->notes[n].note_nr]->key_nr >= not_from_key
                    && note_ptr[work_riff->notes[n].note_nr]->key_nr <= not_to_key
                    && work_riff->notes[n].offset >= get_riff_zoom_multiplier(riff_edit_zoom) * not_from_row
                    && work_riff->notes[n].offset <= get_riff_zoom_multiplier(riff_edit_zoom) * not_to_row) {
                memcpy(&note, note_ptr[work_riff->notes[n].note_nr], sizeof(note));

                f1 = work_riff->notes[n].offset / get_riff_zoom_multiplier(riff_edit_zoom);
                f1 -= not_from_row;
                f1 /= not_to_row - not_from_row;
                if (not_ramp[not_function - 1] == 0) {
                    f2 = f1;
                    if (not_from[not_function - 1] > not_to[not_function - 1]) {
                        f2 = 1.0f - f2;
                    }
                } else if (not_ramp[not_function - 1] == 1) {
                    r = 3;
                    if (not_from[not_function - 1] > not_to[not_function - 1]) {
                        r = 4;
                    }
                    f2 = envelope_ptr[r]->points[(int) (f1 * 31.0f)].value;
                    f2 /= envelope_ptr[r]->HighValue;
                } else if (not_ramp[not_function - 1] == 2) {
                    r = 5;
                    if (not_from[not_function - 1] > not_to[not_function - 1]) {
                        r = 6;
                    }
                    f2 = envelope_ptr[r]->points[(int) (f1 * 31.0f)].value;
                    f2 /= envelope_ptr[r]->HighValue;
                }
                f3 = not_to[not_function - 1] - not_from[not_function - 1];
                if (f3 < 0.0f) {
                    f2 = 1.0f - f2;
                }
                f3 *= f2;
                f3 += not_from[not_function - 1];

                riff_editor_made_changes = 1;

                if (not_function == 1) {
                    note.volume = (int) f3 * 327;
                } else {
                    f3 = f3 / 100.0f * sample_ptr[instrument_ptr[note.instrument]->key_assign.sample_nr].length;
                    note.sample_offset = (int) f3;
                }

                work_riff->notes[n].note_nr = ChangeNoteProperties(&note, work_riff->notes[n].note_nr);
                create_fast_index();
            }
        }
    }

    update_grid(riff_grid);

    not_close();
}

/*
================
not_pattern_undo_redo

Puts back an earlier pattern. Undo and redo are the same function: each records the value it replaces. The other sliders
do the same
================
*/
int not_pattern_undo_redo(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(1, not_arpeggiator_pattern, 0, 0, 0, 0, 0, not_pattern_undo_redo,
            not_pattern_undo_redo, NULL, NULL);
    not_arpeggiator_pattern = a;
    set_slider_value(not_pattern_slider, not_arpeggiator_pattern + 1);
    return 0;
}

/*
================
not_pattern_slider_callback
================
*/
void not_pattern_slider_callback(int value)
{
    if (*controller1.ONaction_btn) {
        reset_undo_buffer();
        undoredo_add_item(1, not_arpeggiator_pattern, 0, 0, 0, 0, 0, not_pattern_undo_redo,
                not_pattern_undo_redo, NULL, NULL);
    }

    not_arpeggiator_pattern = value - 1;
}

/*
================
not_timing_undo_redo
================
*/
int not_timing_undo_redo(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(1, not_arpeggiator_timing, 0, 0, 0, 0, 0, not_timing_undo_redo, not_timing_undo_redo, NULL, NULL);
    not_arpeggiator_timing = a;
    set_slider_value(not_timing_slider, not_arpeggiator_timing + 1);
    return 0;
}

/*
================
not_timing_slider_callback
================
*/
void not_timing_slider_callback(int value)
{
    if (*controller1.ONaction_btn) {
        reset_undo_buffer();
        undoredo_add_item(1, not_arpeggiator_timing, 0, 0, 0, 0, 0, not_timing_undo_redo,
                not_timing_undo_redo, NULL, NULL);
    }

    not_arpeggiator_timing = value - 1;
}

/*
================
not_vfrom_undo_redo
================
*/
int not_vfrom_undo_redo(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(1, not_from[0], 0, 0, 0, 0, 0, not_vfrom_undo_redo, not_vfrom_undo_redo, NULL, NULL);
    not_from[0] = a;
    set_slider_value(not_vfrom_slider, not_from[0]);
    return 0;
}

/*
================
not_vfrom_slider_callback
================
*/
void not_vfrom_slider_callback(int value)
{
    if (*controller1.ONaction_btn) {
        reset_undo_buffer();
        undoredo_add_item(1, not_from[0], 0, 0, 0, 0, 0, not_vfrom_undo_redo, not_vfrom_undo_redo, NULL, NULL);
    }

    not_from[0] = value;
}

/*
================
not_vto_undo_redo
================
*/
int not_vto_undo_redo(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(1, not_to[0], 0, 0, 0, 0, 0, not_vto_undo_redo, not_vto_undo_redo, NULL, NULL);
    not_to[0] = a;
    set_slider_value(not_vto_slider, not_to[0]);
    return 0;
}

/*
================
not_vto_slider_callback
================
*/
void not_vto_slider_callback(int value)
{
    if (*controller1.ONaction_btn) {
        reset_undo_buffer();
        undoredo_add_item(1, not_to[0], 0, 0, 0, 0, 0, not_vto_undo_redo, not_vto_undo_redo, NULL, NULL);
    }

    not_to[0] = value;
}

/*
================
not_ofrom_undo_redo
================
*/
int not_ofrom_undo_redo(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(1, not_from[1], 0, 0, 0, 0, 0, not_ofrom_undo_redo, not_ofrom_undo_redo, NULL, NULL);
    not_from[1] = a;
    set_slider_value(not_ofrom_slider, not_from[1]);
    return 0;
}

/*
================
not_ofrom_slider_callback
================
*/
void not_ofrom_slider_callback(int value)
{
    if (*controller1.ONaction_btn) {
        reset_undo_buffer();
        undoredo_add_item(1, not_from[1], 0, 0, 0, 0, 0, not_ofrom_undo_redo, not_ofrom_undo_redo, NULL, NULL);
    }

    not_from[1] = value;
}

/*
================
not_oto_undo_redo
================
*/
int not_oto_undo_redo(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(1, not_to[1], 0, 0, 0, 0, 0, not_oto_undo_redo, not_oto_undo_redo, NULL, NULL);
    not_to[1] = a;
    set_slider_value(not_oto_slider, not_to[1]);
    return 0;
}

/*
================
not_oto_slider_callback
================
*/
void not_oto_slider_callback(int value)
{
    if (*controller1.ONaction_btn) {
        reset_undo_buffer();
        undoredo_add_item(1, not_to[1], 0, 0, 0, 0, 0, not_oto_undo_redo, not_oto_undo_redo, NULL, NULL);
    }

    not_to[1] = value;
}

/*
================
not_loop

One frame of the panel: shows the controls of the chosen function, and handles the arrows, the ramp icons and cancel,
which asks whether to apply the changes
================
*/
void not_loop(void)
{
    char s[32];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;

    if (parameters_mode != 3) {
        return;
    }

    if (not_function == 0 && default_note.instrument <= 0) {
        not_function = 1;
    }

    switch (not_function) {
    case 0:
        BF_IconEditIcon(not_icon[NOT_FUNCTION_ICON].iconhandle, ICON_ARPEGGIATOR);
        break;
    case 1:
        BF_IconEditIcon(not_icon[NOT_FUNCTION_ICON].iconhandle, ICON_VOLUME_OVER_TIME);
        break;
    case 2:
        BF_IconEditIcon(not_icon[NOT_FUNCTION_ICON].iconhandle, ICON_SAMPOFF_OVER_TIME);
        break;
    }

    for (i = 5; i < NOT_ICONS; i++) {
        BF_IconEditRGBA(not_icon[i].iconhandle, 0);
    }
    set_slider_visibleyn(not_pattern_slider, 0);
    set_slider_visibleyn(not_timing_slider, 0);
    set_slider_visibleyn(not_vfrom_slider, 0);
    set_slider_visibleyn(not_vto_slider, 0);
    set_slider_visibleyn(not_ofrom_slider, 0);
    set_slider_visibleyn(not_oto_slider, 0);
    if (not_function == 0) {
        not_icon[NOT_FUNCTION_ICON].buttonhandle->tool_tip_index = TT_ARPEGGIATOR;
        set_slider_visibleyn(not_pattern_slider, 1);
        set_slider_visibleyn(not_timing_slider, 1);
        strcpy(s, arpeggiator_data[not_arpeggiator_pattern].text);
        BF_FntPrintCentre(s, 336, 620, 440, 30000, 0x80FFDF28, FONT_SIZE_NORM);
    } else if (not_function == 1) {
        not_icon[NOT_FUNCTION_ICON].buttonhandle->tool_tip_index = TT_VOLUME_OVER_TIME;
        for (i = 5; i < NOT_ICONS; i++) {
            BF_IconEditRGBA(not_icon[i].iconhandle, 0x80FFDF28);
            if (not_icon[i].buttonhandle) {
                Process_Button(not_icon[i].buttonhandle);
            }
        }
        set_slider_visibleyn(not_vfrom_slider, 1);
        set_slider_visibleyn(not_vto_slider, 1);
        if (not_ramp[not_function - 1] == 0) {
            BF_IconEditIcon(not_icon[NOT_RAMP1].iconhandle, ICON_BPMRAMP0_ON);
        } else {
            BF_IconEditIcon(not_icon[NOT_RAMP1].iconhandle, ICON_BPMRAMP0_OFF);
        }
        if (not_ramp[not_function - 1] == 1) {
            BF_IconEditIcon(not_icon[NOT_RAMP2].iconhandle, ICON_BPMRAMP1_ON);
        } else {
            BF_IconEditIcon(not_icon[NOT_RAMP2].iconhandle, ICON_BPMRAMP1_OFF);
        }
        if (not_ramp[not_function - 1] == 2) {
            BF_IconEditIcon(not_icon[NOT_RAMP3].iconhandle, ICON_BPMRAMP2_ON);
        } else {
            BF_IconEditIcon(not_icon[NOT_RAMP3].iconhandle, ICON_BPMRAMP2_OFF);
        }
    } else {
        not_icon[NOT_FUNCTION_ICON].buttonhandle->tool_tip_index = TT_OFFSET_OVER_TIME;
        for (i = 5; i < NOT_ICONS; i++) {
            BF_IconEditRGBA(not_icon[i].iconhandle, 0x80FFDF28);
            if (not_icon[i].buttonhandle) {
                Process_Button(not_icon[i].buttonhandle);
            }
        }
        set_slider_visibleyn(not_ofrom_slider, 1);
        set_slider_visibleyn(not_oto_slider, 1);
        if (not_ramp[not_function - 1] == 0) {
            BF_IconEditIcon(not_icon[NOT_RAMP1].iconhandle, ICON_BPMRAMP0_ON);
        } else {
            BF_IconEditIcon(not_icon[NOT_RAMP1].iconhandle, ICON_BPMRAMP0_OFF);
        }
        if (not_ramp[not_function - 1] == 1) {
            BF_IconEditIcon(not_icon[NOT_RAMP2].iconhandle, ICON_BPMRAMP1_ON);
        } else {
            BF_IconEditIcon(not_icon[NOT_RAMP2].iconhandle, ICON_BPMRAMP1_OFF);
        }
        if (not_ramp[not_function - 1] == 2) {
            BF_IconEditIcon(not_icon[NOT_RAMP3].iconhandle, ICON_BPMRAMP2_ON);
        } else {
            BF_IconEditIcon(not_icon[NOT_RAMP3].iconhandle, ICON_BPMRAMP2_OFF);
        }
    }
    if (message_active) {
        return;
    }

    for (i = 0; i < 5; i++) {
        if (not_icon[i].buttonhandle) {
            Process_Button(not_icon[i].buttonhandle);
        }
    }

    if (over_not_icon(NOT_FUNCTION_LEFT, 1) && slider_button_delay()) {
        comms_play_vag(1);
        not_function--;
        if (not_function < 0) {
            not_function = 2;
        }
        reset_undo_buffer();
    }
    if (over_not_icon(NOT_FUNCTION_RIGHT, 1) && slider_button_delay()) {
        comms_play_vag(1);
        not_function++;
        if (not_function >= 3) {
            not_function = 0;
        }
        reset_undo_buffer();
    }

    if (not_function == 1) {
        if (over_not_icon(NOT_RAMP1, 1) && *controller1.OFFaction_btn) {
            not_ramp[not_function - 1] = 0;
            comms_play_vag(1);
        }
        if (over_not_icon(NOT_RAMP2, 1) && *controller1.OFFaction_btn) {
            not_ramp[not_function - 1] = 1;
            comms_play_vag(1);
        }
        if (over_not_icon(NOT_RAMP3, 1) && *controller1.OFFaction_btn) {
            not_ramp[not_function - 1] = 2;
            comms_play_vag(1);
        }
    } else if (not_function == 2) {
        if (over_not_icon(NOT_RAMP1, 1) && *controller1.OFFaction_btn) {
            not_ramp[not_function - 1] = 0;
            comms_play_vag(1);
        }
        if (over_not_icon(NOT_RAMP2, 1) && *controller1.OFFaction_btn) {
            not_ramp[not_function - 1] = 1;
            comms_play_vag(1);
        }
        if (over_not_icon(NOT_RAMP3, 1) && *controller1.OFFaction_btn) {
            not_ramp[not_function - 1] = 2;
            comms_play_vag(1);
        }
    }

    if (*controller1.OFFcancel_btn) {
        *controller1.OFFcancel_btn = 0;
        Kill_Messages();
        Create_Message2(1, APPLY_CHANGES, 1, 1, 1, not_apply_changes, not_close);
    } else {
        // nothing under this test in the release
    }
}

/*
================
not_set_icon
================
*/
void not_set_icon(int icon_nr, int x, int y, int z, int r, int g, int b, int a, int icon_id, int tool_tip)
{
    not_icon[icon_nr].x = x;
    not_icon[icon_nr].y = y;
    not_icon[icon_nr].z = z;
    not_icon[icon_nr].r = r;
    not_icon[icon_nr].g = g;
    not_icon[icon_nr].b = b;
    BF_IconGetSize(icon_id, &not_icon[icon_nr].w, &not_icon[icon_nr].h);
    not_icon[icon_nr].a = a;
    not_icon[icon_nr].icon_id = icon_id;
    not_icon[icon_nr].tool_tip = tool_tip;
}

/*
================
not_init

Opens the panel for the selection. Its corners are given as keys and rows
================
*/
void not_init(int fromkey, int fromrow, int tokey, int torow)
{
    int i;
    int flip;

    if (parameters_mode == 3) {
        return;
    }

    not_from_key = fromkey;
    not_from_row = fromrow;
    not_to_key = tokey;
    not_to_row = torow;

    not_set_icon(NOT_FUNCTION_LEFT, 217, 427, 30000, 40, 223, 255, 128, ICON_FX_SLIDER_LEFT, OVER_TIME_TIP_001);
    not_set_icon(NOT_FUNCTION_RIGHT, 281, 427, 30000, 40, 223, 255, 128, ICON_FX_SLIDER_RIGHT, OVER_TIME_TIP_002);
    not_set_icon(NOT_FUNCTION_ICON, 233, 421, 30000, 40, 223, 255, 128, ICON_ARPEGGIATOR, NO_MESSAGE);
    not_set_icon(NOT_FUNCTION_TOP, 224, 410, 30000, 40, 223, 255, 128, ICON_NOTEP_BRACKET, NO_MESSAGE);
    not_set_icon(NOT_FUNCTION_BOTTOM, 224, 448, 30000, 40, 223, 255, 128, ICON_NOTEP_BRACKET, NO_MESSAGE);
    not_set_icon(NOT_RAMP1, 336, 428, 30000, 40, 223, 255, 128, ICON_BPMRAMP0_OFF, OVER_TIME_TIP_015);
    not_set_icon(NOT_RAMP2, 388, 428, 30000, 40, 223, 255, 128, ICON_BPMRAMP1_OFF, OVER_TIME_TIP_016);
    not_set_icon(NOT_RAMP3, 440, 428, 30000, 40, 223, 255, 128, ICON_BPMRAMP2_OFF, OVER_TIME_TIP_017);

    for (i = 0; i < NOT_ICONS; i++) {
        flip = 0;
        if (i == 4) {
            flip = 3;
        }
        not_icon[i].iconhandle = BF_IconPrint(not_icon[i].icon_id, not_icon[i].x, not_icon[i].y, not_icon[i].z,
                not_icon[i].r | (not_icon[i].g << 8) | (not_icon[i].b << 16) | (not_icon[i].a << 24), flip);
        not_icon[i].buttonhandle = Create_Button(not_icon[i].x, not_icon[i].y, not_icon[i].w, not_icon[i].h, NULL, NULL,
                NULL, NULL, 1, NULL, not_icon[i].tool_tip);
    }

    not_pattern_slider = create_slider(336, 423, 456, 423, 30000, 0, 1, 15, 1, not_pattern_slider_callback,
            ICON_FX_SLIDER_LEFT, OVER_TIME_TIP_003, ICON_FX_SLIDER_RIGHT, OVER_TIME_TIP_004, ICON_FX_SLIDER_BLOB,
            OVER_TIME_TIP_005, 1);
    not_timing_slider = create_slider(483, 423, 603, 423, 30000, 0, 1, 16, 1, not_timing_slider_callback,
            ICON_FX_SLIDER_LEFT, OVER_TIME_TIP_006, ICON_FX_SLIDER_RIGHT, OVER_TIME_TIP_007, ICON_FX_SLIDER_BLOB,
            OVER_TIME_TIP_008, 1);
    not_vfrom_slider = create_slider(491, 423, 603, 423, 30000, 0, 0, 100, 100, not_vfrom_slider_callback,
            ICON_FX_SLIDER_LEFT, OVER_TIME_TIP_009, ICON_FX_SLIDER_RIGHT, OVER_TIME_TIP_010, ICON_FX_SLIDER_BLOB,
            OVER_TIME_TIP_011, 3);
    not_vto_slider = create_slider(491, 444, 603, 444, 30000, 0, 0, 100, 100, not_vto_slider_callback,
            ICON_FX_SLIDER_LEFT, OVER_TIME_TIP_012, ICON_FX_SLIDER_RIGHT, OVER_TIME_TIP_013, ICON_FX_SLIDER_BLOB,
            OVER_TIME_TIP_014, 3);
    not_ofrom_slider = create_slider(491, 423, 603, 423, 30000, 0, 0, 100, 0, not_ofrom_slider_callback,
            ICON_FX_SLIDER_LEFT, OVER_TIME_TIP_018, ICON_FX_SLIDER_RIGHT, OVER_TIME_TIP_019, ICON_FX_SLIDER_BLOB,
            OVER_TIME_TIP_020, 3);
    not_oto_slider = create_slider(491, 444, 603, 444, 30000, 0, 0, 100, 0, not_oto_slider_callback,
            ICON_FX_SLIDER_LEFT, OVER_TIME_TIP_021, ICON_FX_SLIDER_RIGHT, OVER_TIME_TIP_022, ICON_FX_SLIDER_BLOB,
            OVER_TIME_TIP_023, 3);

    not_arpeggiator_pattern = 0;
    not_arpeggiator_timing = 0;

    not_from[0] = 100;
    not_to[0] = 100;
    not_ramp[0] = 0;

    not_from[1] = 0;
    not_to[1] = 0;
    not_ramp[1] = 0;

    set_pointer_bounds_to_default();

    pointer_auto_move_set(not_icon[NOT_FUNCTION_ICON].w / 2 + not_icon[NOT_FUNCTION_ICON].x,
            not_icon[NOT_FUNCTION_ICON].h / 2 + not_icon[NOT_FUNCTION_ICON].y);

    reset_undo_buffer();

    not_old_parameters_mode = parameters_mode;
    parameters_mode = 3;
}
