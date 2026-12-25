// vid_effect.c -- the editor for video effects: a riff with four layers of moving shapes, each with ten options,
// colours and a curve for its brightness, and an effect for the whole picture vfx_param holds everything as the sliders
// show it. vfx_update_riff() writes it to the riff, so that the preview shows each change at once. Options: 0 to 2 red,
// green and blue, 3 position, 4 and 5 size and repeats of the texture, 6 size, 7 turning, 8 transparency, 9 the layer's
// effect.

#include "common.h"

enum {
    VFX_TRACK1, VFX_TRACK2, VFX_TRACK3, VFX_TRACK4, VFX_LEN1, VFX_LEN2, VFX_LEN3, VFX_LEN4, VFX_LEN5, VFX_LEN6,
    VFX_LEN7, VFX_LEN8, VFX_LEN9, VFX_LEN10, VFX_LEN11, VFX_LEN12, VFX_LEN13, VFX_LEN14, VFX_LEN15, VFX_LEN16,
    VFX_BLOB1, VFX_BLOB2, VFX_BLOB3, VFX_BLOB4, VFX_BLOB5, VFX_BLOB6, VFX_BLOB7, VFX_BLOB8, VFX_BLOB9,
    VFX_LAYER_FX_BLOB, VFX_HIDE_ICON1, VFX_HIDE_ICON2, VFX_HIDE_ICON3, VFX_HIDE_ICON4, VFX_HIDE_ICON5, VFX_HIDE_ICON6,
    VFX_HIDE_ICON7, VFX_HIDE_ICON8, VFX_HIDE_ICON9, VFX_LAYER_FX_HIDE_ICON, VFX_ICON1A, VFX_ICON2A, VFX_ICON3A,
    VFX_ICON1, VFX_ICON2, VFX_ICON3, VFX_ICON4, VFX_ICON5, VFX_ICON6, VFX_ICON7, VFX_ICON8, VFX_ICON9,
    VFX_LAYER_FX_ICON, VFX_SCROLLR_LEFT, VFX_SCROLLR_RIGHT, VFX_SCROLLG_LEFT, VFX_SCROLLG_RIGHT, VFX_SCROLLB_LEFT,
    VFX_SCROLLB_RIGHT, VFX_GRID_1, VFX_GRID_2, VFX_GRID_3, VFX_POINT_1, VFX_POINT_2, VFX_POINT_3, VFX_POINT_4,
    VFX_RAMP1_UP, VFX_RAMP1_TOP, VFX_RAMP1_BOTTOM, VFX_RAMP1_DOWN, VFX_RAMP2_UP, VFX_RAMP2_TOP, VFX_RAMP2_BOTTOM,
    VFX_RAMP2_DOWN, VFX_LAYER_1, VFX_LAYER_2, VFX_LAYER_3, VFX_LAYER_4, VFX_LAYER_E, VFX_MASTERFX_NONE,
    VFX_MASTERFX_FEEDBACK, VFX_MASTERFX_KALEIDOSCOPE, VFX_ASPECT_LEFT, VFX_ASPECT_RIGHT, VFX_ICONS
};

int user_clip_count = 0;
int VFX_TZ = 1950;
int VFX_BZ = 2850;
int option_slider_1 = -1;
int option_slider_2 = -1;
int master_slider_1 = -1;
int master_slider_2 = -1;
int vfx_layer_fx_flag;
VID_PROC_EFFECTS_RIFF *effects_ptr[999];
VFX_PARAM vfx_param;
VFX_PARAM vfx_param_undo_redo;
VFX_PARAM vfx_param_original;
int vfx_param_undo_redo_value[8];
int vfx_mode;
int vfx_option;
int vfx_edit_track;
int vfx_update_point;
int vfx_update_point_x;
int vfx_update_point_y;
int vfx_fade_selected;
int vfx_mute_track[5];
int vfx_riff_nr;
int vfx_offset;
int vfx_offset2;
int vfx_last_offset2;
int vfx_max_length;
int vfx_orig_flag;
int vfx_orig_video_paste_riff;
VIDEO_RIFF vfx_orig_riff;
VID_PROC_EFFECTS_RIFF vfx_orig_effects;
VID_DRAW_EFFECTS vfx_draw_effects[4];
SPRITE_LIST *vfx_blank_sprite;
SPRITE_LIST *vfx_sprites;
SPRITE_LIST *vfx_layer_sprites;
int vfx_layer_sprites_y[8];
TRI_LIST *vfx_triangles;
int vfx_top_yoffset;
int vfx_bot_yoffset;
BUTTON *vfx_full_screen_button;
VFX_ICON vfx_icon[VFX_ICONS];

/*
================
get_blob_button

The tutorial points at these buttons
================
*/
BUTTON *get_blob_button(int x)
{
    return vfx_icon[VFX_BLOB1 + x].buttonhandle;
}

/*
================
get_track1_button
================
*/
BUTTON *get_track1_button(void)
{
    return vfx_icon[VFX_TRACK1].buttonhandle;
}

/*
================
get_track2_button
================
*/
BUTTON *get_track2_button(void)
{
    return vfx_icon[VFX_TRACK2].buttonhandle;
}

/*
================
get_track3_button
================
*/
BUTTON *get_track3_button(void)
{
    return vfx_icon[VFX_TRACK3].buttonhandle;
}

/*
================
get_track4_button
================
*/
BUTTON *get_track4_button(void)
{
    return vfx_icon[VFX_TRACK4].buttonhandle;
}

/*
================
get_scrollr_left_button
================
*/
BUTTON *get_scrollr_left_button(void)
{
    return vfx_icon[VFX_SCROLLR_LEFT].buttonhandle;
}

/*
================
get_scrollr_right_button
================
*/
BUTTON *get_scrollr_right_button(void)
{
    return vfx_icon[VFX_SCROLLR_RIGHT].buttonhandle;
}

/*
================
get_scrollg_left_button
================
*/
BUTTON *get_scrollg_left_button(void)
{
    return vfx_icon[VFX_SCROLLG_LEFT].buttonhandle;
}

/*
================
get_scrollg_right_button
================
*/
BUTTON *get_scrollg_right_button(void)
{
    return vfx_icon[VFX_SCROLLG_RIGHT].buttonhandle;
}

/*
================
get_scrollb_left_button
================
*/
BUTTON *get_scrollb_left_button(void)
{
    return vfx_icon[VFX_SCROLLB_LEFT].buttonhandle;
}

/*
================
get_scrollb_right_button
================
*/
BUTTON *get_scrollb_right_button(void)
{
    return vfx_icon[VFX_SCROLLB_RIGHT].buttonhandle;
}

/*
================
get_len2_button
================
*/
BUTTON *get_len2_button(void)
{
    return vfx_icon[VFX_LEN2].buttonhandle;
}

/*
================
get_len4_button
================
*/
BUTTON *get_len4_button(void)
{
    return vfx_icon[VFX_LEN4].buttonhandle;
}

/*
================
get_layer_fx_icon_button
================
*/
BUTTON *get_layer_fx_icon_button(void)
{
    return vfx_icon[VFX_LAYER_FX_ICON].buttonhandle;
}

/*
================
get_ramp1_top_button
================
*/
BUTTON *get_ramp1_top_button(void)
{
    return vfx_icon[VFX_RAMP1_TOP].buttonhandle;
}

/*
================
get_point_1_button
================
*/
BUTTON *get_point_1_button(void)
{
    return vfx_icon[VFX_POINT_1].buttonhandle;
}

/*
================
get_point_2_button
================
*/
BUTTON *get_point_2_button(void)
{
    return vfx_icon[VFX_POINT_2].buttonhandle;
}

/*
================
get_point_3_button
================
*/
BUTTON *get_point_3_button(void)
{
    return vfx_icon[VFX_POINT_3].buttonhandle;
}

/*
================
get_point_4_button
================
*/
BUTTON *get_point_4_button(void)
{
    return vfx_icon[VFX_POINT_4].buttonhandle;
}

/*
================
get_masterfx_kaleidoscope_button
================
*/
BUTTON *get_masterfx_kaleidoscope_button(void)
{
    return vfx_icon[VFX_MASTERFX_KALEIDOSCOPE].buttonhandle;
}

/*
================
get_videoslider_red
================
*/
int get_videoslider_red(void)
{
    return vfx_param.vfx_fade_rgb[0][0].r;
}

/*
================
get_option_slider_1
================
*/
int get_option_slider_1(void)
{
    return option_slider_1;
}

/*
================
get_option_slider_2
================
*/
int get_option_slider_2(void)
{
    return option_slider_2;
}

/*
================
get_master_slider_1
================
*/
int get_master_slider_1(void)
{
    return master_slider_1;
}

/*
================
get_master_slider_2
================
*/
int get_master_slider_2(void)
{
    return master_slider_2;
}

VFX_OPTION_CONSTRAINT vfx_option_constraint[] = {
    { 1, 0, 255, 1.0f, 128, 0, 1, 1.0f, 0 },
    { 1, 0, 255, 1.0f, 128, 0, 1, 1.0f, 0 },
    { 1, 0, 255, 1.0f, 128, 0, 1, 1.0f, 0 },
    { 2, -640, 640, 1.0f, 0, -480, 480, 1.0f, 0 },
    { 2, 0, 320, 1.0f, 320, 0, 240, 1.0f, 240 },
    { 2, 1, 10, 1.0f, 1, 1, 10, 1.0f, 1 },
    { 2, 16, 2560, 1.0f, 640, 16, 1920, 1.0f, 480 },
    { 1, -360, 360, 1.0f, 0, 0, 1, 1.0f, 0 },
    { 1, 0, 255, 1.0f, 128, 0, 1, 1.0f, 0 },
    { 0, 0, 1, 1.0f, 0, 0, 1, 1.0f, 0 },
    { 1, 0, 100, 0.01f, 0, 0, 1, 1.0f, 0 },
    { 2, 0, 100, 0.01f, 0, 0, 100, -0.01f, 0 },
    { 1, 0, 100, 0.03f, 0, 0, 1, 1.0f, 0 },
    { 2, 0, 100, 0.06f, 0, 0, 100, 0.06f, 0 },
    { 2, 0, 100, 0.01f, 0, 0, 100, 3.59f, 0 },
    { 2, 0, 100, 0.01f, 0, 0, 100, 0.01f, 0 },
    { 2, 0, 100, 0.08f, 0, 0, 100, 0.08f, 0 }
};

/*
================
vfx_init_proc_ptr
================
*/
void vfx_init_proc_ptr(void)
{
    memset(effects_ptr, 0, sizeof(effects_ptr));
}

/*
================
vfx_get_proc_index
================
*/
int vfx_get_proc_index(void)
{
    int i;

    for (i = 1; i < 999; i++) {
        if (!effects_ptr[i]) {
            return i;
        }
    }
    return 0;
}

/*
================
vfx_new_proc_effect
================
*/
int vfx_new_proc_effect(void)
{
    int i;

    i = vfx_get_proc_index();
    if (i != -1) {    // BUG: vfx_get_proc_index() returns 0 when nothing is free
        effects_ptr[i] = NMF_alloc(sizeof(VID_PROC_EFFECTS_RIFF), 2, &effects_ptr[i]);
        return i;
    }
    return i;
}

/*
================
vfx_proc_index_used
================
*/
int vfx_proc_index_used(int fx_nr)
{
    int i;

    for (i = 0; i < 1024; i++) {
        if (vid_riff_ptr[i]) {
            if (vid_riff_ptr[i]->effects_nr == fx_nr) {
                return 1;
            }
        }
    }

    return 0;
}

