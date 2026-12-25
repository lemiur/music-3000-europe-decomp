// autochord.c -- the auto chord of the note parameters: adds the other tones of a chord to a note of the riff

#include "common.h"

enum {
    AUTO_CHORD_MODE_ICON,
    AUTO_CHORD_TOP,
    AUTO_CHORD_BOTTOM,
    AUTO_CHORD_ICONS
};

int auto_chord_note_nr = 0;
int auto_chord_slider = -1;
AUTO_CHORD_DATA auto_chord_data[15] = {
    { "Major", { 4, 7 } },
    { "Minor", { 3, 7 } },
    { "Seventh", { 4, 7, 10 } },
    { "Minor Seventh", { 3, 7, 10 } },
    { "Major Seventh", { 4, 7, 11 } },
    { "Sixth", { 4, 9 } },
    { "Minor Sixth", { 3, 9 } },
    { "Augmented", { 4, 8 } },
    { "Diminished", { 3, 6, 9 } },
    { "Suspended", { 5, 7 } },
    { "Suspended Second", { 2, 7 } },
    { "Minor Seventh Flattened Fifth", { 3, 6, 14 } },
    { "Ninth", { 4, 7, 10, 14 } },
    { "Minor Ninth", { 3, 7, 10, 14 } },
    { "Eleventh", { 4, 7, 10, 14, 17 } }
};
int auto_chord_key;
int auto_chord_row;
int auto_chord_nr;
int auto_chord_old_parameters_mode;
AUTO_CHORD_ICON auto_chord_icon[AUTO_CHORD_ICONS];

/*
================
auto_chord_slider_undo_redo

Undo and redo of the slider that picks the chord: sets chord a, and keeps the present one for the way back
================
*/
int auto_chord_slider_undo_redo(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(1, auto_chord_nr, 0, 0, 0, 0, 0, auto_chord_slider_undo_redo,
            auto_chord_slider_undo_redo, NULL, NULL);
    auto_chord_nr = a;
    set_slider_value(auto_chord_slider, auto_chord_nr + 1);
    return 0;
}

/*
================
auto_chord_slider_callback

The slider was moved: takes its chord. When the drag begins, the old one goes to the undo buffer
================
*/
void auto_chord_slider_callback(int value)
{
    if (*controller1.ONaction_btn) {
        reset_undo_buffer();
        undoredo_add_item(1, auto_chord_nr, 0, 0, 0, 0, 0, auto_chord_slider_undo_redo,
                auto_chord_slider_undo_redo, NULL, NULL);
    }

    auto_chord_nr = value - 1;
}

/*
================
over_auto_chord_icon

Is the pointer over the icon? On request the icon also attracts it
================
*/
int over_auto_chord_icon(int icon, int apply_gravity)
{
    int px;
    int py;

    px = pointer.x >> 4;
    py = pointer.y >> 4;
    if (px >= auto_chord_icon[icon].x && px <= auto_chord_icon[icon].x + auto_chord_icon[icon].w
            && py >= auto_chord_icon[icon].y && py <= auto_chord_icon[icon].y + auto_chord_icon[icon].h) {
        if (apply_gravity) {
            check_gravity_point_manual(auto_chord_icon[icon].x << 4, auto_chord_icon[icon].y << 4,
                    auto_chord_icon[icon].w << 4, auto_chord_icon[icon].h << 4);
        }
        return 1;
    }
    return 0;
}

/*
================
auto_chord_close

Removes the icons and the slider and returns to the mode of the note parameters before
================
*/
void auto_chord_close(void)
{
    int i;

    if (parameters_mode != 2) {
        return;
    }

    for (i = 0; i < AUTO_CHORD_ICONS; i++) {
        BF_IconUnPrint(&auto_chord_icon[i].iconhandle);
        Destroy_Button(auto_chord_icon[i].buttonhandle);
        auto_chord_icon[i].buttonhandle = NULL;
    }

    destroy_slider(&auto_chord_slider);

    auto_chord_note_nr = 0;

    pointer_auto_move_back();

    reset_undo_buffer();

    parameters_mode = auto_chord_old_parameters_mode;
}

/*
================
auto_chord_apply_changes

Adds the chord's tones to the riff, as copies of the note. A tone whose place is taken or too short is left out
================
*/
void auto_chord_apply_changes(void)
{
    int i;
    int note_nr;
    int len;
    int max_len;
    int key;
    int row;
    NOTE note;

    for (i = 0; i < 5; i++) {
        if (auto_chord_data[auto_chord_nr].positions[i] == '\0') {
            continue;
        }

        key = auto_chord_key + auto_chord_data[auto_chord_nr].positions[i];
        row = auto_chord_row;
        len = note_ptr[auto_chord_note_nr]->length;

        note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, key, 1);
        if (note_nr != -1) {
            continue;
        }

        max_len = get_max_note_length(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, key);
        if (max_len < len) {
            continue;
        }

        memset(&note, 0, sizeof(note));
        note.instrument = note_ptr[auto_chord_note_nr]->instrument;
        note.key_nr = key;
        note.length = len;
        note.volume = note_ptr[auto_chord_note_nr]->volume;
        note.pitch_bend = note_ptr[auto_chord_note_nr]->pitch_bend;
        note.mute = note_ptr[auto_chord_note_nr]->mute;
        note_nr = NewNote(&note);
        if (note_nr == -1) {
            continue;
        }

        if (add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row, note_nr) == -1) {
            continue;
        }

        riff_editor_made_changes = 1;

        use_instrument(note.instrument);
        UseNote(note_nr);
        create_fast_index();
    }

    update_grid(riff_grid);

    auto_chord_close();
}