/*
================
vfx_proc_index_free
================
*/
void vfx_proc_index_free(int fx_nr)
{
    if (effects_ptr[fx_nr]) {
        NMF_free(effects_ptr[fx_nr]);
        effects_ptr[fx_nr] = NULL;
    }
}

/*
================
vfx_toggle_full_screen
================
*/
void vfx_toggle_full_screen(void)
{
    if (vfx_mode == 0) {
        vfx_mode = 1;
        pointer_removed = 1;
        pointer_disabled = 1;
        display_full_screen_icon();
    } else {
        remove_full_screen_icon();
        vfx_mode = 0;
        pointer_removed = 0;
        pointer_disabled = 0;
    }
}

/*
================
slider2target

The riff has a value for each direction, the editor one option for both
================
*/
int slider2target(int slider)
{
    switch (slider) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 5;
    case 5:
        return 7;
    case 6:
        return 9;
    case 7:
        return 11;
    case 8:
        return 12;
    case 9:
        return 13;
    }
    scePrintf("### slider2target: should never be here!\n");
    while (1) {
    }
    return 0;
}

/*
================
target2slider
================
*/
int target2slider(int target)
{
    switch (target) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 3;
    case 5:
        return 4;
    case 6:
        return 4;
    case 7:
        return 5;
    case 8:
        return 5;
    case 9:
        return 6;
    case 10:
        return 6;
    case 11:
        return 7;
    case 12:
        return 8;
    case 13:
        return 9;
    case 14:
        return 9;
    }
    scePrintf("### target2slider: should never be here!\n");
    while (1) {
    }
    return 0;
}

/*
================
vfx_constraint

A number from the table of the options: 0 how many sliders there are, then for both sliders the smallest and largest
value, the scale and the default. Each effect of a layer has its own line
================
*/
float vfx_constraint(int constraint, int edit_track, int option)
{
    int i;

    i = option;
    if (option == 9) {
        i += vfx_param.vfx_layer_fx[edit_track];
    }
    switch (constraint) {
    case 0:
        return vfx_option_constraint[i].params;
    case 1:
        return vfx_option_constraint[i].from1;
    case 2:
        return vfx_option_constraint[i].to1;
    case 3:
        return vfx_option_constraint[i].scale1;
    case 4:
        return vfx_option_constraint[i].default1;
    case 5:
        return vfx_option_constraint[i].from2;
    case 6:
        return vfx_option_constraint[i].to2;
    case 7:
        return vfx_option_constraint[i].scale2;
    case 8:
        return vfx_option_constraint[i].default2;
    }
    scePrintf("### vfx_constraint: should never be here!\n");
    while (1) {
    }
    return 0.0f;
}

/*
================
vfx_update_riff
================
*/
void vfx_update_riff(void)
{
    int i;
    int j;
    int end_frame;
    float v1;
    float v2;
    float v3;
    float beats_per_bar;
    float bar_time;

    delete_video_riff_from_track(vfx_offset, 4);
    vid_riff_ptr[vfx_riff_nr]->length = vfx_param.vfx_length;
    strcpy(vid_riff_ptr[vfx_riff_nr]->riff_name, vfx_param.vfx_name);
    paste_video_riff_in_track(vfx_riff_nr, vfx_offset, 4);

    for (i = 0; i < 4; i++) {
        effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->precidence[i] = vfx_param.vfx_order[i];
    }
    for (i = 0; i < 4; i++) {
        effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].layer_fx_number = vfx_param.vfx_layer_fx[i];

        for (j = 0; j < 10; j++) {
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].slider_values[j].slider1 =
                    vfx_param.vfx_option_value[i][j][0] * vfx_constraint(3, i, j);
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].slider_values[j].slider2 =
                    vfx_param.vfx_option_value[i][j][1] * vfx_constraint(7, i, j);
        }

        for (j = 0; j < 15; j++) {
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].target_variable[j].expression_type =
                    vfx_param.vfx_option_expression[i][target2slider(j)];
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].target_variable[j].function_nr =
                    vfx_param.vfx_option_function[i][target2slider(j)];
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].target_variable[j].freq_add =
                    vfx_param.vfx_option_incr[i][target2slider(j)];
        }

        for (j = 0; j < 3; j++) {
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_colours[j].r =
                    vfx_param.vfx_fade_rgb[i][j].r;
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_colours[j].g =
                    vfx_param.vfx_fade_rgb[i][j].g;
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_colours[j].b =
                    vfx_param.vfx_fade_rgb[i][j].b;
        }

        for (j = 0; j < 4; j++) {
            v1 = vfx_param.vfx_fade_xy[i][j].x - 431;
            v2 = 168.0f;
            v3 = v1 / v2 * 1000.0f;
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_envelope.points[j].offset = (int) v3;

            v1 = 276 - vfx_param.vfx_fade_xy[i][j].y;
            v2 = 36.0f;
            v3 = v1 / v2 * 128.0f;
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_envelope.points[j].value = (int) v3;
        }
    }

    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx.fx_nr = vfx_param.vfx_master_fx;
    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx.param_1 = vfx_param.vfx_master_value[0];
    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx.param_2 = vfx_param.vfx_master_value[1];
    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx.screen_ratio = vfx_param.vfx_aspect;

    beats_per_bar = (float) PS_get_notes_per_bar() / PS_notes_per_beat;
    bar_time = beats_per_bar / (PS_get_current_bpm() / 60.0f) * 50.0f;
    end_frame = (int) bar_time * vfx_param.vfx_length;
    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->end_frame = end_frame;
}

/*
================
vfx_update_edit_track
================
*/
void vfx_update_edit_track(void)
{
    int i;
    int icon;

    for (i = 0; i < 4; i++) {
        if (vfx_param.vfx_order[i] == 0) {
            icon = ICON_FX_LAYER1_OFF;
            if (vfx_edit_track == vfx_param.vfx_order[i]) {
                icon = ICON_FX_LAYER1_ON;
            }
        } else if (vfx_param.vfx_order[i] == 1) {
            icon = ICON_FX_LAYER2_OFF;
            if (vfx_edit_track == vfx_param.vfx_order[i]) {
                icon = ICON_FX_LAYER2_ON;
            }
        } else if (vfx_param.vfx_order[i] == 2) {
            icon = ICON_FX_LAYER3_OFF;
            if (vfx_edit_track == vfx_param.vfx_order[i]) {
                icon = ICON_FX_LAYER3_ON;
            }
        } else if (vfx_param.vfx_order[i] == 3) {
            icon = ICON_FX_LAYER4_OFF;
            if (vfx_edit_track == vfx_param.vfx_order[i]) {
                icon = ICON_FX_LAYER4_ON;
            }
        }
        BF_IconEditIcon(vfx_icon[i].iconhandle, icon);
    }
    vfx_update_option();
    vfx_update_points();
}

/*
================
vfx_update_length

The column of 16 blocks: the riff's length, how long it can become, and the bar that is playing
================
*/
void vfx_update_length(void)
{
    int i;
    int icon;
    int a;
    int rgb;

    if (vfx_offset2 >= vfx_param.vfx_length) {
        vfx_offset2 = 0;
    }
    for (i = 1; i < 17; i++) {
        if (i <= vfx_param.vfx_length) {
            icon = ICON_FX_UNKNOWN3;
            a = 128;
        } else if (i <= vfx_max_length) {
            icon = ICON_FX_UNKNOWN4;
            a = 128;
        } else {
            icon = ICON_FX_UNKNOWN3;
            a = 48;
        }
        if (i - 1 == vfx_offset2) {
            rgb = 180;
        } else {
            rgb = 0xFFDF28;
        }
        BF_IconEditIcon(vfx_icon[i + 3].iconhandle, icon);
        BF_IconEditRGBA(vfx_icon[i + 3].iconhandle, (a << 24) | rgb);
    }
}

/*
================
vfx_update_option
================
*/
void vfx_update_option(void)
{
    int i;
    int a;

    BF_IconEditIcon(vfx_icon[VFX_ICON1].iconhandle, ICON_VIDFX_RGB_OFF);
    BF_IconEditIcon(vfx_icon[VFX_ICON2].iconhandle, ICON_VIDFX_RGB_OFF);
    BF_IconEditIcon(vfx_icon[VFX_ICON3].iconhandle, ICON_VIDFX_RGB_OFF);
    BF_IconEditIcon(vfx_icon[VFX_ICON4].iconhandle, ICON_VIDFX_POLYMOVE_OFF);
    BF_IconEditIcon(vfx_icon[VFX_ICON5].iconhandle, ICON_VIDFX_TEXSIZE_OFF);
    BF_IconEditIcon(vfx_icon[VFX_ICON6].iconhandle, ICON_VIDFX_TEXTILE_OFF);
    BF_IconEditIcon(vfx_icon[VFX_ICON7].iconhandle, ICON_VIDFX_POLYSIZE_OFF);
    BF_IconEditIcon(vfx_icon[VFX_ICON8].iconhandle, ICON_VIDFX_POLYSPIN_OFF);
    BF_IconEditIcon(vfx_icon[VFX_ICON9].iconhandle, ICON_VIDFX_TRANS_OFF);
    BF_IconEditIcon(vfx_icon[VFX_LAYER_FX_ICON].iconhandle, ICON_VIDFX_STAR);

    for (i = 0; i < 10; i++) {
        a = 48;
        if (vfx_option == i) {
            a = 128;
        }
        BF_IconEditRGBA(vfx_icon[VFX_BLOB1 + i].iconhandle, (a << 24) | 0xFFDF28);
    }

    if (vfx_option == 9 && vfx_layer_fx_flag != 1) {
        LIB_VARS[current_library].library_mode = 0;
        vfx_layer_fx_flag = 1;
        refresh_items_list();
    }
    if (vfx_option != 9 && vfx_layer_fx_flag) {
        LIB_VARS[current_library].library_mode = 0;
        vfx_layer_fx_flag = 0;
        refresh_items_list();
    }

    if (vfx_option == 3) {
        vfx_option_constraint[3].from1 = (int) (0.0f - vfx_param.vfx_option_value[vfx_edit_track][6][0]);
        vfx_option_constraint[3].to1 = 640;
        vfx_option_constraint[3].from2 = (int) (0.0f - vfx_param.vfx_option_value[vfx_edit_track][6][1]);
        vfx_option_constraint[3].to2 = 480;
    }

    set_slider_min_max_value(option_slider_1, (int) vfx_constraint(1, vfx_edit_track, vfx_option),
            (int) vfx_constraint(2, vfx_edit_track, vfx_option),
            (int) vfx_param.vfx_option_value[vfx_edit_track][vfx_option][0]);
    set_slider_default(option_slider_1, (int) vfx_constraint(4, vfx_edit_track, vfx_option));
    set_slider_min_max_value(option_slider_2, (int) vfx_constraint(5, vfx_edit_track, vfx_option),
            (int) vfx_constraint(6, vfx_edit_track, vfx_option),
            (int) vfx_param.vfx_option_value[vfx_edit_track][vfx_option][1]);
    set_slider_default(option_slider_2, (int) vfx_constraint(8, vfx_edit_track, vfx_option));
    set_slider_value(master_slider_1, vfx_param.vfx_master_value[0]);
    set_slider_value(master_slider_2, vfx_param.vfx_master_value[1]);
}

/*
================
vfx_update_points
================
*/
void vfx_update_points(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        vfx_icon[VFX_POINT_1 + i].x = vfx_param.vfx_fade_xy[vfx_edit_track][i].x;
        vfx_icon[VFX_POINT_1 + i].y = vfx_param.vfx_fade_xy[vfx_edit_track][i].y;
        BF_IconEditXYZ(vfx_icon[VFX_POINT_1 + i].iconhandle, vfx_icon[VFX_POINT_1 + i].x, vfx_icon[VFX_POINT_1 + i].y,
                vfx_icon[VFX_POINT_1 + i].z, 0);
        Change_Button_Parameters(vfx_icon[VFX_POINT_1 + i].buttonhandle, vfx_icon[VFX_POINT_1 + i].x,
                vfx_icon[VFX_POINT_1 + i].y, vfx_icon[VFX_POINT_1 + i].w, vfx_icon[VFX_POINT_1 + i].h, NULL, NULL, NULL,
                NULL, 0, NULL);
    }
}

/*
================
vfx_update_ramp_polys

Draws the area below the brightness curve in the three colours: one triangle and one sprite for each part
================
*/
void vfx_update_ramp_polys(void)
{
    int miny;
    int maxy;
    int d = 5;
    int x1;
    int x2;
    int zd = 5;
    int a;
    int i;

    miny = MIN(vfx_icon[VFX_POINT_2].y, vfx_icon[VFX_POINT_1].y) + d + vfx_top_yoffset;
    maxy = MAX(vfx_icon[VFX_POINT_2].y, vfx_icon[VFX_POINT_1].y) + d + vfx_top_yoffset;
    if (vfx_icon[VFX_POINT_1].y > vfx_icon[VFX_POINT_2].y) {
        x1 = vfx_icon[VFX_POINT_1].x + d;
        x2 = vfx_icon[VFX_POINT_2].x + d;
    } else {
        x1 = vfx_icon[VFX_POINT_2].x + d;
        x2 = vfx_icon[VFX_POINT_1].x + d;
    }
    vfx_triangles->tri_set->tri_list[0].xyz1.x = (x1 << 4) + 27648;
    vfx_triangles->tri_set->tri_list[0].xyz1.y = (maxy << 4) + 28672;
    vfx_triangles->tri_set->tri_list[0].xyz1.z = VFX_TZ + zd;
    vfx_triangles->tri_set->tri_list[0].xyz2.x = (x2 << 4) + 27648;
    vfx_triangles->tri_set->tri_list[0].xyz2.y = (maxy << 4) + 28672;
    vfx_triangles->tri_set->tri_list[0].xyz2.z = VFX_TZ + zd;
    vfx_triangles->tri_set->tri_list[0].xyz3.x = (x2 << 4) + 27648;
    vfx_triangles->tri_set->tri_list[0].xyz3.y = (miny << 4) + 28672;
    vfx_triangles->tri_set->tri_list[0].xyz3.z = VFX_TZ + zd;
    vfx_triangles->tri_set->tri_list[0].rgb.r = vfx_param.vfx_fade_rgb[vfx_edit_track][0].r;
    vfx_triangles->tri_set->tri_list[0].rgb.g = vfx_param.vfx_fade_rgb[vfx_edit_track][0].g;
    vfx_triangles->tri_set->tri_list[0].rgb.b = vfx_param.vfx_fade_rgb[vfx_edit_track][0].b;

    vfx_sprites->sprite_set->sprite_list[0].xyz1.x = (x1 << 4) + 27648;
    vfx_sprites->sprite_set->sprite_list[0].xyz1.y = (maxy << 4) + 28672;
    vfx_sprites->sprite_set->sprite_list[0].xyz1.z = VFX_TZ + zd;
    vfx_sprites->sprite_set->sprite_list[0].xyz2.x = (x2 << 4) + 27648;
    vfx_sprites->sprite_set->sprite_list[0].xyz2.y = ((d + 276 + vfx_top_yoffset) << 4) + 28672;
    vfx_sprites->sprite_set->sprite_list[0].xyz2.z = VFX_TZ + zd;
    vfx_sprites->sprite_set->sprite_list[0].rgb.r = vfx_param.vfx_fade_rgb[vfx_edit_track][0].r;
    vfx_sprites->sprite_set->sprite_list[0].rgb.g = vfx_param.vfx_fade_rgb[vfx_edit_track][0].g;
    vfx_sprites->sprite_set->sprite_list[0].rgb.b = vfx_param.vfx_fade_rgb[vfx_edit_track][0].b;

    miny = MIN(vfx_icon[VFX_POINT_3].y, vfx_icon[VFX_POINT_2].y) + d + vfx_top_yoffset;
    maxy = MAX(vfx_icon[VFX_POINT_3].y, vfx_icon[VFX_POINT_2].y) + d + vfx_top_yoffset;
    if (vfx_icon[VFX_POINT_2].y > vfx_icon[VFX_POINT_3].y) {
        x1 = vfx_icon[VFX_POINT_2].x + d;
        x2 = vfx_icon[VFX_POINT_3].x + d;
    } else {
        x1 = vfx_icon[VFX_POINT_3].x + d;
        x2 = vfx_icon[VFX_POINT_2].x + d;
    }
    vfx_triangles->tri_set->tri_list[1].xyz1.x = (x1 << 4) + 27648;
    vfx_triangles->tri_set->tri_list[1].xyz1.y = (maxy << 4) + 28672;
    vfx_triangles->tri_set->tri_list[1].xyz1.z = VFX_TZ + zd;
    vfx_triangles->tri_set->tri_list[1].xyz2.x = (x2 << 4) + 27648;
    vfx_triangles->tri_set->tri_list[1].xyz2.y = (maxy << 4) + 28672;
    vfx_triangles->tri_set->tri_list[1].xyz2.z = VFX_TZ + zd;
    vfx_triangles->tri_set->tri_list[1].xyz3.x = (x2 << 4) + 27648;
    vfx_triangles->tri_set->tri_list[1].xyz3.y = (miny << 4) + 28672;
    vfx_triangles->tri_set->tri_list[1].xyz3.z = VFX_TZ + zd;
    vfx_triangles->tri_set->tri_list[1].rgb.r = vfx_param.vfx_fade_rgb[vfx_edit_track][1].r;
    vfx_triangles->tri_set->tri_list[1].rgb.g = vfx_param.vfx_fade_rgb[vfx_edit_track][1].g;
    vfx_triangles->tri_set->tri_list[1].rgb.b = vfx_param.vfx_fade_rgb[vfx_edit_track][1].b;

    vfx_sprites->sprite_set->sprite_list[1].xyz1.x = (x1 << 4) + 27648;
    vfx_sprites->sprite_set->sprite_list[1].xyz1.y = (maxy << 4) + 28672;
    vfx_sprites->sprite_set->sprite_list[1].xyz1.z = VFX_TZ + zd;
    vfx_sprites->sprite_set->sprite_list[1].xyz2.x = (x2 << 4) + 27648;
    vfx_sprites->sprite_set->sprite_list[1].xyz2.y = ((d + 276 + vfx_top_yoffset) << 4) + 28672;
    vfx_sprites->sprite_set->sprite_list[1].xyz2.z = VFX_TZ + zd;
    vfx_sprites->sprite_set->sprite_list[1].rgb.r = vfx_param.vfx_fade_rgb[vfx_edit_track][1].r;
    vfx_sprites->sprite_set->sprite_list[1].rgb.g = vfx_param.vfx_fade_rgb[vfx_edit_track][1].g;
    vfx_sprites->sprite_set->sprite_list[1].rgb.b = vfx_param.vfx_fade_rgb[vfx_edit_track][1].b;

    miny = MIN(vfx_icon[VFX_POINT_4].y, vfx_icon[VFX_POINT_3].y) + d + vfx_top_yoffset;
    maxy = MAX(vfx_icon[VFX_POINT_4].y, vfx_icon[VFX_POINT_3].y) + d + vfx_top_yoffset;
    if (vfx_icon[VFX_POINT_3].y > vfx_icon[VFX_POINT_4].y) {
        x1 = vfx_icon[VFX_POINT_3].x + d;
        x2 = vfx_icon[VFX_POINT_4].x + d;
    } else {
        x1 = vfx_icon[VFX_POINT_4].x + d;
        x2 = vfx_icon[VFX_POINT_3].x + d;
    }
    vfx_triangles->tri_set->tri_list[2].xyz1.x = (x1 << 4) + 27648;
    vfx_triangles->tri_set->tri_list[2].xyz1.y = (maxy << 4) + 28672;
    vfx_triangles->tri_set->tri_list[2].xyz1.z = VFX_TZ + zd;
    vfx_triangles->tri_set->tri_list[2].xyz2.x = (x2 << 4) + 27648;
    vfx_triangles->tri_set->tri_list[2].xyz2.y = (maxy << 4) + 28672;
    vfx_triangles->tri_set->tri_list[2].xyz2.z = VFX_TZ + zd;
    vfx_triangles->tri_set->tri_list[2].xyz3.x = (x2 << 4) + 27648;
    vfx_triangles->tri_set->tri_list[2].xyz3.y = (miny << 4) + 28672;
    vfx_triangles->tri_set->tri_list[2].xyz3.z = VFX_TZ + zd;
    vfx_triangles->tri_set->tri_list[2].rgb.r = vfx_param.vfx_fade_rgb[vfx_edit_track][2].r;
    vfx_triangles->tri_set->tri_list[2].rgb.g = vfx_param.vfx_fade_rgb[vfx_edit_track][2].g;
    vfx_triangles->tri_set->tri_list[2].rgb.b = vfx_param.vfx_fade_rgb[vfx_edit_track][2].b;

    vfx_sprites->sprite_set->sprite_list[2].xyz1.x = (x1 << 4) + 27648;
    vfx_sprites->sprite_set->sprite_list[2].xyz1.y = (maxy << 4) + 28672;
    vfx_sprites->sprite_set->sprite_list[2].xyz1.z = VFX_TZ + zd;
    vfx_sprites->sprite_set->sprite_list[2].xyz2.x = (x2 << 4) + 27648;
    vfx_sprites->sprite_set->sprite_list[2].xyz2.y = ((d + 276 + vfx_top_yoffset) << 4) + 28672;
    vfx_sprites->sprite_set->sprite_list[2].xyz2.z = VFX_TZ + zd;
    vfx_sprites->sprite_set->sprite_list[2].rgb.r = vfx_param.vfx_fade_rgb[vfx_edit_track][2].r;
    vfx_sprites->sprite_set->sprite_list[2].rgb.g = vfx_param.vfx_fade_rgb[vfx_edit_track][2].g;
    vfx_sprites->sprite_set->sprite_list[2].rgb.b = vfx_param.vfx_fade_rgb[vfx_edit_track][2].b;

    render_tri_list(vfx_triangles);
    render_sprite_list(vfx_sprites);

    for (i = 0; i < 4; i++) {
        a = 48;
        if (i == vfx_fade_selected || i == vfx_fade_selected + 1) {
            a = 128;
        }
        BF_IconEditRGBA(vfx_icon[VFX_POINT_1 + i].iconhandle, (a << 24) | 0xFFDF28);
    }
}

/*
================
vfx_update_mute_track
================
*/
void vfx_update_mute_track(void)
{
    int i;
    int icon;

    for (i = 0; i < 5; i++) {
        icon = i + ICON_LAYER_TOGGLE_1_ON;
        if (vfx_mute_track[i]) {
            icon = i + ICON_LAYER_TOGGLE_1;
        }
        BF_IconEditIcon(vfx_icon[VFX_LAYER_1 + i].iconhandle, icon);

        video_data.Video_tracks[i].mute = vfx_mute_track[i];
    }
}