/*
================
auto_chord_loop

One frame of the auto chord: shows the chord's name. The cancel button asks whether to apply it
================
*/
void auto_chord_loop(void)
{
    char s[64];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (parameters_mode != 2) {
        return;
    }

    strcpy(s, auto_chord_data[auto_chord_nr].text);
    BF_FntPrintCentre(s, 336, 620, 440, 20000, 0x80FFDF28, FONT_SIZE_NORM);

    if (message_active) {
        return;
    }

    Process_Button(auto_chord_icon[AUTO_CHORD_MODE_ICON].buttonhandle);

    if (*controller1.OFFcancel_btn) {
        *controller1.OFFcancel_btn = 0;
        Kill_Messages();
        Create_Message2(1, APPLY_CHANGES, 1, 1, 1, auto_chord_apply_changes, auto_chord_close);
    } else {
        // nothing under this test in the release
    }
}

/*
================
auto_chord_set_icon

Sets up one icon; the size comes from the icon itself
================
*/
void auto_chord_set_icon(int icon_nr, int x, int y, int z, int r, int g, int b, int a, int icon_id, int tool_tip)
{
    auto_chord_icon[icon_nr].x = x;
    auto_chord_icon[icon_nr].y = y;
    auto_chord_icon[icon_nr].z = z;
    auto_chord_icon[icon_nr].r = r;
    auto_chord_icon[icon_nr].g = g;
    auto_chord_icon[icon_nr].b = b;
    BF_IconGetSize(icon_id, &auto_chord_icon[icon_nr].w, &auto_chord_icon[icon_nr].h);
    auto_chord_icon[icon_nr].a = a;
    auto_chord_icon[icon_nr].icon_id = icon_id;
    auto_chord_icon[icon_nr].tool_tip = tool_tip;
}

/*
================
auto_chord_init

Opens the auto chord for a note of the riff
================
*/
void auto_chord_init(int note_nr, int key, int row)
{
    int i;
    int flip;

    if (parameters_mode == 2) {
        return;
    }

    if (note_nr <= 0) {
        return;
    }

    auto_chord_note_nr = note_nr;
    auto_chord_key = key;
    auto_chord_row = row;

    auto_chord_set_icon(AUTO_CHORD_MODE_ICON, 233, 421, 20000, 40, 223, 255, 128, ICON_AUTOCHORD_BIG, TT_AUTO_CHORD);
    auto_chord_set_icon(AUTO_CHORD_TOP, 224, 410, 20000, 40, 223, 255, 128, ICON_NOTEP_BRACKET, NO_MESSAGE);
    auto_chord_set_icon(AUTO_CHORD_BOTTOM, 224, 448, 20000, 40, 223, 255, 128, ICON_NOTEP_BRACKET, NO_MESSAGE);

    for (i = 0; i < AUTO_CHORD_ICONS; i++) {
        flip = 0;
        if (i == 2) {
            flip = 3;
        }
        auto_chord_icon[i].iconhandle = BF_IconPrint(auto_chord_icon[i].icon_id, auto_chord_icon[i].x,
                auto_chord_icon[i].y, auto_chord_icon[i].z,
                auto_chord_icon[i].r | (auto_chord_icon[i].g << 8) | (auto_chord_icon[i].b << 16)
                | (auto_chord_icon[i].a << 24), flip);
        auto_chord_icon[i].buttonhandle = Create_Button(auto_chord_icon[i].x, auto_chord_icon[i].y,
                auto_chord_icon[i].w, auto_chord_icon[i].h, NULL, NULL, NULL, NULL, 1, NULL,
                auto_chord_icon[i].tool_tip);
    }

    auto_chord_slider = create_slider(336, 423, 603, 423, 20000, 0, 1, 15, 1, auto_chord_slider_callback,
            ICON_FX_SLIDER_LEFT, AUTO_CHORD_TIP_001, ICON_FX_SLIDER_RIGHT, AUTO_CHORD_TIP_002, ICON_FX_SLIDER_BLOB,
            AUTO_CHORD_TIP_003, 1);
    auto_chord_nr = 0;

    pointer_auto_move_set(auto_chord_icon[AUTO_CHORD_MODE_ICON].w / 2 + auto_chord_icon[AUTO_CHORD_MODE_ICON].x,
            auto_chord_icon[AUTO_CHORD_MODE_ICON].h / 2 + auto_chord_icon[AUTO_CHORD_MODE_ICON].y);

    reset_undo_buffer();

    auto_chord_old_parameters_mode = parameters_mode;
    parameters_mode = 2;
}