/*
================
over_vfx_icon
================
*/
int over_vfx_icon(int icon, int apply_gravity)
{
    int px;
    int py;

    px = pointer.x >> 4;
    py = pointer.y >> 4;
    if (px >= vfx_icon[icon].x && px <= vfx_icon[icon].x + vfx_icon[icon].w && py >= vfx_icon[icon].y
            && py <= vfx_icon[icon].y + vfx_icon[icon].h) {
        if (apply_gravity) {
            check_gravity_point_manual(vfx_icon[icon].x << 4, vfx_icon[icon].y << 4, vfx_icon[icon].w << 4,
                    vfx_icon[icon].h << 4);
        }
        return 1;
    }
    return 0;
}

/*
================
vfx_draw_video
================
*/
void vfx_draw_video(void)
{
    int x;
    int y;
    int w;
    int h;
    int z;

    if (!vid_riff_ptr[vfx_riff_nr]) {
        return;
    }

    if (vfx_last_offset2 != counters[9]) {
        vfx_last_offset2 = counters[9];
        vfx_offset2++;
        if (vfx_offset2 >= vid_riff_ptr[vfx_riff_nr]->length) {
            vfx_offset2 = 0;
        }
        if (vfx_offset2 == 0) {
            FX_reset_video_fx();
        }
        vfx_update_length();
    }

    if (vfx_mode == 1) {
        x = 0;
        y = 0;
        w = 640;
        h = 480;
        z = 20000;
    } else {
        x = VIDEO_ED_PREVIEW_X + 8;
        y = VIDEO_ED_PREVIEW_Y + vfx_bot_yoffset - 3;
        w = VIDEO_ED_PREVIEW_W;
        h = VIDEO_ED_PREVIEW_H;
        z = VFX_BZ;
    }

    vfx_blank_sprite->sprite_set->sprite_list[0].xyz1.x = (x << 4) + 27648;
    vfx_blank_sprite->sprite_set->sprite_list[0].xyz1.y = (y << 4) + 28672;
    vfx_blank_sprite->sprite_set->sprite_list[0].xyz2.x = ((x + w) << 4) + 27648;
    vfx_blank_sprite->sprite_set->sprite_list[0].xyz2.y = ((y + h) << 4) + 28672;
    vfx_blank_sprite->sprite_set->sprite_list[0].xyz1.z = z;
    vfx_blank_sprite->sprite_set->sprite_list[0].xyz2.z = z;
    render_sprite_list(vfx_blank_sprite);
    VS_Play_Routine(vfx_offset + vfx_offset2, x, y, w, h, z + 10, -1, 0, 0, 0, 0, 0, 0);

    SetScissor(0, 0, 640, 512);
}

/*
================
vfx_accept_changes
================
*/
void vfx_accept_changes(void)
{
    video_paste_riff = vfx_riff_nr;

    if (!vfx_orig_flag) {
        add_item_to_palette(Video_riff_palette, vid_riff_ptr[vfx_riff_nr]->riff_name, (void *) vfx_riff_nr);
    }

    refresh_palette_list();

    Check_the_lengths();
    update_grid(song_grid);
    update_grid(video_grid);
    modecontrol_change_mode(1);
}

/*
================
vfx_reject_changes
================
*/
void vfx_reject_changes(void)
{
    int i;

    if (vfx_orig_flag) {
        delete_video_riff_from_track(vfx_offset, 4);

        vid_riff_ptr[vfx_riff_nr]->length = vfx_orig_riff.length;
        vid_riff_ptr[vfx_riff_nr]->colour_index = vfx_orig_riff.colour_index;
        strcpy(vid_riff_ptr[vfx_riff_nr]->riff_name, vfx_orig_riff.riff_name);

        for (i = 0; i < 4; i++) {
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->precidence[i] = vfx_orig_effects.precidence[i];
        }

        effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->start_frame = vfx_orig_effects.start_frame;
        effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->end_frame = vfx_orig_effects.end_frame;
        effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->frame_counter = vfx_orig_effects.frame_counter;

        memcpy(&effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx, &vfx_orig_effects.global_fx,
                sizeof(effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx));

        for (i = 0; i < 4; i++) {
            effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].layer_fx_number =
                    vfx_orig_effects.proc_fx[i].layer_fx_number;
            memcpy(effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].target_variable,
                    vfx_orig_effects.proc_fx[i].target_variable,
                    sizeof(effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].target_variable));
            memcpy(effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].slider_values,
                    vfx_orig_effects.proc_fx[i].slider_values,
                    sizeof(effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].slider_values));
            memcpy(effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_colours,
                    vfx_orig_effects.proc_fx[i].fade_colours,
                    sizeof(effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_colours));
            memcpy(effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_envelope.points,
                    vfx_orig_effects.proc_fx[i].fade_envelope.points,
                    sizeof(effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_envelope.points));
        }

        paste_video_riff_in_track(vfx_riff_nr, vfx_offset, 4);
    } else {
        delete_video_riff_from_track(vfx_offset, 4);
        delete_video_riff(vfx_riff_nr, 0);
    }

    refresh_palette_list();

    Check_the_lengths();
    update_grid(song_grid);
    update_grid(video_grid);
    modecontrol_change_mode(1);
}

/*
================
vfx_option_slider_1_callback
================
*/
void vfx_option_slider_1_callback(int value)
{
    if (*controller1.ONaction_btn) {
        vfx_set_undo_breakpoint();
    }
    vfx_param.vfx_option_value[vfx_edit_track][vfx_option][0] = value;
    vfx_update_riff();
}

/*
================
vfx_option_slider_2_callback
================
*/
void vfx_option_slider_2_callback(int value)
{
    if (*controller1.ONaction_btn) {
        vfx_set_undo_breakpoint();
    }
    vfx_param.vfx_option_value[vfx_edit_track][vfx_option][1] = value;
    vfx_update_riff();
}

/*
================
vfx_master_slider_1_callback
================
*/
void vfx_master_slider_1_callback(int value)
{
    if (*controller1.ONaction_btn) {
        vfx_set_undo_breakpoint();
    }
    vfx_param.vfx_master_value[0] = value;
    vfx_update_riff();
}

/*
================
vfx_master_slider_2_callback
================
*/
void vfx_master_slider_2_callback(int value)
{
    if (*controller1.ONaction_btn) {
        vfx_set_undo_breakpoint();
    }
    vfx_param.vfx_master_value[1] = value;
    vfx_update_riff();
}

/*
================
vfx_loop
================
*/
int vfx_loop(void)
{
    int i;
    int t;
    int a;
    char s[32];

    if (vfx_mode == 1) {
        vfx_draw_video();
        if (*controller1.OFFcancel_btn) {
            vfx_toggle_full_screen();
        }
        return 1;
    }

    if (vfx_update_point && (*controller1.OFFaction_btn || *controller1.OFFcancel_btn)) {
        callback_movedpoint();

        vfx_update_point = 0;
        *controller1.OFFaction_btn = 0;
        *controller1.OFFcancel_btn = 0;
        comms_play_vag(16);
        set_pointer_bounds_to_default();
    } else if (message_active == 0 && vfx_update_point == 0 && !IsQwertyActive()) {
        if (*controller1.OFFcancel_btn) {
            *controller1.OFFcancel_btn = 0;
            Kill_Messages();
            if (memcmp(&vfx_param_original, &vfx_param, sizeof(VFX_PARAM))) {
                Create_Message2(1, COMMIT_CHANGES_YES_NO, 1, 1, 1, vfx_accept_changes, vfx_reject_changes);
            } else {
                vfx_reject_changes();
            }
        }

        for (i = 0; i < 4; i++) {
            if (over_vfx_icon(i, 1)) {
                if (*controller1.ONaction_btn) {
                    vfx_edit_track = vfx_param.vfx_order[i];
                    vfx_update_edit_track();
                    comms_play_vag(1);
                } else if (controller1.ONUp && i > 0) {
                    vfx_set_undo_breakpoint();
                    t = vfx_param.vfx_order[i - 1];
                    vfx_param.vfx_order[i - 1] = vfx_param.vfx_order[i];
                    vfx_param.vfx_order[i] = t;
                    vfx_update_edit_track();
                    vfx_update_riff();
                    comms_play_vag(1);
                } else if (controller1.ONDown && i < 3) {
                    vfx_set_undo_breakpoint();
                    t = vfx_param.vfx_order[i];
                    vfx_param.vfx_order[i] = vfx_param.vfx_order[i + 1];
                    vfx_param.vfx_order[i + 1] = t;
                    vfx_update_edit_track();
                    vfx_update_riff();
                    comms_play_vag(1);
                }
            }
        }
        for (i = 0; i < 16; i++) {
            if (over_vfx_icon(VFX_LEN1 + i, 1) && *controller1.ONaction_btn) {
                if (i < vfx_max_length) {
                    vfx_set_undo_breakpoint();
                    vfx_param.vfx_length = i + 1;
                    vfx_update_length();
                    vfx_update_riff();
                    comms_play_vag(1);
                } else {
                    comms_play_vag(0);
                }
            }
        }

        for (i = 0; i < 10; i++) {
            if (over_vfx_icon(VFX_ICON1 + i, 1) && *controller1.ONaction_btn) {
                vfx_option = i;
                vfx_update_option();
                comms_play_vag(1);
            }
            if (over_vfx_icon(VFX_BLOB1 + i, 1) && *controller1.ONaction_btn) {
                vfx_option = i;
                vfx_update_option();
                comms_play_vag(1);
            }
        }

        if (over_vfx_icon(VFX_SCROLLR_LEFT, 1) && slider_button_delay()) {
            if (*controller1.ONaction_btn) {
                comms_play_vag(1);
                vfx_set_undo_breakpoint();
            }
            vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].r--;
            if (vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].r < 0) {
                vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].r = 255;
            }
            vfx_update_riff();
        }
        if (over_vfx_icon(VFX_SCROLLR_RIGHT, 1) && slider_button_delay()) {
            if (*controller1.ONaction_btn) {
                comms_play_vag(1);
                vfx_set_undo_breakpoint();
            }
            vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].r++;
            if (vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].r >= 256) {
                vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].r = 0;
            }
            vfx_update_riff();
        }
        if (over_vfx_icon(VFX_SCROLLG_LEFT, 1) && slider_button_delay()) {
            if (*controller1.ONaction_btn) {
                comms_play_vag(1);
                vfx_set_undo_breakpoint();
            }
            vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].g--;
            if (vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].g < 0) {
                vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].g = 255;
            }
            vfx_update_riff();
        }
        if (over_vfx_icon(VFX_SCROLLG_RIGHT, 1) && slider_button_delay()) {
            if (*controller1.ONaction_btn) {
                comms_play_vag(1);
                vfx_set_undo_breakpoint();
            }
            vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].g++;
            if (vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].g >= 256) {
                vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].g = 0;
            }
            vfx_update_riff();
        }
        if (over_vfx_icon(VFX_SCROLLB_LEFT, 1) && slider_button_delay()) {
            if (*controller1.ONaction_btn) {
                comms_play_vag(1);
                vfx_set_undo_breakpoint();
            }
            vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].b--;
            if (vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].b < 0) {
                vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].b = 255;
            }
            vfx_update_riff();
        }
        if (over_vfx_icon(VFX_SCROLLB_RIGHT, 1) && slider_button_delay()) {
            if (*controller1.ONaction_btn) {
                comms_play_vag(1);
                vfx_set_undo_breakpoint();
            }
            vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].b++;
            if (vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].b >= 256) {
                vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].b = 0;
            }
            vfx_update_riff();
        }

        for (i = 0; i < 4; i++) {
            if (!over_vfx_icon(VFX_POINT_1 + i, 1)) {
                continue;
            }
            if (*controller1.OFFaction_btn) {
                comms_play_vag(5);
                vfx_set_undo_breakpoint();
                vfx_update_point = i + 1;
                vfx_update_point_x = (pointer.x >> 4) - vfx_icon[VFX_POINT_1 + i].x;
                vfx_update_point_y = (pointer.y >> 4) - vfx_icon[VFX_POINT_1 + i].y;
                set_pointer_bounds((vfx_update_point_x + 431) << 4, (vfx_update_point_y + 240) << 4,
                        (vfx_update_point_x + 599) << 4, (vfx_update_point_y + 276) << 4);
            } else if (*controller1.OFFaccept_btn) {
                comms_play_vag(1);
                vfx_fade_selected = i;
                if (vfx_fade_selected >= 3) {
                    vfx_fade_selected = 2;
                }
            }
        }
        if (over_vfx_icon(VFX_RAMP1_UP, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_fade_xy[vfx_edit_track][0].x = 431;
            vfx_param.vfx_fade_xy[vfx_edit_track][0].y = 276;
            vfx_param.vfx_fade_xy[vfx_edit_track][1].x = 487;
            vfx_param.vfx_fade_xy[vfx_edit_track][1].y = 240;
            vfx_update_points();
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_RAMP1_TOP, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_fade_xy[vfx_edit_track][0].x = 431;
            vfx_param.vfx_fade_xy[vfx_edit_track][0].y = 240;
            vfx_param.vfx_fade_xy[vfx_edit_track][1].x = 487;
            vfx_param.vfx_fade_xy[vfx_edit_track][1].y = 240;
            vfx_update_points();
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_RAMP1_BOTTOM, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_fade_xy[vfx_edit_track][0].x = 431;
            vfx_param.vfx_fade_xy[vfx_edit_track][0].y = 276;
            vfx_param.vfx_fade_xy[vfx_edit_track][1].x = 487;
            vfx_param.vfx_fade_xy[vfx_edit_track][1].y = 276;
            vfx_update_points();
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_RAMP1_DOWN, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_fade_xy[vfx_edit_track][0].x = 431;
            vfx_param.vfx_fade_xy[vfx_edit_track][0].y = 240;
            vfx_param.vfx_fade_xy[vfx_edit_track][1].x = 487;
            vfx_param.vfx_fade_xy[vfx_edit_track][1].y = 276;
            vfx_update_points();
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_RAMP2_UP, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_fade_xy[vfx_edit_track][2].x = 543;
            vfx_param.vfx_fade_xy[vfx_edit_track][2].y = 276;
            vfx_param.vfx_fade_xy[vfx_edit_track][3].x = 599;
            vfx_param.vfx_fade_xy[vfx_edit_track][3].y = 240;
            vfx_update_points();
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_RAMP2_TOP, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_fade_xy[vfx_edit_track][2].x = 543;
            vfx_param.vfx_fade_xy[vfx_edit_track][2].y = 240;
            vfx_param.vfx_fade_xy[vfx_edit_track][3].x = 599;
            vfx_param.vfx_fade_xy[vfx_edit_track][3].y = 240;
            vfx_update_points();
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_RAMP2_BOTTOM, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_fade_xy[vfx_edit_track][2].x = 543;
            vfx_param.vfx_fade_xy[vfx_edit_track][2].y = 276;
            vfx_param.vfx_fade_xy[vfx_edit_track][3].x = 599;
            vfx_param.vfx_fade_xy[vfx_edit_track][3].y = 276;
            vfx_update_points();
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_RAMP2_DOWN, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_fade_xy[vfx_edit_track][2].x = 543;
            vfx_param.vfx_fade_xy[vfx_edit_track][2].y = 240;
            vfx_param.vfx_fade_xy[vfx_edit_track][3].x = 599;
            vfx_param.vfx_fade_xy[vfx_edit_track][3].y = 276;
            vfx_update_points();
            vfx_update_riff();
            comms_play_vag(1);
        }

        for (i = 0; i < 5; i++) {
            if (over_vfx_icon(VFX_LAYER_1 + i, 1) && *controller1.ONaction_btn) {
                vfx_mute_track[i] = !vfx_mute_track[i];
                vfx_update_mute_track();
                comms_play_vag(1);
            }
        }

        if (over_vfx_icon(VFX_MASTERFX_NONE, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_master_fx = 0;
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_MASTERFX_FEEDBACK, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_master_fx = 1;
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_MASTERFX_KALEIDOSCOPE, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_master_fx = 2;
            vfx_update_riff();
            comms_play_vag(1);
        }

        if (over_vfx_icon(VFX_ASPECT_LEFT, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_aspect--;
            if (vfx_param.vfx_aspect < 0) {
                vfx_param.vfx_aspect = 1;
            }
            vfx_update_riff();
            comms_play_vag(1);
        }
        if (over_vfx_icon(VFX_ASPECT_RIGHT, 1) && *controller1.ONaction_btn) {
            vfx_set_undo_breakpoint();
            vfx_param.vfx_aspect++;
            if (vfx_param.vfx_aspect >= 2) {
                vfx_param.vfx_aspect = 0;
            }
            vfx_update_riff();
            comms_play_vag(1);
        }
    } else if (vfx_update_point) {
        int x;
        int y;

        x = (pointer.x >> 4) - vfx_update_point_x;
        y = (pointer.y >> 4) - vfx_update_point_y;

        if (x < 431) {
            x = 431;
        }
        if (x >= 600) {
            x = 599;
        }
        if (y < 240) {
            y = 240;
        }
        if (y >= 277) {
            y = 276;
        }

        if (vfx_update_point == 1) {
            x = 431;
        }
        if (vfx_update_point == 4) {
            x = 599;
        }

        if (vfx_update_point == 2 && x <= vfx_param.vfx_fade_xy[vfx_edit_track][0].x) {
            x = vfx_param.vfx_fade_xy[vfx_edit_track][0].x + 1;
        }
        if (vfx_update_point == 2 && x >= vfx_param.vfx_fade_xy[vfx_edit_track][2].x) {
            x = vfx_param.vfx_fade_xy[vfx_edit_track][2].x - 1;
        }
        if (vfx_update_point == 3 && x <= vfx_param.vfx_fade_xy[vfx_edit_track][1].x) {
            x = vfx_param.vfx_fade_xy[vfx_edit_track][1].x + 1;
        }
        if (vfx_update_point == 3 && x >= vfx_param.vfx_fade_xy[vfx_edit_track][3].x) {
            x = vfx_param.vfx_fade_xy[vfx_edit_track][3].x - 1;
        }

        vfx_param.vfx_fade_xy[vfx_edit_track][vfx_update_point - 1].x = x;
        vfx_param.vfx_fade_xy[vfx_edit_track][vfx_update_point - 1].y = y;
        vfx_update_points();
        vfx_update_riff();
    }
    for (i = 0; i < 9; i++) {
        if (vfx_param.vfx_option_expression[vfx_edit_track][i] == 1) {
            strcpy(s, "Wave");
        }
        if (vfx_param.vfx_option_expression[vfx_edit_track][i] == 2) {
            strcpy(s, "Beat");
        }
        if (vfx_param.vfx_option_expression[vfx_edit_track][i] == 3) {
            strcpy(s, "Inst");
        }
        if (vfx_param.vfx_option_expression[vfx_edit_track][i] == 0) {
            strcpy(s, "Manual");
        }
        a = 0x80FFDF28;
        if (vfx_option == i) {
            a = 0x80000000;
        }
        BF_FntPrint(s, vfx_icon[VFX_BLOB1 + i].x + 12, vfx_icon[VFX_BLOB1 + i].y - 3 + vfx_top_yoffset, VFX_TZ + 1, a,
                FONT_SIZE_NORM);
    }

    set_slider_enabledyn(option_slider_1, 1);
    if (vfx_constraint(0, vfx_edit_track, vfx_option) < 1.0f) {
        set_slider_enabledyn(option_slider_1, 0);
    }
    set_slider_enabledyn(option_slider_2, 1);
    if (vfx_constraint(0, vfx_edit_track, vfx_option) < 2.0f) {
        set_slider_enabledyn(option_slider_2, 0);
    }

    if (vfx_param.vfx_layer_fx[vfx_edit_track] == 0) {
        strcpy(s, "None");
    }
    if (vfx_param.vfx_layer_fx[vfx_edit_track] == 7) {
        strcpy(s, "Wave");
    }
    if (vfx_param.vfx_layer_fx[vfx_edit_track] == 3) {
        strcpy(s, "Explode");
    }
    if (vfx_param.vfx_layer_fx[vfx_edit_track] == 2) {
        strcpy(s, "Pinch");
    }
    if (vfx_param.vfx_layer_fx[vfx_edit_track] == 1) {
        strcpy(s, "Spherify");
    }
    if (vfx_param.vfx_layer_fx[vfx_edit_track] == 4) {
        strcpy(s, "Mosaic");
    }
    if (vfx_param.vfx_layer_fx[vfx_edit_track] == 5) {
        strcpy(s, "Twirl");
    }
    if (vfx_param.vfx_layer_fx[vfx_edit_track] == 6) {
        strcpy(s, "Warp");
    }
    a = 0x80FFDF28;
    if (vfx_option == 9) {
        a = 0x80000000;
    }
    BF_FntPrint(s, vfx_icon[VFX_LAYER_FX_BLOB].x + 12, vfx_icon[VFX_LAYER_FX_BLOB].y - 3 + vfx_top_yoffset, VFX_TZ + 1,
            a, FONT_SIZE_NORM);

    sprintf(s, "%d", vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].r);
    BF_FntPrintCentre(s, vfx_icon[VFX_SCROLLR_LEFT].x + vfx_icon[VFX_SCROLLR_LEFT].w, vfx_icon[VFX_SCROLLR_RIGHT].x,
            vfx_icon[VFX_SCROLLR_LEFT].y - 1 + vfx_top_yoffset, VFX_TZ + 1, 0x80FFDF28, FONT_SIZE_NORM);
    sprintf(s, "%d", vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].g);
    BF_FntPrintCentre(s, vfx_icon[VFX_SCROLLG_LEFT].x + vfx_icon[VFX_SCROLLG_LEFT].w, vfx_icon[VFX_SCROLLG_RIGHT].x,
            vfx_icon[VFX_SCROLLG_LEFT].y - 1 + vfx_top_yoffset, VFX_TZ + 1, 0x80FFDF28, FONT_SIZE_NORM);
    sprintf(s, "%d", vfx_param.vfx_fade_rgb[vfx_edit_track][vfx_fade_selected].b);
    BF_FntPrintCentre(s, vfx_icon[VFX_SCROLLB_LEFT].x + vfx_icon[VFX_SCROLLB_LEFT].w, vfx_icon[VFX_SCROLLB_RIGHT].x,
            vfx_icon[VFX_SCROLLB_LEFT].y - 1 + vfx_top_yoffset, VFX_TZ + 1, 0x80FFDF28, FONT_SIZE_NORM);

    vfx_update_ramp_polys();

    BF_IconEditIcon(vfx_icon[VFX_MASTERFX_NONE].iconhandle, ICON_VIDFX_RGB_OFF);
    BF_IconEditIcon(vfx_icon[VFX_MASTERFX_FEEDBACK].iconhandle, ICON_VIDFX_FEEDBACK_OFF);
    BF_IconEditIcon(vfx_icon[VFX_MASTERFX_KALEIDOSCOPE].iconhandle, ICON_VIDFX_KALIEDOSCOPE_OFF);
    switch (vfx_param.vfx_master_fx) {
    case 0:
        BF_IconEditIcon(vfx_icon[VFX_MASTERFX_NONE].iconhandle, ICON_VIDFX_BG);
        break;
    case 1:
        BF_IconEditIcon(vfx_icon[VFX_MASTERFX_FEEDBACK].iconhandle, ICON_VIDFX_FEEDBACK_ON);
        break;
    case 2:
        BF_IconEditIcon(vfx_icon[VFX_MASTERFX_KALEIDOSCOPE].iconhandle, ICON_VIDFX_KALIEDOSCOPE_ON);
        break;
    }

    set_slider_enabledyn(master_slider_1, 0);
    set_slider_enabledyn(master_slider_2, 0);
    if (vfx_param.vfx_master_fx == 1) {
        set_slider_enabledyn(master_slider_1, 1);
        set_slider_enabledyn(master_slider_2, 1);
    }

    if (vfx_param.vfx_aspect == 0) {
        strcpy(s, "4:3");
    }
    if (vfx_param.vfx_aspect == 1) {
        strcpy(s, "16:9");
    }
    BF_FntPrintCentre(s, vfx_icon[VFX_ASPECT_LEFT].x + vfx_icon[VFX_ASPECT_LEFT].w, vfx_icon[VFX_ASPECT_RIGHT].x,
            vfx_icon[VFX_ASPECT_LEFT].y - 1 + vfx_bot_yoffset, VFX_BZ + 1, 0x80FFDF28, FONT_SIZE_NORM);

    vfx_draw_video();

    if (message_active == 0 && !IsQwertyActive()) {
        for (i = 0; i < VFX_ICONS; i++) {
            if (vfx_icon[i].buttonhandle) {
                Process_Button(vfx_icon[i].buttonhandle);
            }
        }
        Process_Button(vfx_full_screen_button);
    }

    render_sprite_list(vfx_layer_sprites);

    return 1;
}

/*
================
vfx_close
================
*/
int vfx_close(void)
{
    int i;

    vfx_layer_fx_flag = 0;

    for (i = 0; i < VFX_ICONS; i++) {
        BF_IconUnPrint(&vfx_icon[i].iconhandle);
        Destroy_Button(vfx_icon[i].buttonhandle);
    }

    free_tri_list(vfx_triangles);
    free_sprite_list(vfx_sprites);
    free_sprite_list(vfx_layer_sprites);
    free_sprite_list(vfx_blank_sprite);

    destroy_slider(&option_slider_1);
    destroy_slider(&option_slider_2);
    destroy_slider(&master_slider_1);
    destroy_slider(&master_slider_2);

    trackedit_show_song_name();
    return 1;
}

/*
================
vfx_can_close
================
*/
int vfx_can_close(void)
{
    video_data.Video_tracks[0].mute = 0;
    video_data.Video_tracks[1].mute = 0;
    video_data.Video_tracks[2].mute = 0;
    video_data.Video_tracks[3].mute = 0;
    video_data.Video_tracks[4].mute = 0;
    return 1;
}

/*
================
vfx_top_offset
================
*/
int vfx_top_offset(int x, int y, int z, unsigned char alpha)
{
    int i;

    for (i = 0; i < VFX_LAYER_1; i++) {
        BF_IconEditXYZ(vfx_icon[i].iconhandle, vfx_icon[i].x, vfx_icon[i].y + y, vfx_icon[i].z, 0);
    }
    set_slider_pos(option_slider_1, 436, y + 110, 588, y + 110);
    set_slider_pos(option_slider_2, 436, y + 135, 588, y + 135);
    vfx_top_yoffset = y;

    for (i = 0; i < 8; i++) {
        vfx_layer_sprites->sprite_set->sprite_list[i].xyz1.y = ((vfx_layer_sprites_y[i] + y) << 4) + 28672;
        vfx_layer_sprites->sprite_set->sprite_list[i].xyz2.y = ((vfx_layer_sprites_y[i] + y + 1) << 4) + 28672;
    }

    return 1;
}

/*
================
vfx_bot_offset
================
*/
int vfx_bot_offset(int x, int y, int z, unsigned char alpha)
{
    int i;

    for (i = VFX_LAYER_1; i < VFX_ICONS; i++) {
        BF_IconEditXYZ(vfx_icon[i].iconhandle, vfx_icon[i].x, vfx_icon[i].y + y, vfx_icon[i].z, 0);
    }
    set_slider_pos(master_slider_1, 475, y + 401, 597, y + 401);
    set_slider_pos(master_slider_2, 475, y + 428, 597, y + 428);
    vfx_bot_yoffset = y;
    return 1;
}

/*
================
vfx_set_icon

Sets an icon's data. The first of each four length blocks gets two small lines at its sides
================
*/
void vfx_set_icon(int icon_nr, int x, int y, int z, int r, int g, int b, int a, int icon_id, int tool_tip)
{
    int d = 6;
    int w;
    int h;
    int i;

    BF_IconGetSize(icon_id, &w, &h);

    vfx_icon[icon_nr].x = x;
    vfx_icon[icon_nr].y = y;
    vfx_icon[icon_nr].w = w;
    vfx_icon[icon_nr].h = h;
    vfx_icon[icon_nr].z = z;
    vfx_icon[icon_nr].r = r;
    vfx_icon[icon_nr].g = g;
    vfx_icon[icon_nr].b = b;
    vfx_icon[icon_nr].a = a;
    vfx_icon[icon_nr].icon_id = icon_id;
    vfx_icon[icon_nr].tool_tip = tool_tip;

    if (icon_nr == 4 || icon_nr == 8 || icon_nr == 12 || icon_nr == 16) {
        i = (icon_nr - 4) / 4 * 2;

        vfx_layer_sprites->sprite_set->sprite_list[i].xyz1.x = ((x - d) << 4) + 27648;
        vfx_layer_sprites->sprite_set->sprite_list[i].xyz1.y = ((y + h / 2) << 4) + 28672;
        vfx_layer_sprites->sprite_set->sprite_list[i].xyz1.z = z;
        vfx_layer_sprites->sprite_set->sprite_list[i].xyz2.x = (x << 4) + 27648;
        vfx_layer_sprites->sprite_set->sprite_list[i].xyz2.y = ((y + 1 + h / 2) << 4) + 28672;
        vfx_layer_sprites->sprite_set->sprite_list[i].xyz2.z = z;
        vfx_layer_sprites->sprite_set->sprite_list[i].rgb.r = g_pCurIconCol->r;
        vfx_layer_sprites->sprite_set->sprite_list[i].rgb.g = g_pCurIconCol->g;
        vfx_layer_sprites->sprite_set->sprite_list[i].rgb.b = g_pCurIconCol->b;
        vfx_layer_sprites_y[i] = y + h / 2;

        vfx_layer_sprites->sprite_set->sprite_list[i + 1].xyz1.x = ((x + w) << 4) + 27648;
        vfx_layer_sprites->sprite_set->sprite_list[i + 1].xyz1.y = ((y + h / 2) << 4) + 28672;
        vfx_layer_sprites->sprite_set->sprite_list[i + 1].xyz1.z = z;
        vfx_layer_sprites->sprite_set->sprite_list[i + 1].xyz2.x = ((x + w + d) << 4) + 27648;
        vfx_layer_sprites->sprite_set->sprite_list[i + 1].xyz2.y = ((y + 1 + h / 2) << 4) + 28672;
        vfx_layer_sprites->sprite_set->sprite_list[i + 1].xyz2.z = z;
        vfx_layer_sprites->sprite_set->sprite_list[i + 1].rgb.r = g_pCurIconCol->r;
        vfx_layer_sprites->sprite_set->sprite_list[i + 1].rgb.g = g_pCurIconCol->g;
        vfx_layer_sprites->sprite_set->sprite_list[i + 1].rgb.b = g_pCurIconCol->b;
        vfx_layer_sprites_y[i + 1] = y + h / 2;
    }
}

/*
================
vfx_library_click_action

Takes a wave, a beat or an instrument for the chosen option, or an effect for the layer. The files have one digit, or
VFX_DATA
================
*/
void vfx_library_click_action(char *fullpath, char *name, int index)
{
    VFX_DATA *data;
    char *buffer;

    vfx_set_undo_breakpoint();

    if (vfx_option == 9) {
        vfx_param.vfx_layer_fx[vfx_edit_track] = 0;
        vfx_param.vfx_option_value[vfx_edit_track][vfx_option][0] = vfx_constraint(1, vfx_edit_track, vfx_option);
        vfx_param.vfx_option_value[vfx_edit_track][vfx_option][1] = vfx_constraint(5, vfx_edit_track, vfx_option);

        vfx_param.vfx_option_expression[vfx_edit_track][vfx_option] = 0;
        vfx_param.vfx_option_function[vfx_edit_track][vfx_option] = 0;
        vfx_param.vfx_option_incr[vfx_edit_track][vfx_option] = 0.0f;

        buffer = WadReadAlloc(0, fullpath);
        if (buffer) {
            vfx_param.vfx_layer_fx[vfx_edit_track] = *buffer - '0';
            free(buffer);
        }
    } else if (LIB_VARS[6].library_mode == 1) {
        vfx_param.vfx_option_expression[vfx_edit_track][vfx_option] = 3;
        vfx_param.vfx_option_function[vfx_edit_track][vfx_option] = (int) get_palette_item_data(instrument_palette,
                index);
        vfx_param.vfx_option_incr[vfx_edit_track][vfx_option] = 0.0f;
    } else if (LIB_VARS[6].current_sample_library == 3) {
        vfx_param.vfx_option_expression[vfx_edit_track][vfx_option] = 1;
        vfx_param.vfx_option_function[vfx_edit_track][vfx_option] = 0;
        vfx_param.vfx_option_incr[vfx_edit_track][vfx_option] = 0.0f;

        buffer = WadReadAlloc(0, fullpath);
        if (buffer) {
            data = (VFX_DATA *) buffer;
            vfx_param.vfx_option_function[vfx_edit_track][vfx_option] = data->fnr;
            vfx_param.vfx_option_incr[vfx_edit_track][vfx_option] = data->incr;
            free(buffer);
        }
    } else if (LIB_VARS[6].current_sample_library == 1) {
        vfx_param.vfx_option_expression[vfx_edit_track][vfx_option] = 2;
        vfx_param.vfx_option_function[vfx_edit_track][vfx_option] = 0;
        vfx_param.vfx_option_incr[vfx_edit_track][vfx_option] = 0.0f;

        buffer = WadReadAlloc(0, fullpath);
        if (buffer) {
            vfx_param.vfx_option_function[vfx_edit_track][vfx_option] = *buffer - '1';
            free(buffer);
        }
    } else {
        vfx_param.vfx_option_expression[vfx_edit_track][vfx_option] = 0;
        vfx_param.vfx_option_function[vfx_edit_track][vfx_option] = 0;
        vfx_param.vfx_option_incr[vfx_edit_track][vfx_option] = 0.0f;
    }
    vfx_update_option();
    vfx_update_riff();
}

/*
================
vfx_rename_confirmed
================
*/
void vfx_rename_confirmed(char *the_text)
{
    strcpy(vfx_param.vfx_name, the_text);
    set_scroll_name(vfx_param.vfx_name);
    vfx_update_riff();
}

/*
================
vfx_rename
================
*/
void vfx_rename(BUTTON *btn)
{
    qwerty_slide_out();
    qwerty_set_text(vfx_param.vfx_name);
    qwerty_set_confirm_callback(vfx_rename_confirmed);
    qwerty_set_max_chars(16);
}

/*
================
vfx_perform_undo_redo
================
*/
int vfx_perform_undo_redo(void)
{
    VFX_PARAM temp;

    memcpy(&temp, &vfx_param, sizeof(temp));
    memcpy(&vfx_param, &vfx_param_undo_redo, sizeof(vfx_param));
    memcpy(&vfx_param_undo_redo, &temp, sizeof(vfx_param_undo_redo));

    vfx_update_edit_track();
    vfx_update_length();
    vfx_update_option();
    vfx_update_points();
    vfx_update_riff();

    reset_undo_buffer();
    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, vfx_perform_undo_redo, NULL, NULL, NULL);

    return 0;
}

/*
================
vfx_set_undo_breakpoint
================
*/
void vfx_set_undo_breakpoint(void)
{
    memcpy(&vfx_param_undo_redo, &vfx_param, sizeof(vfx_param_undo_redo));

    reset_undo_buffer();
    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, vfx_perform_undo_redo, NULL, NULL, NULL);
}

/*
================
vfx_fixup_frames
================
*/
void vfx_fixup_frames(void)
{
    float beats_per_bar;
    float bar_time;
    int i;

    beats_per_bar = (float) PS_get_notes_per_bar() / PS_notes_per_beat;
    bar_time = beats_per_bar / (PS_get_current_bpm() / 60.0f) * 50.0f;

    for (i = 0; i < 999; i++) {
        if (!vid_riff_ptr[i]) {
            continue;
        }
        if (vid_riff_ptr[i]->effects_nr == 0) {
            continue;
        }
        effects_ptr[vid_riff_ptr[i]->effects_nr]->start_frame = 0;
        effects_ptr[vid_riff_ptr[i]->effects_nr]->end_frame = (int) bar_time * vid_riff_ptr[i]->length;
        effects_ptr[vid_riff_ptr[i]->effects_nr]->frame_counter = 0;
    }
}

/*
================
vfx_find_max_length_by_pos
================
*/
int vfx_find_max_length_by_pos(int track, int offset)
{
    int len;
    int i;

    len = 0;
    for (i = offset; i < offset + 16; i++) {
        if (video_data.Video_tracks[track].video_riff[i]) {
            break;
        }
        len++;
    }

    return len;
}

/*
================
vfx_find_max_length

How long the riff can become without touching its neighbours anywhere
================
*/
int vfx_find_max_length(int riff_nr)
{
    int t;
    int o;
    int r;
    int l;
    int incr;
    int minl;

    minl = 16;
    for (t = 0; t < 5; t++) {
        l = 0;
        incr = 0;
        for (o = 0; o < 999; o++) {
            r = video_data.Video_tracks[t].video_riff[o];

            if (r == riff_nr || r == (riff_nr | 0x8000)) {
                if (l > 0 && l < minl) {
                    minl = l;
                }
                l = 0;
                incr = 1;
            } else if (r > 0 && (r & ~0xC000) != riff_nr) {
                if (l > 0 && l < minl) {
                    minl = l;
                }
                l = 0;
                incr = 0;
            }
            l += incr;
        }
        if (l > 0 && l < minl) {
            minl = l;
        }
    }
    return minl;
}

/*
================
vfx_init

Opens the editor for a riff, or for a new one with riff_nr 0
================
*/
void vfx_init(int riff_nr, int column, int row)
{
    int i;
    int j;

    if (!modecontrol_change_mode(13)) {
        return;
    }
    vfx_fixup_frames();

    vfx_riff_nr = riff_nr;
    vfx_offset = row;
    vfx_orig_video_paste_riff = video_paste_riff;

    PS_reset_timer_counters();
    vfx_offset2 = 0;
    vfx_last_offset2 = counters[9];

    if (vfx_riff_nr) {
        for (i = vfx_offset; i >= 0; i--) {
            if (video_data.Video_tracks[4].video_riff[i] == (vfx_riff_nr | 0x8000)) {
                vfx_offset = i;
                break;
            }
        }
    }

    if (vfx_riff_nr) {
        vfx_max_length = vfx_find_max_length(vfx_riff_nr);
    } else {
        vfx_max_length = vfx_find_max_length_by_pos(column, row);
    }

    if (vfx_riff_nr > 0) {
        memcpy(&vfx_orig_riff, vid_riff_ptr[vfx_riff_nr], sizeof(vfx_orig_riff));
        memcpy(&vfx_orig_effects, effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr], sizeof(vfx_orig_effects));
        vfx_orig_flag = 1;
        video_paste_riff = vfx_riff_nr;
    } else {
        vfx_riff_nr = New_video_Riff(1);
        vid_riff_ptr[vfx_riff_nr]->length = 1;
        user_clip_count++;
        sprintf(vid_riff_ptr[vfx_riff_nr]->riff_name, "Effect %03d", user_clip_count);
        paste_video_riff_in_track(vfx_riff_nr, vfx_offset, 4);
        vfx_orig_flag = 0;
    }

    vfx_triangles = create_tri_list(3);
    vfx_triangles->nr_tris = 3;
    vfx_sprites = create_sprite_list(3, 0, 0);
    vfx_sprites->nr_sprites = 3;
    vfx_layer_sprites = create_sprite_list(8, 0, 0);
    vfx_layer_sprites->nr_sprites = 8;

    vfx_blank_sprite = create_sprite_list(1, 1, 1);
    vfx_blank_sprite->nr_sprites = 1;
    vfx_blank_sprite->sprite_set->sprite_list[0].rgb.r = 0;
    vfx_blank_sprite->sprite_set->sprite_list[0].rgb.g = 0;
    vfx_blank_sprite->sprite_set->sprite_list[0].rgb.b = 0;
    vfx_blank_sprite->sprite_set->sprite_list[0].rgb.a = 128;

    vfx_set_icon(VFX_TRACK1, 244, 108, VFX_TZ, 40, 223, 255, 128, ICON_FX_LAYER1_ON, TOOL_TIP_0324);
    vfx_set_icon(VFX_TRACK2, 244, 155, VFX_TZ, 40, 223, 255, 128, ICON_FX_LAYER2_ON, TOOL_TIP_0324);
    vfx_set_icon(VFX_TRACK3, 244, 202, VFX_TZ, 40, 223, 255, 128, ICON_FX_LAYER3_ON, TOOL_TIP_0324);
    vfx_set_icon(VFX_TRACK4, 244, 249, VFX_TZ, 40, 223, 255, 128, ICON_FX_LAYER4_ON, TOOL_TIP_0324);
    vfx_set_icon(VFX_LEN1, 302, 104, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN2, 302, 116, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN3, 302, 128, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN4, 302, 140, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN5, 302, 152, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN6, 302, 164, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN7, 302, 176, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN8, 302, 188, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN9, 302, 200, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN10, 302, 212, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN11, 302, 224, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN12, 302, 236, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN13, 302, 248, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN14, 302, 260, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN15, 302, 272, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_LEN16, 302, 284, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN3, TOOL_TIP_0325);
    vfx_set_icon(VFX_BLOB1, 350, 106, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0326);
    vfx_set_icon(VFX_BLOB2, 350, 127, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0327);
    vfx_set_icon(VFX_BLOB3, 350, 148, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0328);
    vfx_set_icon(VFX_BLOB4, 350, 169, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0329);
    vfx_set_icon(VFX_BLOB5, 350, 190, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0330);
    vfx_set_icon(VFX_BLOB6, 350, 211, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0331);
    vfx_set_icon(VFX_BLOB7, 350, 232, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0332);
    vfx_set_icon(VFX_BLOB8, 350, 253, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0333);
    vfx_set_icon(VFX_BLOB9, 350, 274, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0334);
    vfx_set_icon(VFX_HIDE_ICON1, 330, 104, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_HIDE_ICON2, 330, 125, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_HIDE_ICON3, 330, 146, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_HIDE_ICON4, 330, 167, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_HIDE_ICON5, 330, 188, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_HIDE_ICON6, 330, 209, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_HIDE_ICON7, 330, 230, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_HIDE_ICON8, 330, 251, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_HIDE_ICON9, 330, 272, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_ICON1, 330, 104, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_ON, TOOL_TIP_0326);
    vfx_set_icon(VFX_ICON1A, 338, 107, VFX_TZ + 3, 200, 0, 0, 128, ICON_VIDFX_BLOB, NO_MESSAGE);
    vfx_set_icon(VFX_ICON2, 330, 125, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_ON, TOOL_TIP_0327);
    vfx_set_icon(VFX_ICON2A, 338, 129, VFX_TZ + 3, 0, 200, 0, 128, ICON_VIDFX_BLOB, NO_MESSAGE);
    vfx_set_icon(VFX_ICON3, 330, 146, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_ON, TOOL_TIP_0328);
    vfx_set_icon(VFX_ICON3A, 337, 150, VFX_TZ + 3, 0, 0, 200, 128, ICON_VIDFX_BLOB, NO_MESSAGE);
    vfx_set_icon(VFX_ICON4, 330, 167, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_ON, TOOL_TIP_0329);
    vfx_set_icon(VFX_ICON5, 330, 188, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_ON, TOOL_TIP_0330);
    vfx_set_icon(VFX_ICON6, 330, 209, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_ON, TOOL_TIP_0331);
    vfx_set_icon(VFX_ICON7, 330, 230, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_ON, TOOL_TIP_0332);
    vfx_set_icon(VFX_ICON8, 330, 251, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_ON, TOOL_TIP_0333);
    vfx_set_icon(VFX_ICON9, 330, 272, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_ON, TOOL_TIP_0334);
    vfx_set_icon(VFX_LAYER_FX_BLOB, 458, 177, VFX_TZ, 40, 223, 255, 128, ICON_FX_UNKNOWN1, TOOL_TIP_0341);
    vfx_set_icon(VFX_LAYER_FX_HIDE_ICON, 438, 175, VFX_TZ + 1, 0, 0, 0, 128, ICON_VIDFX_BG, NO_MESSAGE);
    vfx_set_icon(VFX_LAYER_FX_ICON, 438, 175, VFX_TZ + 2, 40, 223, 255, 128, ICON_VIDFX_RGB_OFF, TOOL_TIP_0341);
    vfx_set_icon(VFX_SCROLLR_LEFT, 438, 216, VFX_TZ, 200, 0, 0, 128, ICON_FX_SLIDER_LEFT, TOOL_TIP_0342);
    vfx_set_icon(VFX_SCROLLR_RIGHT, 476, 216, VFX_TZ, 200, 0, 0, 128, ICON_FX_SLIDER_RIGHT, TOOL_TIP_0343);
    vfx_set_icon(VFX_SCROLLG_LEFT, 494, 216, VFX_TZ, 0, 200, 0, 128, ICON_FX_SLIDER_LEFT, TOOL_TIP_0344);
    vfx_set_icon(VFX_SCROLLG_RIGHT, 532, 216, VFX_TZ, 0, 200, 0, 128, ICON_FX_SLIDER_RIGHT, TOOL_TIP_0345);
    vfx_set_icon(VFX_SCROLLB_LEFT, 550, 216, VFX_TZ, 0, 0, 200, 128, ICON_FX_SLIDER_LEFT, TOOL_TIP_0346);
    vfx_set_icon(VFX_SCROLLB_RIGHT, 588, 216, VFX_TZ, 0, 0, 200, 128, ICON_FX_SLIDER_RIGHT, TOOL_TIP_0347);
    vfx_set_icon(VFX_GRID_1, 436, 244, VFX_TZ, 40, 223, 255, 128, ICON_VIDFX_SMALLMESH, NO_MESSAGE);
    vfx_set_icon(VFX_GRID_2, 492, 244, VFX_TZ, 40, 223, 255, 128, ICON_VIDFX_SMALLMESH, NO_MESSAGE);
    vfx_set_icon(VFX_GRID_3, 548, 244, VFX_TZ, 40, 223, 255, 128, ICON_VIDFX_SMALLMESH, NO_MESSAGE);
    vfx_set_icon(VFX_POINT_1, 10, 10, VFX_TZ + 10, 40, 223, 255, 128, ICON_FX_UNKNOWN2, TOOL_TIP_0348);
    vfx_set_icon(VFX_POINT_2, 0, 0, VFX_TZ + 10, 40, 223, 255, 128, ICON_FX_UNKNOWN2, TOOL_TIP_0349);
    vfx_set_icon(VFX_POINT_3, 0, 0, VFX_TZ + 10, 40, 223, 255, 128, ICON_FX_UNKNOWN2, TOOL_TIP_0350);
    vfx_set_icon(VFX_POINT_4, 0, 0, VFX_TZ + 10, 40, 223, 255, 128, ICON_FX_UNKNOWN2, TOOL_TIP_0351);
    vfx_set_icon(VFX_RAMP1_UP, 438, 293, VFX_TZ, 40, 223, 255, 128, ICON_FX_RAMPUP_OFF, TOOL_TIP_0352);
    vfx_set_icon(VFX_RAMP1_TOP, 457, 293, VFX_TZ, 40, 223, 255, 128, ICON_FX_RAMPTOP_OFF, TOOL_TIP_0353);
    vfx_set_icon(VFX_RAMP1_BOTTOM, 477, 293, VFX_TZ, 40, 223, 255, 128, ICON_FX_RAMPBOTTOM_OFF, TOOL_TIP_0354);
    vfx_set_icon(VFX_RAMP1_DOWN, 495, 293, VFX_TZ, 40, 223, 255, 128, ICON_FX_RAMPDOWN_OFF, TOOL_TIP_0355);
    vfx_set_icon(VFX_RAMP2_UP, 528, 293, VFX_TZ, 40, 223, 255, 128, ICON_FX_RAMPUP_OFF, TOOL_TIP_0356);
    vfx_set_icon(VFX_RAMP2_TOP, 547, 293, VFX_TZ, 40, 223, 255, 128, ICON_FX_RAMPTOP_OFF, TOOL_TIP_0357);
    vfx_set_icon(VFX_RAMP2_BOTTOM, 567, 293, VFX_TZ, 40, 223, 255, 128, ICON_FX_RAMPBOTTOM_OFF, TOOL_TIP_0358);
    vfx_set_icon(VFX_RAMP2_DOWN, 585, 293, VFX_TZ, 40, 223, 255, 128, ICON_FX_RAMPDOWN_OFF, TOOL_TIP_0359);

    vfx_set_icon(VFX_LAYER_1, 208, 341, VFX_BZ, 40, 223, 255, 128, ICON_LAYER_TOGGLE_1_ON, TOOL_TIP_0360);
    vfx_set_icon(VFX_LAYER_2, 208, 361, VFX_BZ, 40, 223, 255, 128, ICON_LAYER_TOGGLE_2_ON, TOOL_TIP_0361);
    vfx_set_icon(VFX_LAYER_3, 208, 381, VFX_BZ, 40, 223, 255, 128, ICON_LAYER_TOGGLE_3_ON, TOOL_TIP_0362);
    vfx_set_icon(VFX_LAYER_4, 208, 401, VFX_BZ, 40, 223, 255, 128, ICON_LAYER_TOGGLE_4_ON, TOOL_TIP_0363);
    vfx_set_icon(VFX_LAYER_E, 208, 421, VFX_BZ, 200, 0, 0, 128, ICON_LAYER_TOGGLE_E_ON, TOOL_TIP_0364);
    vfx_set_icon(VFX_MASTERFX_NONE, 460, 372, VFX_BZ, 40, 223, 255, 128, ICON_VIDFX_RGB_OFF, FX_NORMAL);
    vfx_set_icon(VFX_MASTERFX_FEEDBACK, 490, 372, VFX_BZ, 40, 223, 255, 128, ICON_VIDFX_RGB_OFF, FX_FEEDBACK);
    vfx_set_icon(VFX_MASTERFX_KALEIDOSCOPE, 520, 372, VFX_BZ, 40, 223, 255, 128, ICON_VIDFX_RGB_OFF, FX_KALEIDOSCOPE);
    vfx_set_icon(VFX_ASPECT_LEFT, 555, 372, VFX_BZ, 40, 223, 255, 128, ICON_FX_SLIDER_LEFT, TOOL_TIP_0366);
    vfx_set_icon(VFX_ASPECT_RIGHT, 604, 372, VFX_BZ, 40, 223, 255, 128, ICON_FX_SLIDER_RIGHT, TOOL_TIP_0367);

    for (i = 0; i < VFX_ICONS; i++) {
        vfx_icon[i].iconhandle = BF_IconPrint(vfx_icon[i].icon_id, vfx_icon[i].x, vfx_icon[i].y, vfx_icon[i].z,
                vfx_icon[i].r | (vfx_icon[i].g << 8) | (vfx_icon[i].b << 16) | (vfx_icon[i].a << 24), 0);
        vfx_icon[i].buttonhandle = Create_Button(vfx_icon[i].x, vfx_icon[i].y, vfx_icon[i].w, vfx_icon[i].h, NULL, NULL,
                NULL, NULL, 0, NULL, vfx_icon[i].tool_tip);
    }
    vfx_full_screen_button = Create_Button(248, 340, 160, 120, vfx_toggle_full_screen, NULL, NULL, NULL, 1, NULL,
            TOOL_TIP_0323);

    option_slider_1 = create_slider(436, 110, 588, 110, VFX_TZ, 0, 0, 100, 0, vfx_option_slider_1_callback,
            ICON_FX_SLIDER_LEFT, TOOL_TIP_0335, ICON_FX_SLIDER_RIGHT, TOOL_TIP_0336, ICON_FX_SLIDER_BLOB,
            TOOL_TIP_0337, 5);
    option_slider_2 = create_slider(436, 135, 588, 135, VFX_TZ, 0, 0, 100, 0, vfx_option_slider_2_callback,
            ICON_FX_SLIDER_LEFT, TOOL_TIP_0338, ICON_FX_SLIDER_RIGHT, TOOL_TIP_0339, ICON_FX_SLIDER_BLOB,
            TOOL_TIP_0340, 5);
    master_slider_1 = create_slider(475, 401, 597, 401, VFX_BZ, 0, 0, 100, 0, vfx_master_slider_1_callback,
            ICON_FX_SLIDER_LEFT, TOOL_TIP_0368, ICON_FX_SLIDER_RIGHT, TOOL_TIP_0369, ICON_FX_SLIDER_BLOB,
            TOOL_TIP_0370, 7);
    master_slider_2 = create_slider(475, 428, 597, 428, VFX_BZ, 0, -100, 100, 0, vfx_master_slider_2_callback,
            ICON_FX_SLIDER_LEFT, TOOL_TIP_0371, ICON_FX_SLIDER_RIGHT, TOOL_TIP_0372, ICON_FX_SLIDER_BLOB,
            TOOL_TIP_0373, 7);

    vfx_param.vfx_order[0] = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->precidence[0];
    vfx_param.vfx_order[1] = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->precidence[1];
    vfx_param.vfx_order[2] = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->precidence[2];
    vfx_param.vfx_order[3] = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->precidence[3];
    vfx_edit_track = vfx_param.vfx_order[0];
    vfx_update_edit_track();

    vfx_param.vfx_length = vid_riff_ptr[vfx_riff_nr]->length;
    vfx_update_length();

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 10; j++) {
            vfx_param.vfx_option_expression[i][j] =
                    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].target_variable[slider2target(j)].expression_type;
            vfx_param.vfx_option_function[i][j] =
                    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].target_variable[slider2target(j)].function_nr;
            vfx_param.vfx_option_incr[i][j] =
                    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].target_variable[slider2target(j)].freq_add;
            vfx_param.vfx_option_value[i][j][0] =
                    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].slider_values[j].slider1
                    / vfx_constraint(3, i, j);
            vfx_param.vfx_option_value[i][j][1] =
                    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].slider_values[j].slider2
                    / vfx_constraint(7, i, j);
        }
    }
    vfx_option = 0;
    current_library = 6;
    vfx_layer_fx_flag = -1;
    vfx_update_option();

    for (i = 0; i < 4; i++) {
        vfx_param.vfx_layer_fx[i] = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].layer_fx_number;
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            vfx_param.vfx_fade_rgb[i][j].r =
                    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_colours[j].r;
            vfx_param.vfx_fade_rgb[i][j].g =
                    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_colours[j].g;
            vfx_param.vfx_fade_rgb[i][j].b =
                    effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_colours[j].b;
        }

        for (j = 0; j < 4; j++) {
            float fx;
            float fy;

            fx = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_envelope.points[j].offset;
            fx = fx / 1000.0f * 168.0f;
            fx += 431.0f;
            fy = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->proc_fx[i].fade_envelope.points[j].value;
            fy = fy / 128.0f * 36.0f;
            fy = 276.0f - fy;

            vfx_param.vfx_fade_xy[i][j].x = (int) fx;
            vfx_param.vfx_fade_xy[i][j].y = (int) fy;
        }
    }
    vfx_update_points();

    vfx_mute_track[0] = 0;
    vfx_mute_track[1] = 0;
    vfx_mute_track[2] = 0;
    vfx_mute_track[3] = 0;
    vfx_mute_track[4] = 0;
    vfx_update_mute_track();

    vfx_param.vfx_master_fx = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx.fx_nr;
    vfx_param.vfx_master_value[0] = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx.param_1;
    vfx_param.vfx_master_value[1] = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx.param_2;
    vfx_param.vfx_aspect = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx.screen_ratio;
    vfx_update_option();

    strcpy(vfx_param.vfx_name, vid_riff_ptr[vfx_riff_nr]->riff_name);
    set_scroll_name(vfx_param.vfx_name);
    set_title_click_action(vfx_rename);

    vfx_mode = 0;
    vfx_update_point = 0;
    vfx_bot_yoffset = 0;
    vfx_top_yoffset = 0;
    *controller1.OFFaccept_btn = 0;
    vfx_fade_selected = 0;

    set_library_palette(6, instrument_palette);
    set_library_click_action(6, vfx_library_click_action);
    set_palette_click_action(6, vfx_library_click_action);

    memcpy(&vfx_param_original, &vfx_param, sizeof(vfx_param_original));
}
