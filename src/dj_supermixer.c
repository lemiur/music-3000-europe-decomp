// dj_supermixer.c -- the DJ mixer: one or two players mix the parts of a finished song on six decks, 0 to 2 on the left
// and 3 to 5 on the right. A deck belongs to one of four groups. What is heard is deck x group x master, each in
// percent. A "pod" is the panel of a deck: three bars, a turning light and the list of the parts. All of it slides in
// and out of the screen, so most positions have an offset.

#include "common.h"

#define SCE_GS_ZBUF_1       0x4E    // a name of Sony's manuals

int temp_controller_config[9];
SPRITE_LIST_TEX *global_graph_icon[30];
DJ_GRAPH global_graph;
DJ_BUTTON_ARRAY dj_button_array;
DJ_DECK dj_decks[6];
DJ_DECK_GROUP dj_deck_group[2][4];
int dj_mode[2];
DJ_MASTER_SETTINGS dj_master_settings[2];
listbox_t *dj_tracks_listbox[6];
int riff_nr;
int opt_track_lb_offset;
int dj_slide;                                       // one of the values of the enum below
TRI_LIST_SMOOTH *pod_led_tri[6];
SPRITE_LIST_TEX *pod_led_icons[6][4];
const XYZ dj_decks_xyz[6] = {
    { 98, 23, 14000 },
    { 98, 181, 14000 },
    { 98, 339, 14000 },
    { 486, 23, 14000 },
    { 486, 181, 14000 },
    { 486, 339, 14000 }
};
const XYZ dj_deck_elements_xyz[3] = { { 2, 69, 14000 }, { 0, 0, 14000 }, { 42, 25, 14000 } };
const int big_link_x[4] = { 254, 290, 345, 381 };
const int big_link_y[4] = { 197, 232, 244, 256 };
const int big_link_2p_x[4] = { 244, 282, 354, 392 };
const int big_link_2p_y[6] = { 241, 275, 287, 299, 311, 323 };
const RGBAQ dj_group_colours[5] = {
    { 146, 72, 197, 255, 255 },
    { 33, 181, 58, 255, 255 },
    { 220, 205, 33, 255, 255 },
    { 220, 129, 18, 255, 255 },
    { 40, 223, 255, 255, 255 }
};
const DJ_BUTTON_ARRAY button_array[2] = {
    { { 239, 272, 14000 }, 33, 23, 4, 4, 128, 0 },
    { { 230, 327, 14000 }, 33, 23, 4, 9, 128, 146 }
};
static float pulse_counter[2] = { 0 };
float led_angle = 0.0f;
static int deck_x_offset[6] = { -30, -30, -30, 30, 30, 30 };
static int disc_offset[6] = { 0 };
static int disc_direction[6] = { 0 };               // the pod changes its disc: 1 moves left, 2 right, 0 stands still
const u_long g_nZOn = 0xA0001B0;                    // values of ZBUF_1: depth is written,
const u_long g_nZOff = 0x10A0001B0;                 // or not
// where each bar of the big graphs starts in global_graph_icon_info
const int starts[7] = {
    LARGE_VU_FILTER_L_1, LARGE_VU_VOLUME_L_1, LARGE_VU_EFFECTS_L_1,
    LARGE_VU_FILTER_R_1, LARGE_VU_VOLUME_R_1, LARGE_VU_EFFECTS_R_1, NUM_GRAPH_ELEMENTS
};

enum {
    OPEN_DJ = 0,                                    // the mixer comes in
    CLOSE_DJ = 1,                                   // it leaves for good
    SLIDE_OFF = 2,                                  // the players' part leaves
    SLIDE_ON = 3,                                   // it comes in
    NOT_SLIDING = 4
};

static int dj_button_repeat_counter[2];
static int dj_button_repeat_speed[2];
static int dj_button_repeat_acceleration[2];
static int dj_button_repeat_max_speed[2];
static int dj_cursor_repeat_counter[2];
static int dj_cursor_repeat_speed[2];
static int dj_cursor_repeat_acceleration[2];
static int dj_cursor_repeat_max_speed[2];
static int stick_y_repeat_counter[2];
static int stick_y_repeat_speed[2];
static int stick_y_repeat_acceleration[2];
static int stick_y_repeat_max_speed[2];
static int stick_x_repeat_counter[2];
static int stick_x_repeat_speed[2];
static int stick_x_repeat_acceleration[2];
static int stick_x_repeat_max_speed[2];
static int dj_player;                               // how many players: 1 or 2
static int current_deck[2];                         // each player's cursor: a deck, 6 the groups, 7 the master settings
static int current_group[2];                        // and the group it stands on, counted from the player's first
static PADDATA *controller[2];
static listbox_t *opt_tracks_listbox;
static int opt_icon_id[14];
static int icon_id_grid[4][6];
static int small_links_id[4][6];
static int big_links_id[4][6];
static int left_pod_icons_id[3][12];
static int right_pod_icons_id[3][12];
static int dj_icon_id[44];
static int two_player_icon_id[14];
static int one_player_icon_id[16];
static int dj_num_tracks;
static int old_offset[6];

/*
================
getdjsquare

For the lessons: where the button of group c1 and deck c2 is on the screen. c2 = 7 is the master button
================
*/
void getdjsquare(int c1, int c2, int *x, int *y)
{
    if (c2 >= 0 && c2 < 6) {
        *x = dj_button_array.xyz.x + c1 * (dj_button_array.button_width + dj_button_array.gap_x) + (c1 / 2) * 17;
        *y = dj_button_array.xyz.y + c2 * (dj_button_array.button_height + dj_button_array.gap_y);
        *x += 8;
        *y += 6;
    } else if (c2 == 7) {
        *x = one_player_info[ALL].x + 10;
        *y = one_player_info[ALL].y + 6;
    } else {
        scePrintf("Went wrong in getdjsquare\n");
    }
}

/*
================
djishere

For the lessons: whether the first player's cursor is on group x of deck y. Below the decks only y counts
================
*/
int djishere(int x, int y)
{
    int player = 0;

    if (y != current_deck[player]) {
        return 0;
    }
    if (y >= 0 && y < 6) {
        return x == current_group[player];
    }
    return 1;
}

/*
================
djmode
================
*/
int djmode(void)
{
    return dj_mode[0];
}

/*
================
slide_control

Moves the parts of the mixer into the screen or out of it, 10 lines a frame. The rows of g_fMixerOffset: 0 the screen
with the songs, 2 the top, 4 the part of one player, 5 that of two
================
*/
void slide_control(void)
{
    int slide_speed;
    int slide_off_to_top;
    int slide_off_to_bottom;
    int c1;

    slide_speed = 10;
    slide_off_to_top = -280;
    slide_off_to_bottom = 375;

    if (dj_slide == OPEN_DJ) {
        if (g_fMixerOffset[2][1] < 0.0f) {
            g_fMixerOffset[2][1] += slide_speed;
            if (g_fMixerOffset[2][1] >= 0.0f) {
                g_fMixerOffset[2][1] = 0.0f;
            }
            g_fMixerOffset[3][1] = g_fMixerOffset[2][1];
        } else if (g_fMixerOffset[0][1] > 0.0f) {
            g_fMixerOffset[0][1] -= slide_speed;
            if (g_fMixerOffset[0][1] <= 0.0f) {
                g_fMixerOffset[0][1] = 0.0f;
            }
            g_fMixerOffset[1][1] = g_fMixerOffset[0][1];
        } else {
            dj_slide = NOT_SLIDING;
        }
    } else if (dj_slide == CLOSE_DJ) {
        if (g_fMixerOffset[0][1] < slide_off_to_bottom) {
            g_fMixerOffset[0][1] += slide_speed;
            if (g_fMixerOffset[0][1] >= slide_off_to_bottom) {
                g_fMixerOffset[0][1] = slide_off_to_bottom;
            }
            g_fMixerOffset[1][1] = g_fMixerOffset[0][1];
        } else if (g_fMixerOffset[2][1] > slide_off_to_top) {
            g_fMixerOffset[2][1] -= slide_speed;
            if (g_fMixerOffset[2][1] <= slide_off_to_top) {
                g_fMixerOffset[2][1] = slide_off_to_top;
                scePrintf("end of super dj\n");
                if (tutorialmode) {
                    callback_lessonfinished();
                } else {
                    intro_init();
                }
            }
            g_fMixerOffset[3][1] = g_fMixerOffset[2][1];
        } else {
            dj_slide = NOT_SLIDING;
        }
    } else if (dj_slide == SLIDE_OFF) {
        if (dj_mode[0] == DJ_MODE_OPTIONS) {
            if (g_fMixerOffset[0][1] < slide_off_to_bottom) {
                g_fMixerOffset[0][1] += slide_speed;
                if (g_fMixerOffset[0][1] >= slide_off_to_bottom) {
                    g_fMixerOffset[0][1] = slide_off_to_bottom;
                    dj_mode[0] = DJ_MODE_MAIN_INIT;
                    dj_slide = SLIDE_ON;
                }
                g_fMixerOffset[1][1] = g_fMixerOffset[0][1];
            } else {
                dj_slide = NOT_SLIDING;
            }
        } else {
            if (g_fMixerOffset[dj_player == 1 ? 4 : 5][1] < slide_off_to_bottom) {
                g_fMixerOffset[dj_player == 1 ? 4 : 5][1] += slide_speed;
                if (g_fMixerOffset[dj_player == 1 ? 4 : 5][1] >= slide_off_to_bottom) {
                    g_fMixerOffset[dj_player == 1 ? 4 : 5][1] = slide_off_to_bottom;
                    destroy_player_console();
                    dj_mode[0] = DJ_MODE_OPTIONS;
                    dj_slide = SLIDE_ON;
                }
                g_fMixerOffset[1][1] = g_fMixerOffset[dj_player == 1 ? 4 : 5][1];
            } else {
                dj_slide = NOT_SLIDING;
            }
            for (c1 = 0; c1 < 6; c1++) {
                update_pod_offset(c1);
            }
        }
    } else if (dj_slide == SLIDE_ON) {
        if (dj_mode[0] == DJ_MODE_OPTIONS) {
            if (g_fMixerOffset[0][1] > 0.0f) {
                g_fMixerOffset[0][1] -= slide_speed;
                if (g_fMixerOffset[0][1] <= 0.0f) {
                    g_fMixerOffset[0][1] = 0.0f;
                }
                g_fMixerOffset[1][1] = g_fMixerOffset[0][1];
            } else {
                dj_slide = NOT_SLIDING;
            }
        } else {
            if (g_fMixerOffset[dj_player == 1 ? 4 : 5][1] > 0.0f) {
                g_fMixerOffset[dj_player == 1 ? 4 : 5][1] -= slide_speed;
                if (g_fMixerOffset[dj_player == 1 ? 4 : 5][1] <= 0.0f) {
                    g_fMixerOffset[dj_player == 1 ? 4 : 5][1] = 0.0f;
                    dj_slide = NOT_SLIDING;
                }
                g_fMixerOffset[1][1] = g_fMixerOffset[dj_player == 1 ? 4 : 5][1];
            } else {
                dj_slide = NOT_SLIDING;
            }
            for (c1 = 0; c1 < 6; c1++) {
                update_pod_offset(c1);
            }
        }
    }
}

/*
================
supermixer_loop

One frame of the mixer
================
*/
int supermixer_loop(void)
{
    int c1;
    VID_DRAW_EFFECTS draw_effects;

    FX_process_video_fx(0, -1, &draw_effects);
    draw_effects.z = 10;

    if (dj_mode[0] == DJ_MODE_OPTIONS_INIT) {
        memcpy(temp_controller_config, &options.triangle, sizeof(temp_controller_config));
        default_controller1();
        set_controller_buttons_from_options();

        dj_init_options();
        dj_mode[0] = DJ_MODE_OPTIONS;
    } else {
        slide_control();

        if (current_mode == 4) {
            process_global_graph_triangles(0, g_fMixerOffset[2][1]);

            if (dj_mode[0] == DJ_MODE_MAIN_INIT) {
                supermixer_mode_init_really();
                dj_mode[0] = DJ_MODE_MAIN;
            } else if (dj_mode[0] == DJ_MODE_OPTIONS) {
                render_main_top(0, g_fMixerOffset[2][1]);
                render_options(0, g_fMixerOffset[0][1]);
                render_dj_options();
                process_dj_option_buttons();
            } else {
                render_main_top(0, g_fMixerOffset[2][1]);
                render_player_console(0, g_fMixerOffset[dj_player == 1 ? 4 : 5][1]);
                if (message_active == 0) {
                    dj_joypad();
                }
                update_grid_colour();
                set_sound_driver_levels();
                for (c1 = 0; c1 < 6; c1++) {
                    render_pod(c1);
                }
            }

            if (vid_riff_ptr[riff_nr]) {
                Play_Video_IPU(vid_riff_ptr[riff_nr], riff_nr);
                Draw_Video(riff_nr, 0, &draw_effects, 0, 0, 640, 480, 0);
            }
        }
    }
    return 1;
}

/*
================
supermixer_mode_init
================
*/
int supermixer_mode_init(void)
{
    int c1;

    dj_mode[0] = DJ_MODE_OPTIONS_INIT;

    g_fMixerOffset[2][1] = -280.0f;
    g_fMixerOffset[3][1] = -280.0f;
    g_fMixerOffset[0][1] = 370.0f;
    g_fMixerOffset[1][1] = 370.0f;
    g_fMixerOffset[4][1] = 370.0f;
    g_fMixerOffset[5][1] = 370.0f;
    for (c1 = 0; c1 < 3; c1++) {
        g_fDiscOffset[c1][0] = -250.0f;
        g_fDiscOffset[c1 + 3][0] = 250.0f;

        g_fPodOffset[c1][0] = -250.0f;
        g_fPodOffset[c1 + 3][0] = 250.0f;
    }
    return 1;
}

/*
================
supermixer_mode_init_really

Sets up the mixer when the players have chosen a song: the icons, the settings, the song and the lists of the decks
================
*/
void supermixer_mode_init_really(void)
{
    int dj_num_selected_tracks;
    int c1;
    int c2;
    int player;
    char song_name[128];

    if (dj_player == 1) {
        g_nMixerMask = 30;
    } else {
        g_nMixerMask = 46;
    }

    dj_button_array = button_array[dj_player - 1];

    if (dj_player == 1) {
        for (c1 = 0; c1 < NUM_ONE_PLAYER_ELEMENTS; c1++) {
            one_player_icon_id[c1] = BF_IconPrint(one_player_info[c1].icon, 0, 0, 0,
                    one_player_info[c1].r | (one_player_info[c1].g << 8) | (one_player_info[c1].b << 16) | (128 << 24),
                    one_player_info[c1].mirror);
        }
    } else {
        for (c1 = 0; c1 < NUM_TWO_PLAYER_ELEMENTS; c1++) {
            two_player_icon_id[c1] = BF_IconPrint(two_player_info[c1].icon, 0, 0, 0,
                    two_player_info[c1].r | (two_player_info[c1].g << 8) | (two_player_info[c1].b << 16) | (128 << 24),
                    two_player_info[c1].mirror);
        }
    }

    for (player = 0; player < 2; player++) {
        dj_button_repeat_counter[player] = 0;
        dj_button_repeat_speed[player] = 15;
        dj_button_repeat_acceleration[player] = 2;
        dj_button_repeat_max_speed[player] = 1;
        dj_cursor_repeat_counter[player] = 0;
        dj_cursor_repeat_speed[player] = 15;
        dj_cursor_repeat_acceleration[player] = 2;
        dj_cursor_repeat_max_speed[player] = 1;
        stick_x_repeat_counter[player] = 0;
        stick_x_repeat_speed[player] = 15;
        stick_x_repeat_acceleration[player] = 2;
        stick_x_repeat_max_speed[player] = 1;
        stick_y_repeat_counter[player] = 0;
        stick_y_repeat_speed[player] = 15;
        stick_y_repeat_acceleration[player] = 2;
        stick_y_repeat_max_speed[player] = 1;

        for (c1 = 0; c1 < 4; c1++) {
            dj_deck_group[player][c1].playing = 0;
            dj_deck_group[player][c1].effects = 100;
            dj_deck_group[player][c1].low_pass_filter = 100;
            dj_deck_group[player][c1].volume_changed = 0;
        }

        dj_master_settings[player].volume = 75;
        dj_master_settings[player].effects = 100;
        dj_master_settings[player].low_pass_filter = 100;
    }

    for (c1 = 0; c1 < dj_player; c1++) {
        dj_move_cursor(c1);
    }

    if (dj_player == 1) {
        current_group[0] = 0;

        for (c1 = 0; c1 < 4; c1++) {
            for (c2 = 0; c2 < 6; c2++) {
                icon_id_grid[c1][c2] = BF_IconPrint(ICON_MIXER_BUTTON, 0, 0, 0,
                        dj_group_colours[4].r | (dj_group_colours[4].g << 8) | (dj_group_colours[4].b << 16)
                        | (128 << 24), 0);
                small_links_id[c1][c2] = BF_IconPrint(ICON_MIXER_SMALL_LINK_LINE, 0, 0, 0, 0x80FFDF28, 0);
            }
        }
    } else {
        current_group[0] = 0;
        // BUG: the groups of each player count from 0 (dj_move_cursor), so this is none of the second player's
        current_group[1] = 2;
        for (c1 = 0; c1 < 2; c1++) {
            for (c2 = 0; c2 < 6; c2++) {
                icon_id_grid[c1][c2] = BF_IconPrint(ICON_MIXER_BUTTON, 0, 0, 0,
                        dj_group_colours[4].r | (dj_group_colours[4].g << 8) | (dj_group_colours[4].b << 16)
                        | (128 << 24), 0);
                if (c2 != 0 && c2 != 3) {
                    small_links_id[c1][c2] = BF_IconPrint(ICON_MIXER_BIGLINKLINE, 0, 0, 0, 0x80FFDF28, 0);
                }
            }
        }
    }

    if (dj_player == 1) {
        for (c1 = 0; c1 < 4; c1++) {
            for (c2 = 0; c2 < 4; c2++) {
                big_links_id[c1][c2] = BF_IconPrint(ICON_MIXER_BIGLINKLINE, 0, 0, 0, 0x80FFDF28, 0);
            }
        }
    } else {
        for (c1 = 0; c1 < 4; c1++) {
            for (c2 = 0; c2 < 5; c2++) {
                big_links_id[c1][c2] = BF_IconPrint(ICON_MIXER_BIGLINKLINE, 0, 0, 0, 0x80FFDF28, 0);
            }
            big_links_id[c1][c2] = BF_IconPrint(ICON_MIXER_SMALL_LINK_LINE, 0, 0, 0, 0x80FFDF28, 0);
        }
    }

    for (player = 0; player < 2; player++) {
        for (current_deck[player] = 0; current_deck[player] < 6; current_deck[player]++) {
            dj_deck_group_update(player);
        }
        current_deck[player] = 7;
    }

    sprintf(song_name, "ee/dj_songs/%s", TL_Get(opt_tracks_listbox->pText,
            opt_tracks_listbox->nDispBase + opt_track_lb_offset)->Text);
    dj_initialise_sound(song_name);
    if (dj_player == 2) {
        int i;

        for (i = 0; i < 3; i++) {
            dj_decks[i].group = dj_decks[i].group % 2;
            // with two players the left decks use the first two groups, the right ones the other two
            dj_decks[i + 3].group = dj_decks[i + 3].group % 2 + 2;
        }
    }
    for (c1 = 0; c1 < 6; c1++) {
        if (dj_decks[c1].current_track != 16) {
            dj_set_deck_song(c1, dj_decks[c1].current_track);
        } else {
            dj_set_deck_song(c1, 0);
        }
        dj_set_deck_level(1, c1, 32767);
        dj_set_deck_level(2, c1, 32767);
        dj_set_deck_level(3, c1, 32767);
    }

    for (c2 = 0; c2 < 3; c2++) {
        for (c1 = 0; c1 < NUM_LEFT_POD_ELEMENTS; c1++) {
            if (c1 == POD_NUM_L) {
                left_pod_icons_id[c2][c1] = BF_IconPrint(c2 + left_pod_info[c1].icon, 0, 0, 0,
                        left_pod_info[c1].r | (left_pod_info[c1].g << 8) | (left_pod_info[c1].b << 16) | (128 << 24),
                        left_pod_info[c1].mirror);
                right_pod_icons_id[c2][c1] = BF_IconPrint(c2 + right_pod_info[c1].icon, 0, 0, 0,
                        right_pod_info[c1].r | (right_pod_info[c1].g << 8) | (right_pod_info[c1].b << 16) | (128 << 24),
                        right_pod_info[c1].mirror);
            } else {
                left_pod_icons_id[c2][c1] = BF_IconPrint(left_pod_info[c1].icon, 0, 0, 0,
                        left_pod_info[c1].r | (left_pod_info[c1].g << 8) | (left_pod_info[c1].b << 16) | (128 << 24),
                        left_pod_info[c1].mirror);
                right_pod_icons_id[c2][c1] = BF_IconPrint(right_pod_info[c1].icon, 0, 0, 0,
                        right_pod_info[c1].r | (right_pod_info[c1].g << 8) | (right_pod_info[c1].b << 16) | (128 << 24),
                        right_pod_info[c1].mirror);
            }
        }
    }

    dj_num_selected_tracks = dj_get_nr_song_names();
    for (c2 = 0; c2 < 6; c2++) {
        dj_decks[c2].xyz.x = dj_decks_xyz[c2].x;
        dj_decks[c2].xyz.y = dj_decks_xyz[c2].y;
        dj_decks[c2].xyz.z = dj_button_array.xyz.z;
        dj_decks[c2].playing = 0;

        dj_tracks_listbox[c2] = LB_Create(NULL, dj_decks[c2].xyz.x + dj_deck_elements_xyz[DJ_DECK_TRACK_XYZ].x
                + (c2 < 3 ? left_pod_info[POD_SELECTED_TRACK_L].x : right_pod_info[POD_SELECTED_TRACK_R].x),
                dj_decks[c2].xyz.y + dj_deck_elements_xyz[DJ_DECK_TRACK_XYZ].y, FONT_SIZE_NORM, 5, 0, 0, 14000);
        dj_tracks_listbox[c2]->nColour = 0x80808080;
        dj_tracks_listbox[c2]->nColour2 = 0x80FFFFFF;

        for (c1 = 0; c1 < dj_num_selected_tracks; c1++) {
            LB_AddText(dj_tracks_listbox[c2], dj_get_song_name(c1));
        }
        LB_AddText(dj_tracks_listbox[c2], language[LANG_DJ_DECK_OFF].string);

        dj_tracks_listbox[c2]->nOptions |= 0xC8;
        dj_tracks_listbox[c2]->nSize2 = FONT_SIZE_SMALLER;

        if (dj_decks[c2].current_track >= 2) {
            dj_tracks_listbox[c2]->nDispBase = dj_decks[c2].current_track - 2;
        } else {
            dj_tracks_listbox[c2]->nDispBase = dj_tracks_listbox[c2]->pText->nSize + (dj_decks[c2].current_track - 2);
        }
        LB_GetCentral(dj_tracks_listbox[c2])->bSelected = 1;
    }

    memset(old_offset, 0, sizeof(old_offset));
    memset(disc_offset, 0, sizeof(disc_offset));
    for (c1 = 0; c1 < 3; c1++) {
        deck_x_offset[c1] = -200;
        deck_x_offset[c1 + 3] = 200;
    }
    for (c1 = 0; c1 < 6; c1++) {
        init_pod_graph_triangles(c1);
        int_pod_leds(c1);
    }
}

/*
================
dj_deck_group_update

Shows which group the deck under the cursor belongs to: that button is not drawn
================
*/
void dj_deck_group_update(int player)
{
    int c1;

    for (c1 = 0; c1 < 4; c1++) {
        if (dj_decks[current_deck[player]].group == c1) {
            BF_IconEditRGBA(icon_id_grid[c1][current_deck[player]],
                    dj_group_colours[c1].r | (dj_group_colours[c1].g << 8) | (dj_group_colours[c1].b << 16)
                    | (0 << 24));
        } else {
            BF_IconEditRGBA(icon_id_grid[c1][current_deck[player]],
                    dj_group_colours[c1].r | (dj_group_colours[c1].g << 8) | (dj_group_colours[c1].b << 16)
                    | (128 << 24));
        }
    }
}

/*
================
dj_button_switch_deck_group

Puts the deck under the cursor into the group under the cursor
================
*/
void dj_button_switch_deck_group(int player)
{
    dj_decks[current_deck[player]].group = current_group[player] + player * 2;
    dj_deck_group_update(player);
}

/*
================
dj_message_box

The player really wants to leave the mixer
================
*/
void dj_message_box(void)
{
    callback_enddjslider();
    dj_slide = SLIDE_OFF;
    stop_all_channels();
    PS_stop_song();
}

/*
================
dj_joypad

The buttons of both players
================
*/
void dj_joypad(void)
{
    int saved_volume;
    onetext_t *temp_text_info;
    int player;

    for (player = 0; player < dj_player; player++) {
        if (new_button_pressed(player)) {
            dj_button_repeat_counter[player] = 0;
            dj_button_repeat_speed[player] = 15;
            dj_button_repeat_acceleration[player] = 2;
            dj_button_repeat_max_speed[player] = 1;

            dj_cursor_repeat_counter[player] = 0;
            dj_cursor_repeat_speed[player] = 15;
            dj_cursor_repeat_acceleration[player] = 2;
            dj_cursor_repeat_max_speed[player] = 1;
        }

        update_stick_repeat(player);

        if (dj_mode[player] == DJ_MODE_MAIN) {
            if (controller[player]->OFFTriangle) {
                if (dj_slide != SLIDE_OFF && dj_mode[0] == DJ_MODE_MAIN) {
                    Create_Message2(1, LANG_DJ_QUIT_ARE_YOU_SURE, 1, 1, 1, dj_message_box, NULL);
                    controller[player]->OFFTriangle = 0;
                }
            }

            if (*controller[player]->action_btn && current_deck[player] < 6
                    && callback_highlight(current_group[player], current_deck[player])) {
                dj_button_switch_deck_group(player);
            }

            if (controller[player]->Cross) {
                if (current_deck[player] < 6) {
                    dj_change_value(&dj_decks[current_deck[player]].volume, 0, 100, player);
                } else if (current_deck[player] == 6) {
                    if (dj_deck_group[player][current_group[player]].mute == -1) {
                        dj_change_value(&dj_deck_group[0][current_group[player] + player * 2].volume, 0, 100, player);
                    }
                } else {
                    dj_change_value(&dj_master_settings[player].volume, 0, 100, player);
                }
            }
            if (controller[player]->Circle) {
                if (current_deck[player] < 6) {
                    dj_change_value(&dj_decks[current_deck[player]].low_pass_filter, 0, 100, player);
                } else if (current_deck[player] == 6) {
                    dj_change_value(&dj_deck_group[0][current_group[player] + player * 2].low_pass_filter, 0,
                            100, player);
                } else {
                    dj_change_value(&dj_master_settings[player].low_pass_filter, 0, 100, player);
                }
            }
            if (controller[player]->Square) {
                if (current_deck[player] < 6) {
                    dj_change_value(&dj_decks[current_deck[player]].effects, 0, 100, player);
                } else if (current_deck[player] == 6) {
                    dj_change_value(&dj_deck_group[0][current_group[player] + player * 2].effects, 0, 100, player);
                } else {
                    dj_change_value(&dj_master_settings[player].effects, 0, 100, player);
                }
            }
            if ((controller[player]->Cross | controller[player]->Circle | controller[player]->Square) == 0) {
                dj_move_cursor(player);
            }

            if (controller[player]->ONSelect && current_deck[player] < 6) {
                dj_mode[player] = DJ_MODE_TRACK_SELECT;
            }

            if (controller[player]->ONL1) {
                dj_deck_group[0][DJ_L1_GROUP].volume_changed = 0;
            }
            if (controller[player]->ONL2) {
                dj_deck_group[0][DJ_L2_GROUP].volume_changed = 0;
            }
            if (controller[player]->ONR1) {
                dj_deck_group[0][DJ_R1_GROUP].volume_changed = 0;
            }
            if (controller[player]->ONR2) {
                dj_deck_group[0][DJ_R2_GROUP].volume_changed = 0;
            }

            if (player == 0) {
                if (controller[player]->L1) {
                    saved_volume = dj_deck_group[0][DJ_L1_GROUP].volume;
                    dj_change_value(&dj_deck_group[0][DJ_L1_GROUP].volume, 0, 100, player);
                    if (saved_volume != dj_deck_group[0][DJ_L1_GROUP].volume) {
                        dj_deck_group[0][DJ_L1_GROUP].volume_changed = 1;
                    }
                }
                if (controller[player]->L2) {
                    saved_volume = dj_deck_group[0][DJ_L2_GROUP].volume;
                    dj_change_value(&dj_deck_group[0][DJ_L2_GROUP].volume, 0, 100, player);
                    if (saved_volume != dj_deck_group[0][DJ_L2_GROUP].volume) {
                        dj_deck_group[0][DJ_L2_GROUP].volume_changed = 1;
                    }
                }
            }
            if (dj_player == 1 || player == 1) {
                if (controller[player]->R1) {
                    saved_volume = dj_deck_group[0][DJ_R1_GROUP].volume;
                    dj_change_value(&dj_deck_group[0][DJ_R1_GROUP].volume, 0, 100, player);
                    if (saved_volume != dj_deck_group[0][DJ_R1_GROUP].volume) {
                        dj_deck_group[0][DJ_R1_GROUP].volume_changed = 1;
                    }
                }
                if (controller[player]->R2) {
                    saved_volume = dj_deck_group[0][DJ_R2_GROUP].volume;
                    dj_change_value(&dj_deck_group[0][DJ_R2_GROUP].volume, 0, 100, player);
                    if (saved_volume != dj_deck_group[0][DJ_R2_GROUP].volume) {
                        dj_deck_group[0][DJ_R2_GROUP].volume_changed = 1;
                    }
                }
            }

            // a short press on the button of a group mutes it or lets it be heard again. mute keeps the volume, or -1
            if (player == 0) {
                if (controller[player]->OFFL1) {
                    if (dj_deck_group[0][DJ_L1_GROUP].volume_changed == 0) {
                        if (dj_deck_group[0][DJ_L1_GROUP].mute == -1) {
                            dj_deck_group[0][DJ_L1_GROUP].mute = dj_deck_group[0][DJ_L1_GROUP].volume;
                        } else {
                            dj_deck_group[0][DJ_L1_GROUP].mute = -1;
                        }
                    }
                }
                if (controller[player]->OFFL2) {
                    if (dj_deck_group[0][DJ_L2_GROUP].volume_changed == 0) {
                        if (dj_deck_group[0][DJ_L2_GROUP].mute == -1) {
                            dj_deck_group[0][DJ_L2_GROUP].mute = dj_deck_group[0][DJ_L2_GROUP].volume;
                        } else {
                            dj_deck_group[player][DJ_L2_GROUP].mute = -1;
                        }
                    }
                }
            }
            if (dj_player == 1 || player == 1) {
                if (controller[player]->OFFR1) {
                    if (dj_deck_group[0][DJ_R1_GROUP].volume_changed == 0) {
                        if (dj_deck_group[0][DJ_R1_GROUP].mute == -1) {
                            dj_deck_group[0][DJ_R1_GROUP].mute = dj_deck_group[0][DJ_R1_GROUP].volume;
                        } else {
                            dj_deck_group[0][DJ_R1_GROUP].mute = -1;
                        }
                    }
                }
                if (controller[player]->OFFR2) {
                    if (dj_deck_group[0][DJ_R2_GROUP].volume_changed == 0) {
                        if (dj_deck_group[0][DJ_R2_GROUP].mute == -1) {
                            dj_deck_group[0][DJ_R2_GROUP].mute = dj_deck_group[0][DJ_R2_GROUP].volume;
                        } else {
                            dj_deck_group[0][DJ_R2_GROUP].mute = -1;
                        }
                    }
                }
            }
        } else {
            if (current_deck[player] < 6) {
                if (dj_mode[player] == DJ_MODE_TRACK_SELECT) {
                    temp_text_info = LB_GetCentral(dj_tracks_listbox[current_deck[player]]);
                    temp_text_info->bSelected = 0;
                    if (controller[player]->Up) {
                        if (button_repeat(&dj_button_repeat_counter[player], &dj_button_repeat_speed[player],
                                &dj_button_repeat_acceleration[player], &dj_button_repeat_max_speed[player])) {
                            LB_ScrollPrev(dj_tracks_listbox[current_deck[player]]);
                            disc_direction[current_deck[player]] = current_deck[player] < 3 ? 1 : 2;
                        }
                    }
                    if (controller[player]->Down) {
                        if (button_repeat(&dj_button_repeat_counter[player], &dj_button_repeat_speed[player],
                                &dj_button_repeat_acceleration[player], &dj_button_repeat_max_speed[player])) {
                            LB_ScrollNext(dj_tracks_listbox[current_deck[player]]);
                            disc_direction[current_deck[player]] = current_deck[player] < 3 ? 1 : 2;
                        }
                    }
                    temp_text_info = LB_GetCentral(dj_tracks_listbox[current_deck[player]]);
                    temp_text_info->bSelected = 1;
                    dj_decks[current_deck[player]].current_track = temp_text_info->nIdx;
                    if (controller[player]->ONCross || controller[player]->ONSelect || controller[player]->ONTriangle) {
                        scePrintf("Selected track %d\n", dj_decks[current_deck[player]].current_track);
                        if (callback_decktrack(dj_decks[current_deck[player]].current_track)) {
                            dj_mode[player] = DJ_MODE_MAIN;
                        }
                    }
                } else if (dj_mode[player] == DJ_MODE_CHANGE_VOLUME) {
                    dj_change_value(&dj_decks[current_deck[player]].volume, 0, 100, player);
                } else if (dj_mode[player] == DJ_MODE_CHANGE_EFFECTS) {
                    dj_change_value(&dj_decks[current_deck[player]].effects, 0, 100, player);
                } else if (dj_mode[player] == DJ_MODE_CHANGE_FILTER) {
                    dj_change_value(&dj_decks[current_deck[player]].low_pass_filter, 0, 100, player);
                }
            } else if (current_deck[player] == 6) {
                if (dj_mode[player] == DJ_MODE_CHANGE_VOLUME) {
                    dj_change_value(&dj_deck_group[player][current_group[player]].volume, 0, 100, player);
                } else if (dj_mode[player] == DJ_MODE_CHANGE_EFFECTS) {
                    dj_change_value(&dj_deck_group[player][current_group[player]].effects, 0, 100, player);
                } else if (dj_mode[player] == DJ_MODE_CHANGE_FILTER) {
                    dj_change_value(&dj_deck_group[player][current_group[player]].low_pass_filter, 0, 100, player);
                }
            } else {
                if (dj_mode[player] == DJ_MODE_CHANGE_VOLUME) {
                    dj_change_value(&dj_master_settings[player].volume, 0, 100, player);
                } else if (dj_mode[player] == DJ_MODE_CHANGE_EFFECTS) {
                    dj_change_value(&dj_master_settings[player].effects, 0, 100, player);
                } else if (dj_mode[player] == DJ_MODE_CHANGE_FILTER) {
                    dj_change_value(&dj_master_settings[player].low_pass_filter, 0, 100, player);
                }
            }
        }
    }
}

/*
================
dj_change_value

Adds to a setting while up is held, and subtracts while down is held. The harder the press, the faster
================
*/
void dj_change_value(int *value, int min, int max, int player)
{
    if (controller[player]->Up) {
        *value += controller[player]->Up / 25;
        if (*value > max) {
            *value = max;
        }
    }
    if (controller[player]->Down) {
        *value -= controller[player]->Down / 25;
        if (*value < min) {
            *value = min;
        }
    }
}

/*
================
supermixer_close
================
*/
int supermixer_close(void)
{
    destroy_options();

    delete_video(vid_riff_ptr[riff_nr]->video_index, 0);
    delete_video_riff(riff_nr, 0);

    destroy_global_graph();

    memcpy(&options.triangle, temp_controller_config, sizeof(temp_controller_config));
    set_controller_buttons_from_options();

    dj_mode[0] = DJ_MODE_OPTIONS_INIT;
    reenstate_pointer();
    return 1;
}

/*
================
button_repeat

Whether a button that is held counts as pressed again in this frame. The pauses get shorter
================
*/
int button_repeat(int *repeat_counter, int *speed, int *acceleration, int *max_speed)
{
    int repeat = 0;

    if (*repeat_counter % *speed == 0) {
        *speed -= *acceleration;
        if (*speed < *max_speed) {
            *speed = *max_speed;
        }
        repeat = 1;
        *repeat_counter = 0;
    }
    (*repeat_counter)++;

    return repeat;
}

/*
================
new_button_pressed
================
*/
int new_button_pressed(int player)
{
    u_int *pad_on;
    int c1;

    pad_on = &controller[player]->ONLeft;
    for (c1 = 0; &pad_on[c1] < &controller[player]->OFFLeft; c1++) {
        if (pad_on[c1]) {
            return 1;
        }
    }
    return 0;
}

/*
================
dj_move_cursor

Moves the cursor of a player with the stick
================
*/
void dj_move_cursor(int player)
{
    if (*controller[player]->pointer_y < 78 && button_repeat(&stick_y_repeat_counter[player],
            &stick_y_repeat_speed[player], &stick_y_repeat_acceleration[player], &stick_y_repeat_max_speed[player])) {
        if (dj_player == 1) {
            if (current_deck[player] == player * 3) {
                current_deck[player] = 6;
            } else if (current_deck[player] == 6) {
                current_deck[player] = 7;
            } else if (current_deck[player] != 7) {
                current_deck[player]--;
            }
        } else {
            if (current_deck[player] == player * 3) {
                current_deck[player] = 6;
            } else if (current_deck[player] == 6) {
                current_deck[player] = 7;
            } else if (current_deck[player] > player * 3 && current_deck[player] < 6) {
                current_deck[player]--;
            }
        }
    }
    if (*controller[player]->pointer_y > 178 && button_repeat(&stick_y_repeat_counter[player],
            &stick_y_repeat_speed[player], &stick_y_repeat_acceleration[player], &stick_y_repeat_max_speed[player])) {
        if (dj_player == 1) {
            if (current_deck[player] == 7) {
                current_deck[player] = 6;
            } else if (current_deck[player] == 6) {
                current_deck[player] = 0;
            } else if (current_deck[player] < 5) {
                current_deck[player]++;
            }
        } else {
            if (current_deck[player] == 7) {
                current_deck[player] = 6;
            } else if (current_deck[player] == 6) {
                current_deck[player] = player * 3;
            } else if (current_deck[player] + 1 < player * 3 + 3) {
                current_deck[player]++;
            }
        }
    }
    if (current_deck[player] != 7) {
        if (*controller[player]->pointer_x < 78 && button_repeat(&stick_x_repeat_counter[player],
                &stick_x_repeat_speed[player], &stick_x_repeat_acceleration[player],
                &stick_x_repeat_max_speed[player])) {
            if (current_group[player] > 0) {
                current_group[player]--;
            }
        }
        if (*controller[player]->pointer_x > 178 && button_repeat(&stick_x_repeat_counter[player],
                &stick_x_repeat_speed[player], &stick_x_repeat_acceleration[player],
                &stick_x_repeat_max_speed[player])) {
            if (current_group[player] < 3 - (dj_player - 1) * 2) {
                current_group[player]++;
            }
        }
    }
}

/*
================
dj_can_close
================
*/
int dj_can_close(void)
{
    return 1;
}

/*
================
get_actual_volume
================
*/
int get_actual_volume(int deck, int player)
{
    return get_actual(dj_decks[deck].volume, dj_deck_group[0][dj_decks[deck].group].volume,
            dj_master_settings[player].volume);
}

/*
================
get_actual_effects
================
*/
int get_actual_effects(int deck, int player)
{
    return get_actual(dj_decks[deck].effects, dj_deck_group[0][dj_decks[deck].group].effects,
            dj_master_settings[player].effects);
}

/*
================
get_actual_filter
================
*/
int get_actual_filter(int deck, int player)
{
    return get_actual(dj_decks[deck].low_pass_filter, dj_deck_group[0][dj_decks[deck].group].low_pass_filter,
            dj_master_settings[player].low_pass_filter);
}

/*
================
get_actual

Multiplies three percentages
================
*/
int get_actual(int deck, int group, int master)
{
    return deck / 100.0f * group / 100.0f * master;
}

/*
================
set_sound_driver_levels

Hands the settings of all decks to the sound driver
================
*/
void set_sound_driver_levels(void)
{
    int i;
    int player;
    static int deck_track[6];

    for (i = 0; i < 6; i++) {
        dj_decks[i].actual_volume = get_actual_volume(i, i < 3 ? 0 : dj_player - 1);
        dj_decks[i].actual_low_pass_filter = get_actual_filter(i, i < 3 ? 0 : dj_player - 1);
        dj_decks[i].actual_effects = get_actual_effects(i, i < 3 ? 0 : dj_player - 1);

        if (dj_deck_group[0][dj_decks[i].group].mute != -1) {
            dj_set_deck_level(2, i, -1);
            dj_set_deck_level(3, i, -1);
        } else {
            dj_set_deck_level(2, i, dj_decks[i].actual_low_pass_filter * 327);
            dj_set_deck_level(3, i, dj_decks[i].actual_effects * 327);
        }

        player = 0;
        if (dj_player == 2) {
            player = i < 3 ? 0 : 1;
        }
        // while a player chooses a part for the deck, the old one plays on
        if (current_deck[player] != i || dj_mode[player] != DJ_MODE_TRACK_SELECT) {
            deck_track[i] = dj_decks[i].current_track;
            if (deck_track[i] != 16) {
                dj_set_deck_song(i, deck_track[i]);
            } else {
                dj_set_deck_song(i, 0);
            }
        }
        if (deck_track[i] != 16) {
            dj_set_deck_level(1, i, dj_deck_group[0][dj_decks[i].group].mute == -1
                    ? dj_decks[i].actual_volume * 327 : -1);
        } else {
            dj_set_deck_level(1, i, -1);
        }
    }
}

/*
================
update_stick_repeat

Starts the pauses of button_repeat again when the stick is let go
================
*/
void update_stick_repeat(int player)
{
    if (*controller[player]->pointer_y > 78 && *controller[player]->pointer_y < 178) {
        stick_y_repeat_counter[player] = 0;
        stick_y_repeat_speed[player] = 15;
        stick_y_repeat_acceleration[player] = 2;
        stick_y_repeat_max_speed[player] = 1;
    }
    if (*controller[player]->pointer_x > 78 && *controller[player]->pointer_x < 178) {
        stick_x_repeat_counter[player] = 0;
        stick_x_repeat_speed[player] = 15;
        stick_x_repeat_acceleration[player] = 2;
        stick_x_repeat_max_speed[player] = 1;
    }
}

/*
================
new_pulse_cursor

The colour of the cursor in this frame. It starts dark when the cursor has moved
================
*/
RGBAQ new_pulse_cursor(int player, int base_r, int base_g, int base_b)
{
    static RGBAQ rgb;
    static int saved_deck[2];
    static int saved_group[2];

    if (saved_deck[player] != current_deck[player] || saved_group[player] != current_group[player]) {
        pulse_counter[player] = -1.75f;
    } else {
        pulse_counter[player] += 0.1f;
    }
    saved_deck[player] = current_deck[player];
    saved_group[player] = current_group[player];

    rgb = pulse_it(player, base_r, base_g, base_b);

    return rgb;
}

/*
================
pulse_it

Makes a colour lighter and darker in turn: between a half and all of it
================
*/
RGBAQ pulse_it(int player, int base_r, int base_g, int base_b)
{
    static RGBAQ rgb;

    rgb.r = sinf(pulse_counter[player]) * (base_r * 0.25f) + base_r * 0.75f;
    rgb.g = sinf(pulse_counter[player]) * (base_g * 0.25f) + base_g * 0.75f;
    rgb.b = sinf(pulse_counter[player]) * (base_b * 0.25f) + base_b * 0.75f;

    return rgb;
}

/*
================
update_grid_colour

Colours all buttons and cursors
================
*/
void update_grid_colour(void)
{
    int c1;
    int c2;
    int player;
    RGBAQ rgb;
    int group;

    for (c1 = 0; c1 < 4 - (dj_player - 1) * 2; c1++) {
        for (c2 = 0; c2 < 6; c2++) {
            BF_IconEditRGBA(icon_id_grid[c1][c2], dj_group_colours[4].r | (dj_group_colours[4].g << 8)
                    | (dj_group_colours[4].b << 16) | ((dj_deck_group[0][((dj_player - 1) << 1) * (c2 / 3) + c1].mute
                    == -1 ? 128 : 64) << 24));

            BF_IconEditIcon(icon_id_grid[c1][c2], ICON_MIXER_BUTTON);
        }
    }
    if (dj_player == 1) {
        BF_IconEditRGBA(one_player_icon_id[ALL], one_player_info[ALL].r | (one_player_info[ALL].g << 8)
                | (one_player_info[ALL].b << 16) | (128 << 24));
    } else {
        for (player = 0; player < dj_player; player++) {
            BF_IconEditRGBA(two_player_icon_id[player + ALL_P1],
                    two_player_info[player + ALL_P1].r | (two_player_info[player + ALL_P1].g << 8)
                    | (two_player_info[player + ALL_P1].b << 16) | (128 << 24));
        }
    }
    for (c1 = 0; c1 < 4; c1++) {
        if (dj_player == 1) {
            BF_IconEditRGBA(one_player_icon_id[c1], dj_group_colours[c1].r | (dj_group_colours[c1].g << 8)
                    | (dj_group_colours[c1].b << 16) | ((dj_deck_group[0][c1].mute != -1 ? 64 : 128) << 24));
        } else {
            BF_IconEditRGBA(two_player_icon_id[c1], dj_group_colours[c1].r | (dj_group_colours[c1].g << 8)
                    | (dj_group_colours[c1].b << 16) | ((dj_deck_group[0][c1].mute != -1 ? 64 : 128) << 24));
        }
    }
    for (c1 = 0; c1 < 6; c1++) {
        group = dj_decks[c1].group;

        BF_IconEditRGBA(icon_id_grid[dj_player == 1 ? group % 4 : group % 2][c1],
                dj_group_colours[group].r | (dj_group_colours[group].g << 8) | (dj_group_colours[group].b << 16)
                | ((dj_deck_group[0][dj_decks[c1].group].mute == -1 ? 128 : 64) << 24));

        BF_IconEditIcon(icon_id_grid[dj_player == 1 ? group % 4 : group % 2][c1], ICON_MIXER_BUTTON1 + c1);
    }
    for (c1 = 0; c1 < 16; c1++) {
        BF_IconEditRGBA(dj_icon_id[c1 + FILTER_L], dj_icon_info[c1 + FILTER_L].r | (dj_icon_info[c1 + FILTER_L].g << 8)
                | (dj_icon_info[c1 + FILTER_L].b << 16) | (128 << 24));
    }

    for (player = 0; player < dj_player; player++) {
        if (current_deck[player] < 6) {
            if (dj_decks[current_deck[player]].group == current_group[player] + player * 2) {
                rgb = new_pulse_cursor(player, dj_group_colours[dj_decks[current_deck[player]].group].r,
                        dj_group_colours[dj_decks[current_deck[player]].group].g,
                        dj_group_colours[dj_decks[current_deck[player]].group].b);
            } else {
                rgb = new_pulse_cursor(player, dj_group_colours[4].r, dj_group_colours[4].g, dj_group_colours[4].b);
            }
            BF_IconEditRGBA(icon_id_grid[current_group[player]][current_deck[player]],
                    rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
        } else if (current_deck[player] == 6) {
            rgb = new_pulse_cursor(player, dj_group_colours[current_group[player]].r,
                    dj_group_colours[current_group[player]].g, dj_group_colours[current_group[player]].b);
            BF_IconEditRGBA(dj_player == 1 ? one_player_icon_id[current_group[player]]
                    : two_player_icon_id[current_group[player] + player * 2],
                    rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
        } else {
            rgb = new_pulse_cursor(player, one_player_info[ALL].r, one_player_info[ALL].g, one_player_info[ALL].b);
            BF_IconEditRGBA(dj_player == 1 ? one_player_icon_id[ALL] : two_player_icon_id[player + ALL_P1],
                    rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
        }

        if (controller[player]->Cross) {
            rgb = pulse_it(0, dj_icon_info[CROSS_BUTTON].r, dj_icon_info[CROSS_BUTTON].g, dj_icon_info[CROSS_BUTTON].b);
            BF_IconEditRGBA(dj_icon_id[player * 3 + CROSS_BUTTON], rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
            if (dj_player == 1) {
                BF_IconEditRGBA(dj_icon_id[CROSS_BUTTON_R], rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
            }
        }
        if (controller[player]->Circle) {
            rgb = pulse_it(0, dj_icon_info[CIRCLE_BUTTON].r, dj_icon_info[CIRCLE_BUTTON].g,
                    dj_icon_info[CIRCLE_BUTTON].b);
            BF_IconEditRGBA(dj_icon_id[player * 3 + CIRCLE_BUTTON], rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
            if (dj_player == 1) {
                BF_IconEditRGBA(dj_icon_id[CIRCLE_BUTTON_R], rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
            }
        }
        if (controller[player]->Square) {
            rgb = pulse_it(0, dj_icon_info[SQUARE_BUTTON].r, dj_icon_info[SQUARE_BUTTON].g,
                    dj_icon_info[SQUARE_BUTTON].b);
            BF_IconEditRGBA(dj_icon_id[player * 3 + SQUARE_BUTTON], rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
            if (dj_player == 1) {
                BF_IconEditRGBA(dj_icon_id[SQUARE_BUTTON_R], rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
            }
        }
    }
}

/*
================
redraw_track_cursor_and_group_maker

Colours two icons of a pod: the frame round the chosen part, and the light of the group
================
*/
void redraw_track_cursor_and_group_maker(int deck)
{
    int player;
    RGBAQ rgb = { 40, 223, 255 };

    for (player = 0; player < dj_player; player++) {
        if (deck == current_deck[player]) {
            if (dj_mode[player] == DJ_MODE_TRACK_SELECT) {
                rgb = pulse_it(player, rgb.r, rgb.g, rgb.b);
            }
        }
    }
    BF_IconEditRGBA(deck < 3 ? left_pod_icons_id[deck][POD_SELECTED_TRACK_L]
            : right_pod_icons_id[deck - 3][POD_SELECTED_TRACK_R], rgb.r | (rgb.g << 8) | (rgb.b << 16) | (64 << 24));

    rgb = dj_group_colours[dj_decks[deck].group];

    BF_IconEditRGBA(deck < 3 ? left_pod_icons_id[deck][POD_LIGHT_L] : right_pod_icons_id[deck - 3][POD_LIGHT_R],
            rgb.r | (rgb.g << 8) | (rgb.b << 16) | (128 << 24));
}

/*
================
init_global_graph_triangles

Makes the big graphs at the top: per setting a triangle that covers the empty part of the bar, on both sides
================
*/
void init_global_graph_triangles(int x_offset, int y_offset)
{
    TRI_LIST *pTris[6];
    int c1;
    int c2;
    int x;
    int y;
    int end;

    for (c1 = 0; c1 < 3; c1++) {
        pTris[c1] = create_tri_list(1);
        pTris[c1 + 3] = create_tri_list(1);

        global_graph.tris[c1] = pTris[c1];
        global_graph.tris[c1 + 3] = pTris[c1 + 3];

        *(int *) &pTris[c1]->tri_set->tri_list[0].rgb = 0x60000000;
        *(int *) &pTris[c1 + 3]->tri_set->tri_list[0].rgb = 0x60000000;

        x = x_offset + global_graph_icon_info[LARGE_VU_FILTER_L_1].x;
        y = y_offset + global_graph_icon_info[LARGE_VU_FILTER_L_1].y;

        pTris[c1]->tri_set->tri_list[0].xyz1.x = ((x + 106) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[0].xyz1.y = ((y + 20) << 4) + 28672;
        pTris[c1]->tri_set->tri_list[0].xyz1.z = 14005 - c1 * 1000;

        pTris[c1]->tri_set->tri_list[0].xyz2.x = ((x - 39) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[0].xyz2.y = ((y + 20) << 4) + 28672;
        pTris[c1]->tri_set->tri_list[0].xyz2.z = 14005 - c1 * 1000;

        pTris[c1]->tri_set->tri_list[0].xyz3.x = ((x + 106) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[0].xyz3.y = ((y - 125) << 4) + 28672;
        pTris[c1]->tri_set->tri_list[0].xyz3.z = 14005 - c1 * 1000;

        x = x_offset + global_graph_icon_info[LARGE_VU_FILTER_R_1].x;
        y = y_offset + global_graph_icon_info[LARGE_VU_FILTER_L_1].y;

        pTris[c1 + 3]->tri_set->tri_list[0].xyz1.x = ((x - 87) << 4) + 27648;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz1.y = ((y + 20) << 4) + 28672;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz1.z = 14005 - c1 * 1000;

        pTris[c1 + 3]->tri_set->tri_list[0].xyz2.x = ((x + 58) << 4) + 27648;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y = ((y + 20) << 4) + 28672;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz2.z = 14005 - c1 * 1000;

        pTris[c1 + 3]->tri_set->tri_list[0].xyz3.x = ((x - 87) << 4) + 27648;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz3.y = ((y - 125) << 4) + 28672;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz3.z = 14005 - c1 * 1000;
    }

    for (c1 = 0; c1 < 3; c1++) {
        int start;    // our name

        start = starts[c1];
        end = starts[c1 + 1];
        for (c2 = start; c2 < end; c2++) {
            global_graph_icon[c2] = BF_IconPrintUnManaged(global_graph_icon_info[c2].icon,
                    x_offset + global_graph_icon_info[c2].x, y_offset + global_graph_icon_info[c2].y, 14000 - c1 * 1000,
                    global_graph_icon_info[c2].r | (global_graph_icon_info[c2].g << 8)
                    | (global_graph_icon_info[c2].b << 16) | (128 << 24), global_graph_icon_info[c2].mirror);
        }

        start = starts[c1 + 3];
        end = starts[c1 + 4];
        for (c2 = start; c2 < end; c2++) {
            global_graph_icon[c2] = BF_IconPrintUnManaged(global_graph_icon_info[c2].icon,
                    x_offset + global_graph_icon_info[c2].x, y_offset + global_graph_icon_info[c2].y, 14000 - c1 * 1000,
                    global_graph_icon_info[c2].r | (global_graph_icon_info[c2].g << 8)
                    | (global_graph_icon_info[c2].b << 16) | (128 << 24), global_graph_icon_info[c2].mirror);
        }
    }
}

/*
================
process_global_graph_triangles

Draws the big graphs. They show what the cursors stand on
================
*/
void process_global_graph_triangles(int x_offset, int y_offset)
{
    TRI_LIST *pTris[6];
    float fRatio[3];
    int x;
    int y;
    int end;
    int c1;
    int c2;
    int player;

    for (player = 0; player < dj_player; player++) {
        if (current_deck[player] == 7) {
            global_graph.value[player * 3 + DJ_BAR_FILTER] = &dj_master_settings[player].low_pass_filter;
            global_graph.value[player * 3 + DJ_BAR_VOLUME] = &dj_master_settings[player].volume;
            global_graph.value[player * 3 + DJ_BAR_EFFECTS] = &dj_master_settings[player].effects;
        } else if (current_deck[player] < 6) {
            global_graph.value[player * 3 + DJ_BAR_FILTER] = &dj_decks[current_deck[player]].low_pass_filter;
            global_graph.value[player * 3 + DJ_BAR_VOLUME] = &dj_decks[current_deck[player]].volume;
            global_graph.value[player * 3 + DJ_BAR_EFFECTS] = &dj_decks[current_deck[player]].effects;
        } else {
            global_graph.value[player * 3 + DJ_BAR_FILTER] = &dj_deck_group[0][current_group[player] + player
                    * 2].low_pass_filter;
            global_graph.value[player * 3 + DJ_BAR_VOLUME] = &dj_deck_group[0][current_group[player]
                    + player * 2].volume;
            global_graph.value[player * 3 + DJ_BAR_EFFECTS] = &dj_deck_group[0][current_group[player] + player
                    * 2].effects;
        }
    }

    for (c1 = 0; c1 < 3; c1++) {
        int start;    // our name

        pTris[c1] = global_graph.tris[c1];
        pTris[c1 + 3] = global_graph.tris[c1 + 3];

        x = x_offset + global_graph_icon_info[LARGE_VU_FILTER_L_1].x;
        y = y_offset + global_graph_icon_info[LARGE_VU_FILTER_L_1].y;
        fRatio[c1] = *global_graph.value[c1] / 100.0f;

        pTris[c1]->tri_set->tri_list[0].xyz1.x = ((x + 106) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[0].xyz1.y = ((y + 20) << 4) + 28672;

        // BUG: x and y have the offsets already. Added here they count in sixteenths of a dot, so the corner is off by
        // up to 17 dots while the mixer slides
        pTris[c1]->tri_set->tri_list[0].xyz2.x = ((x - 39) << 4) + 27648 + fRatio[c1] * 2320.0f + x_offset;
        pTris[c1]->tri_set->tri_list[0].xyz2.y = ((y + 20) << 4) + 28672 - fRatio[c1] * 2320.0f + y_offset;
        pTris[c1]->tri_set->tri_list[0].xyz2.y = pTris[c1]->tri_set->tri_list[0].xyz2.y;

        pTris[c1]->tri_set->tri_list[0].xyz3.x = ((x + 106) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[0].xyz3.y = ((y - 125) << 4) + 28672;

        x = x_offset + global_graph_icon_info[LARGE_VU_FILTER_R_1].x;
        y = y_offset + global_graph_icon_info[LARGE_VU_FILTER_L_1].y;
        fRatio[c1] = *global_graph.value[c1 + (dj_player - 1) * 3] / 100.0f;

        pTris[c1 + 3]->tri_set->tri_list[0].xyz1.x = ((x - 87) << 4) + 27648;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz1.y = ((y + 20) << 4) + 28672;

        pTris[c1 + 3]->tri_set->tri_list[0].xyz2.x = ((x + 58) << 4) + 27648 - fRatio[c1] * 2320.0f + x_offset;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y = ((y + 20) << 4) + 28672 - fRatio[c1] * 2320.0f + y_offset;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y = pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y;

        pTris[c1 + 3]->tri_set->tri_list[0].xyz3.x = ((x - 87) << 4) + 27648;
        pTris[c1 + 3]->tri_set->tri_list[0].xyz3.y = ((y - 125) << 4) + 28672;

        start = starts[c1];
        end = starts[c1 + 1];
        for (c2 = start; c2 < end; c2++) {
            int nHeight = global_graph_icon[c2]->sprite_set->sprite_list[0].uv2.v
                    - (global_graph_icon[c2]->sprite_set->sprite_list[0].uv1.v + 16);

            global_graph_icon[c2]->sprite_set->sprite_list[0].xyz1.y = ((global_graph_icon_info[c2].y + y_offset) << 4)
                    + 28672;
            global_graph_icon[c2]->sprite_set->sprite_list[0].xyz2.y =
                    global_graph_icon[c2]->sprite_set->sprite_list[0].xyz1.y + nHeight;

            global_graph_icon[c2]->sprite_set->sprite_list[0].xyz1.y =
                    global_graph_icon[c2]->sprite_set->sprite_list[0].xyz1.y;
            global_graph_icon[c2]->sprite_set->sprite_list[0].xyz2.y =
                    global_graph_icon[c2]->sprite_set->sprite_list[0].xyz2.y;

            render_sprite_list_tex(global_graph_icon[c2]);
        }
        start = starts[c1 + 3];
        end = starts[c1 + 4];
        for (c2 = start; c2 < end; c2++) {
            int nHeight = global_graph_icon[c2]->sprite_set->sprite_list[0].uv2.v
                    - (global_graph_icon[c2]->sprite_set->sprite_list[0].uv1.v + 16);

            global_graph_icon[c2]->sprite_set->sprite_list[0].xyz1.y = ((global_graph_icon_info[c2].y + y_offset) << 4)
                    + 28672;
            global_graph_icon[c2]->sprite_set->sprite_list[0].xyz2.y =
                    global_graph_icon[c2]->sprite_set->sprite_list[0].xyz1.y + nHeight;

            global_graph_icon[c2]->sprite_set->sprite_list[0].xyz1.y =
                    global_graph_icon[c2]->sprite_set->sprite_list[0].xyz1.y;
            global_graph_icon[c2]->sprite_set->sprite_list[0].xyz2.y =
                    global_graph_icon[c2]->sprite_set->sprite_list[0].xyz2.y;

            render_sprite_list_tex(global_graph_icon[c2]);
        }

        SetGsRegister(SCE_GS_ZBUF_1, g_nZOff);
        render_tri_list(pTris[c1]);
        render_tri_list(pTris[c1 + 3]);
        SetGsRegister(SCE_GS_ZBUF_1, g_nZOn);
    }
}

/*
================
destroy_global_graph
================
*/
void destroy_global_graph(void)
{
    int c1;
    int c2;
    int end;

    for (c1 = 0; c1 < 3; c1++) {
        int start;    // our name

        start = starts[c1];
        end = starts[c1 + 1];
        for (c2 = start; c2 < end; c2++) {
            free_sprite_list_tex(global_graph_icon[c2]);
        }
        start = starts[c1 + 3];
        end = starts[c1 + 4];
        for (c2 = start; c2 < end; c2++) {
            free_sprite_list_tex(global_graph_icon[c2]);
        }
        free_tri_list(global_graph.tris[c1]);
        free_tri_list(global_graph.tris[c1 + 3]);
    }
}

/*
================
destroy_player_console
================
*/
void destroy_player_console(void)
{
    int c1;
    int c2;

    if (dj_player == 1) {
        for (c1 = 0; c1 < NUM_ONE_PLAYER_ELEMENTS; c1++) {
            BF_IconUnPrint(&one_player_icon_id[c1]);
        }
    } else {
        for (c1 = 0; c1 < NUM_TWO_PLAYER_ELEMENTS; c1++) {
            BF_IconUnPrint(&two_player_icon_id[c1]);
        }
    }
    for (c1 = 0; c1 < 4; c1++) {
        for (c2 = 0; c2 < 6; c2++) {
            BF_IconUnPrint(&icon_id_grid[c1][c2]);
            BF_IconUnPrint(&small_links_id[c1][c2]);
        }
    }
    for (c1 = 0; c1 < 4; c1++) {
        for (c2 = 0; dj_player == 1 ? c2 < 4 : c2 < 6; c2++) {
            BF_IconUnPrint(&big_links_id[c1][c2]);
        }
    }
    g_nMixerMask = 15;

    for (c1 = 0; c1 < 6; c1++) {
        LB_Destroy(&dj_tracks_listbox[c1]);

        destroy_pod_graph(&dj_decks[c1].new_graph);
        destroy_pod_leds(c1);
    }

    for (c1 = 0; c1 < 3; c1++) {
        for (c2 = 0; c2 < NUM_LEFT_POD_ELEMENTS; c2++) {
            BF_IconUnPrint(&left_pod_icons_id[c1][c2]);
            BF_IconUnPrint(&right_pod_icons_id[c1][c2]);
        }
    }
    dj_close_sound();

    memset(dj_master_settings, 0, sizeof(dj_master_settings));
    current_deck[0] = 7;
    current_deck[1] = 7;
}

/*
================
render_player_console

Places the icons of the players' part
================
*/
void render_player_console(int x_offset, int y_offset)
{
    int c1;
    int c2;
    int x;
    int y;

    if (dj_player == 1) {
        for (c1 = 0; c1 < NUM_ONE_PLAYER_ELEMENTS; c1++) {
            BF_IconEditXYZ(one_player_icon_id[c1], x_offset + one_player_info[c1].x, y_offset + one_player_info[c1].y,
                    14000, one_player_info[c1].mirror);
        }
        for (c1 = 0; c1 < 4; c1++) {
            for (c2 = 0; c2 < 6; c2++) {
                x = dj_button_array.xyz.x + c1 * (dj_button_array.button_width + dj_button_array.gap_x) + (c1 / 2) * 17;
                y = dj_button_array.xyz.y + c2 * (dj_button_array.button_height + dj_button_array.gap_y);

                BF_IconEditXYZ(icon_id_grid[c1][c2], x + x_offset, y + y_offset, dj_button_array.xyz.z + 1, 0);
                if ((c1 == 1 || c1 == 3) && c2 == 0) {
                    BF_IconEditXYZ(small_links_id[c1][c2], x + 14 + x_offset, y - 4 + y_offset,
                            dj_button_array.xyz.z + 1, 0);
                } else {
                    BF_IconEditXYZ(small_links_id[c1][c2], x + 15 + x_offset, y - 4 + y_offset,
                            dj_button_array.xyz.z + 1, 0);
                }
            }
        }
        for (c1 = 0; c1 < 4; c1++) {
            for (c2 = 0; c2 < 4; c2++) {
                BF_IconEditXYZ(big_links_id[c1][c2], x_offset + big_link_x[c1], y_offset + big_link_y[c2],
                        dj_button_array.xyz.z + 1, 0);
            }
        }
    } else {
        for (c1 = 0; c1 < NUM_TWO_PLAYER_ELEMENTS; c1++) {
            BF_IconEditXYZ(two_player_icon_id[c1], x_offset + two_player_info[c1].x, y_offset + two_player_info[c1].y,
                    14000, two_player_info[c1].mirror);
        }
        for (c1 = 0; c1 < 2; c1++) {
            for (c2 = 0; c2 < 6; c2++) {
                x = dj_button_array.xyz.x + c1 * (dj_button_array.button_width + dj_button_array.gap_x) + (c2 / 3)
                        * ((dj_button_array.button_width + dj_button_array.gap_x) * 2 + 35);
                y = dj_button_array.xyz.y + c2 * (dj_button_array.button_height + dj_button_array.gap_y) - (c2 / 3)
                        * ((dj_button_array.button_height + dj_button_array.gap_y) * 3);

                BF_IconEditXYZ(icon_id_grid[c1][c2], x + x_offset, y + y_offset, dj_button_array.xyz.z + 1, 0);
                if (c2 != 0 && c2 != 3) {
                    BF_IconEditXYZ(small_links_id[c1][c2], x + 15 + x_offset, y - 11 + y_offset,
                            dj_button_array.xyz.z + 1, 0);
                }
            }
        }
        for (c1 = 0; c1 < 4; c1++) {
            for (c2 = 0; c2 < 5; c2++) {
                BF_IconEditXYZ(big_links_id[c1][c2], x_offset + big_link_2p_x[c1], y_offset + big_link_2p_y[c2],
                        dj_button_array.xyz.z + 1, 0);
            }
            BF_IconEditXYZ(big_links_id[c1][c2], x_offset + big_link_2p_x[c1], y_offset + big_link_2p_y[c2],
                    dj_button_array.xyz.z + 1, 0);
        }
    }
}

/*
================
render_pod
================
*/
void render_pod(int pod)
{
    move_pod(pod, deck_x_offset[pod]);
    process_pod_graph_triangles(pod, deck_x_offset[pod]);
    if (dj_mode[(dj_player - 1) * (pod / 3)] == DJ_MODE_MAIN || disc_offset[pod]) {
        switch_disc(pod);
    }
    led_angle += 0.024f;
    if (led_angle > 3.1415927f) {
        led_angle -= 6.2831855f;
    }
    pod_leds(pod, dj_decks[pod].actual_volume, deck_x_offset[pod] + disc_offset[pod]);
    update_pod_offset(pod);

    redraw_track_cursor_and_group_maker(pod);
    LB_Print(dj_tracks_listbox[pod]);
}

/*
================
init_pod_graph_triangles

Makes the small graphs of a pod, in the same way as the big ones. The bars of the right pods are mirrored
================
*/
void init_pod_graph_triangles(int deck)
{
    TRI_LIST *pTris[6];
    int c1;
    int index;
    int x;
    int y;

    index = deck / 3 * 6;

    for (c1 = 0; c1 < 3; c1++) {
        pTris[c1] = create_tri_list(1);
        pTris[c1 + 3] = create_tri_list(1);

        dj_decks[deck].new_graph.tris[c1] = pTris[c1];
        dj_decks[deck].new_graph.tris[c1 + 3] = pTris[c1 + 3];

        *(int *) &pTris[c1]->tri_set->tri_list[0].rgb = 0x60000000;
        *(int *) &pTris[c1 + 3]->tri_set->tri_list[0].rgb = 0x60000000;

        if (pod_graph_icon_info[index].mirror == 0) {
            x = pod_graph_icon_info[index + 2].x + dj_decks_xyz[deck].x;
            y = pod_graph_icon_info[index + 2].y + dj_decks_xyz[deck].y;

            pTris[c1]->tri_set->tri_list[0].xyz1.x = (x << 4) + 27648;
            pTris[c1]->tri_set->tri_list[0].xyz1.y = ((y + 40) << 4) + 28672;
            pTris[c1]->tri_set->tri_list[0].xyz1.z = 18500 - c1 * 1000;

            pTris[c1]->tri_set->tri_list[0].xyz2.x = ((x + 75) << 4) + 27648;
            pTris[c1]->tri_set->tri_list[0].xyz2.y = ((y + 40) << 4) + 28672;
            pTris[c1]->tri_set->tri_list[0].xyz2.z = 18500 - c1 * 1000;

            pTris[c1]->tri_set->tri_list[0].xyz3.x = (x << 4) + 27648;
            pTris[c1]->tri_set->tri_list[0].xyz3.y = ((y - 35) << 4) + 28672;
            pTris[c1]->tri_set->tri_list[0].xyz3.z = 18500 - c1 * 1000;

            x = pod_graph_icon_info[index + 5].x + dj_decks_xyz[deck].x;
            y = pod_graph_icon_info[index + 5].y + dj_decks_xyz[deck].y;

            pTris[c1 + 3]->tri_set->tri_list[0].xyz1.x = (x << 4) + 27648;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz1.y = ((y + 15) << 4) + 28672;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz1.z = 18500 - c1 * 1000;

            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.x = ((x + 75) << 4) + 27648;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y = ((y + 15) << 4) + 28672;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.z = 18500 - c1 * 1000;

            pTris[c1 + 3]->tri_set->tri_list[0].xyz3.x = (x << 4) + 27648;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz3.y = ((y + 90) << 4) + 28672;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz3.z = 18500 - c1 * 1000;
        }
        if (pod_graph_icon_info[index].mirror == 2) {
            x = pod_graph_icon_info[index + 2].x + dj_decks_xyz[deck].x;
            y = pod_graph_icon_info[index + 2].y + dj_decks_xyz[deck].y;

            pTris[c1]->tri_set->tri_list[0].xyz1.x = ((x + 40) << 4) + 27648;
            pTris[c1]->tri_set->tri_list[0].xyz1.y = ((y + 40) << 4) + 28672;
            pTris[c1]->tri_set->tri_list[0].xyz1.z = 18500 - c1 * 1000;

            pTris[c1]->tri_set->tri_list[0].xyz2.x = ((x - 35) << 4) + 27648;
            pTris[c1]->tri_set->tri_list[0].xyz2.y = ((y + 40) << 4) + 28672;
            pTris[c1]->tri_set->tri_list[0].xyz2.z = 18500 - c1 * 1000;

            pTris[c1]->tri_set->tri_list[0].xyz3.x = ((x + 40) << 4) + 27648;
            pTris[c1]->tri_set->tri_list[0].xyz3.y = ((y - 35) << 4) + 28672;
            pTris[c1]->tri_set->tri_list[0].xyz3.z = 18500 - c1 * 1000;

            x = pod_graph_icon_info[index + 5].x + dj_decks_xyz[deck].x;
            y = pod_graph_icon_info[index + 5].y + dj_decks_xyz[deck].y;

            pTris[c1 + 3]->tri_set->tri_list[0].xyz1.x = ((x + 40) << 4) + 27648;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz1.y = ((y + 15) << 4) + 28672;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz1.z = 18500 - c1 * 1000;

            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.x = ((x - 35) << 4) + 27648;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y = ((y + 15) << 4) + 28672;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.z = 18500 - c1 * 1000;

            pTris[c1 + 3]->tri_set->tri_list[0].xyz3.x = ((x + 40) << 4) + 27648;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz3.y = ((y + 90) << 4) + 28672;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz3.z = 18500 - c1 * 1000;
        }
    }

    for (c1 = 0; c1 < 3; c1++) {
        dj_decks[deck].new_graph.icons[2 - c1] = BF_IconPrintUnManaged(pod_graph_icon_info[c1 + index].icon,
                pod_graph_icon_info[c1 + index].x + dj_decks_xyz[deck].x,
                pod_graph_icon_info[c1 + index].y + dj_decks_xyz[deck].y, 18000 - (2 - c1) * 1000,
                pod_graph_icon_info[c1 + index].r | (pod_graph_icon_info[c1 + index].g << 8)
                | (pod_graph_icon_info[c1 + index].b << 16) | (128 << 24), pod_graph_icon_info[c1 + index].mirror);
        dj_decks[deck].new_graph.icons[5 - c1] = BF_IconPrintUnManaged(pod_graph_icon_info[c1 + index + 3].icon,
                pod_graph_icon_info[c1 + index + 3].x + dj_decks_xyz[deck].x,
                pod_graph_icon_info[c1 + index + 3].y + dj_decks_xyz[deck].y, 18000 - (2 - c1) * 1000,
                pod_graph_icon_info[c1 + index + 3].r | (pod_graph_icon_info[c1 + index + 3].g << 8)
                | (pod_graph_icon_info[c1 + index + 3].b << 16) | (128 << 24),
                pod_graph_icon_info[c1 + index + 3].mirror);
    }

    dj_decks[deck].new_graph.value[0] = &dj_decks[deck].effects;
    dj_decks[deck].new_graph.value[1] = &dj_decks[deck].volume;
    dj_decks[deck].new_graph.value[2] = &dj_decks[deck].low_pass_filter;
}

/*
================
destroy_pod_graph
================
*/
void destroy_pod_graph(DJ_GRAPH *graph)
{
    int c1;

    for (c1 = 0; c1 < 6; c1++) {
        free_sprite_list_tex(graph->icons[c1]);
        free_tri_list(graph->tris[c1]);
    }
}

/*
================
process_pod_graph_triangles

Draws the small graphs of a pod
================
*/
void process_pod_graph_triangles(int deck, int x_offset)
{
    TRI_LIST *pTris[6];
    float fRatio[3];
    int index;
    int x;
    int y;
    int c1;

    index = deck / 3 * 6;

    for (c1 = 0; c1 < 3; c1++) {
        pTris[c1] = dj_decks[deck].new_graph.tris[c1];
        pTris[c1 + 3] = dj_decks[deck].new_graph.tris[c1 + 3];
        fRatio[c1] = *dj_decks[deck].new_graph.value[c1] / 100.0f;

        if (pod_graph_icon_info[index].mirror == 0) {
            x = pod_graph_icon_info[index + 2].x + dj_decks_xyz[deck].x;
            y = pod_graph_icon_info[index + 2].y + dj_decks_xyz[deck].y;

            pTris[c1]->tri_set->tri_list[0].xyz2.x = ((x + 75 + x_offset) << 4) + 27648 - fRatio[c1] * 1200.0f;
            pTris[c1]->tri_set->tri_list[0].xyz2.y = ((y + 40) << 4) + 28672 - fRatio[c1] * 1200.0f;
            pTris[c1]->tri_set->tri_list[0].xyz2.y = pTris[c1]->tri_set->tri_list[0].xyz2.y;

            x = pod_graph_icon_info[index + 5].x + dj_decks_xyz[deck].x;
            y = pod_graph_icon_info[index + 5].y + dj_decks_xyz[deck].y;

            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.x = ((x + 75 + x_offset) << 4) + 27648 - fRatio[c1] * 1200.0f;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y = ((y + 15) << 4) + 28672 + fRatio[c1] * 1200.0f;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y = pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y;
        }
        if (pod_graph_icon_info[index].mirror == 2) {
            x = pod_graph_icon_info[index + 2].x + dj_decks_xyz[deck].x;
            y = pod_graph_icon_info[index + 2].y + dj_decks_xyz[deck].y;

            pTris[c1]->tri_set->tri_list[0].xyz2.x = ((x - 35 + x_offset) << 4) + 27648 + fRatio[c1] * 1200.0f;
            pTris[c1]->tri_set->tri_list[0].xyz2.y = ((y + 40) << 4) + 28672 - fRatio[c1] * 1200.0f;
            pTris[c1]->tri_set->tri_list[0].xyz2.y = pTris[c1]->tri_set->tri_list[0].xyz2.y;

            x = pod_graph_icon_info[index + 5].x + dj_decks_xyz[deck].x;
            y = pod_graph_icon_info[index + 5].y + dj_decks_xyz[deck].y;

            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.x = ((x - 35 + x_offset) << 4) + 27648 + fRatio[c1] * 1200.0f;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y = ((y + 15) << 4) + 28672 + fRatio[c1] * 1200.0f;
            pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y = pTris[c1 + 3]->tri_set->tri_list[0].xyz2.y;
        }
        render_sprite_list_tex(dj_decks[deck].new_graph.icons[c1]);
        render_sprite_list_tex(dj_decks[deck].new_graph.icons[c1 + 3]);

        SetGsRegister(SCE_GS_ZBUF_1, g_nZOff);
        render_tri_list(pTris[c1]);
        render_tri_list(pTris[c1 + 3]);
        SetGsRegister(SCE_GS_ZBUF_1, g_nZOn);
    }
}

/*
================
move_pod_out
================
*/
void move_pod_out(int deck)
{
    if (deck < 3) {
        deck_x_offset[deck] += 3;
        if (deck_x_offset[deck] > 0) {
            deck_x_offset[deck] = 0;
        }
    } else {
        deck_x_offset[deck] -= 3;
        if (deck_x_offset[deck] < 0) {
            deck_x_offset[deck] = 0;
        }
    }
}

/*
================
move_pod_in
================
*/
void move_pod_in(int deck)
{
    int slide_to;

    slide_to = dj_slide == SLIDE_OFF ? 200 : 35;
    if (deck < 3) {
        deck_x_offset[deck] -= 3;
        if (deck_x_offset[deck] < -slide_to) {
            deck_x_offset[deck] = -slide_to;
        }
    } else {
        deck_x_offset[deck] += 3;
        if (deck_x_offset[deck] > slide_to) {
            deck_x_offset[deck] = slide_to;
        }
    }
}

/*
================
update_pod_offset

The pods under a cursor stand out
================
*/
void update_pod_offset(int deck)
{
    int player = (dj_player - 1) * deck / 3;

    if (dj_slide == SLIDE_ON) {
        move_pod_out(deck);
    } else if (dj_slide == SLIDE_OFF) {
        move_pod_in(deck);
    } else if (current_deck[player] < 6) {
        if (current_deck[player] == deck) {
            move_pod_out(deck);
        } else {
            move_pod_in(deck);
        }
    } else if (current_deck[player] == 6) {
        if (dj_decks[deck].group == current_group[player] + player * 2) {
            move_pod_out(deck);
        } else {
            move_pod_in(deck);
        }
    } else if (current_deck[player] == 7) {
        move_pod_out(deck);
    }
}

/*
================
move_pod

Moves all parts of a pod to its new place
================
*/
void move_pod(int deck, int x)
{
    int c1;

    g_fPodOffset[deck][0] = x;
    g_fDiscOffset[deck][0] = x + disc_offset[deck];

    for (c1 = 0; c1 < 6; c1++) {
        dj_decks[deck].new_graph.icons[c1]->sprite_set->sprite_list[0].xyz1.x += (x + disc_offset[deck]
                - old_offset[deck]) << 4;
        dj_decks[deck].new_graph.icons[c1]->sprite_set->sprite_list[0].xyz2.x += (x + disc_offset[deck]
                - old_offset[deck]) << 4;

        dj_decks[deck].new_graph.tris[c1]->tri_set->tri_list[0].xyz1.x += (x + disc_offset[deck] - old_offset[deck])
                << 4;
        dj_decks[deck].new_graph.tris[c1]->tri_set->tri_list[0].xyz3.x += (x + disc_offset[deck] - old_offset[deck])
                << 4;
    }
    dj_tracks_listbox[deck]->nBaseX = x + dj_tracks_listbox[deck]->nBaseX + disc_offset[deck] - old_offset[deck];
    old_offset[deck] = x + disc_offset[deck];

    if (deck < 3) {
        for (c1 = 0; c1 < NUM_LEFT_POD_ELEMENTS; c1++) {
            int icon_x = dj_decks_xyz[deck].x + left_pod_info[c1].x + x + disc_offset[deck];    // our name
            int icon_y = dj_decks_xyz[deck].y + left_pod_info[c1].y;    // our name

            BF_IconEditXYZ(left_pod_icons_id[deck][c1], icon_x, icon_y, 14000, left_pod_info[c1].mirror);
        }
    } else {
        for (c1 = 0; c1 < NUM_RIGHT_POD_ELEMENTS; c1++) {
            int icon_x = dj_decks_xyz[deck].x + right_pod_info[c1].x + x + disc_offset[deck];    // our name
            int icon_y = dj_decks_xyz[deck].y + right_pod_info[c1].y;    // our name

            BF_IconEditXYZ(right_pod_icons_id[deck - 3][c1], icon_x, icon_y, 14000, right_pod_info[c1].mirror);
        }
    }
}

/*
================
switch_disc

Slides the disc of a pod out of the screen and back in, after another part was chosen
================
*/
void switch_disc(int deck)
{
    if (deck < 3) {
        if (disc_direction[deck] == 1) {
            disc_offset[deck] -= 15;
            if (disc_offset[deck] < -200) {
                disc_offset[deck] = -200;
                disc_direction[deck] = 2;
            }
        } else if (disc_direction[deck] == 2) {
            disc_offset[deck] += 15;
            if (disc_offset[deck] > 0) {
                disc_offset[deck] = 0;
                disc_direction[deck] = 0;
            }
        }
    } else {
        if (disc_direction[deck] == 1) {
            disc_offset[deck] -= 15;
            if (disc_offset[deck] < 0) {
                disc_offset[deck] = 0;
                disc_direction[deck] = 0;
            }
        } else if (disc_direction[deck] == 2) {
            disc_offset[deck] += 15;
            if (disc_offset[deck] > 200) {
                disc_offset[deck] = 200;
                disc_direction[deck] = 1;
            }
        }
    }
}

const XY_ETC_JON dj_icon_info[44] = {
    { 186, 185, 40, 223, 255, 0, ICON_MIXER_TOPSIDELIGHT },
    { 186, 208, 40, 223, 255, 0, ICON_MIXER_BOTTOMSIDELIGHT },
    { 437, 185, 40, 223, 255, 2, ICON_MIXER_TOPSIDELIGHT },
    { 437, 208, 40, 223, 255, 2, ICON_MIXER_BOTTOMSIDELIGHT },
    { 311, 29, 40, 223, 255, 0, ICON_MIXER_LOWPASS_FILTER },
    { 311, 49, 40, 223, 255, 0, ICON_MIXER_VOLUME },
    { 310, 70, 40, 223, 255, 0, ICON_MIXER_EFFECTS },
    { 190, 139, 40, 223, 255, 0, ICON_MIXER_LARGEICONBOX },
    { 385, 139, 40, 223, 255, 0, ICON_MIXER_LARGEICONBOX },
    { 303, 21, 40, 223, 255, 0, ICON_MIXER_ICONBOXTOP },
    { 303, 37, 40, 223, 255, 0, ICON_MIXER_ICONBOXMIDDLE },
    { 303, 53, 40, 223, 255, 0, ICON_MIXER_ICONBOXMIDDLE },
    { 303, 69, 40, 223, 255, 0, ICON_MIXER_ICONBOXMIDDLE },
    { 304, 85, 40, 223, 255, 0, ICON_MIXER_ICONBOXBOTTOM },
    { 198, 146, 255, 0, 0, 0, ICON_MIXER_CIRCLE },
    { 215, 146, 31, 113, 232, 0, ICON_MIXER_CROSS },
    { 232, 146, 224, 97, 161, 0, ICON_MIXER_SQUARE },
    { 427, 146, 255, 0, 0, 0, ICON_MIXER_CIRCLE },
    { 410, 146, 31, 113, 232, 0, ICON_MIXER_CROSS },
    { 393, 146, 224, 97, 161, 0, ICON_MIXER_SQUARE },
    { 190, 29, 40, 223, 255, 0, ICON_MIXER_P },
    { 428, 29, 40, 223, 255, 0, ICON_MIXER_P },
    { 200, 29, 40, 223, 255, 0, ICON_MIXER_1 },
    { 438, 29, 40, 223, 255, 0, ICON_MIXER_2 },
    { 251, 29, 40, 223, 255, 0, ICON_MIXER_GAUGE1 },
    { 227, 49, 40, 223, 255, 0, ICON_MIXER_GAUGE2 },
    { 211, 69, 40, 223, 255, 0, ICON_MIXER_GAUGE3 },
    { 202, 89, 40, 223, 255, 0, ICON_MIXER_GAUGE4 },
    { 197, 109, 40, 223, 255, 0, ICON_MIXER_GAUGE5 },
    { 196, 129, 40, 223, 255, 0, ICON_MIXER_GAUGE6 },
    { 248, 109, 40, 223, 255, 0, ICON_MIXER_GAUGE7 },
    { 259, 89, 40, 223, 255, 0, ICON_MIXER_GAUGE8 },
    { 282, 84, 40, 223, 255, 0, ICON_MIXER_GAUGE9 },
    { 292, 79, 40, 223, 255, 0, ICON_MIXER_GAUGE10 },
    { 317, 29, 40, 223, 255, 2, ICON_MIXER_GAUGE1 },
    { 381, 49, 40, 223, 255, 2, ICON_MIXER_GAUGE2 },
    { 405, 69, 40, 223, 255, 2, ICON_MIXER_GAUGE3 },
    { 422, 89, 40, 223, 255, 2, ICON_MIXER_GAUGE4 },
    { 431, 109, 40, 223, 255, 2, ICON_MIXER_GAUGE5 },
    { 384, 129, 40, 223, 255, 2, ICON_MIXER_GAUGE6 },
    { 374, 109, 40, 223, 255, 2, ICON_MIXER_GAUGE7 },
    { 349, 89, 40, 223, 255, 2, ICON_MIXER_GAUGE8 },
    { 338, 84, 40, 223, 255, 2, ICON_MIXER_GAUGE9 },
    { 316, 79, 40, 223, 255, 2, ICON_MIXER_GAUGE10 }
};
const XY_ETC_JON one_player_info[16] = {
    { 239, 209, 63, 119, 149, 0, ICON_MIXER_L1 },
    { 276, 209, 35, 182, 144, 0, ICON_MIXER_L2 },
    { 330, 209, 220, 205, 33, 0, ICON_MIXER_R1 },
    { 367, 209, 220, 129, 18, 0, ICON_MIXER_R2 },
    { 316, 283, 40, 223, 255, 0, ICON_MIXER_CENTRAL1 },
    { 316, 303, 40, 223, 255, 0, ICON_MIXER_CENTRAL2 },
    { 316, 323, 40, 223, 255, 0, ICON_MIXER_CENTRAL2 },
    { 316, 343, 40, 223, 255, 0, ICON_MIXER_CENTRAL2 },
    { 316, 363, 40, 223, 255, 0, ICON_MIXER_CENTRAL2 },
    { 316, 383, 40, 223, 255, 0, ICON_MIXER_CENTRAL2 },
    { 316, 403, 40, 223, 255, 0, ICON_MIXER_CENTRAL3 },
    { 254, 188, 40, 223, 255, 0, ICON_MIXER_JUNCTION_BIG },
    { 254, 438, 40, 223, 255, 0, ICON_MIXER_2P_BOTTOM },
    { 318, 164, 40, 223, 255, 0, ICON_MIXER_BIGLINKLINE },
    { 318, 176, 40, 223, 255, 0, ICON_MIXER_BIGLINKLINE },
    { 299, 142, 40, 223, 255, 0, ICON_MIXER_ALL_BUTTON_ON }
};
const XY_ETC_JON two_player_info[14] = {
    { 230, 253, 63, 119, 149, 0, ICON_MIXER_L1 },
    { 267, 253, 35, 182, 144, 0, ICON_MIXER_L2 },
    { 340, 253, 220, 205, 33, 0, ICON_MIXER_R1 },
    { 376, 253, 220, 129, 18, 0, ICON_MIXER_R2 },
    { 245, 196, 40, 223, 255, 0, ICON_MIXER_ALL_BUTTON_ON },
    { 355, 196, 40, 223, 255, 0, ICON_MIXER_ALL_BUTTON_ON },
    { 245, 233, 40, 223, 255, 0, ICON_MIXER_JUNCTION_SMALL },
    { 355, 233, 40, 223, 255, 0, ICON_MIXER_JUNCTION_SMALL },
    { 236, 420, 40, 223, 255, 0, ICON_MIXER_1P_BOTTOM },
    { 346, 420, 40, 223, 255, 0, ICON_MIXER_1P_BOTTOM },
    { 263, 217, 40, 223, 255, 0, ICON_MIXER_SMALL_LINK_LINE },
    { 373, 217, 40, 223, 255, 0, ICON_MIXER_SMALL_LINK_LINE },
    { 263, 221, 40, 223, 255, 0, ICON_MIXER_BIGLINKLINE },
    { 373, 221, 40, 223, 255, 0, ICON_MIXER_BIGLINKLINE }
};
const XY_ETC_JON left_pod_info[12] = {
    { 0, -1, 40, 223, 255, 0, ICON_MIXER_PODGAUGE1 },
    { 0, 23, 40, 223, 255, 0, ICON_MIXER_PODGAUGE2 },
    { 23, 47, 40, 223, 255, 0, ICON_MIXER_PODGAUGE3 },
    { 0, 71, 40, 223, 255, 0, ICON_MIXER_PODGAUGE4 },
    { 0, 95, 40, 223, 255, 0, ICON_MIXER_PODGAUGE5 },
    { 22, 53, 40, 223, 255, 0, ICON_MIXER_PODICONBOX },
    { 25, 55, 40, 223, 255, 0, ICON_MIXER_EFFECTS_SMALL },
    { 38, 54, 40, 223, 255, 0, ICON_MIXER_VOLUME_SMALL },
    { 49, 54, 40, 223, 255, 0, ICON_MIXER_LOWPASS_FILTER_SMALL },
    { -44, 103, 40, 223, 255, 0, ICON_MIXER_PODSIDELIGHT },
    { -65, 53, 40, 223, 255, 0, ICON_MIXER_RIFF_SELECTED },
    { -21, -2, 40, 223, 255, 0, ICON_MIXER_PODNUM1 }
};
const XY_ETC_JON right_pod_info[12] = {
    { 8, -1, 40, 223, 255, 2, ICON_MIXER_PODGAUGE1 },
    { -2, 23, 40, 223, 255, 2, ICON_MIXER_PODGAUGE2 },
    { -3, 47, 40, 223, 255, 2, ICON_MIXER_PODGAUGE3 },
    { -2, 71, 40, 223, 255, 2, ICON_MIXER_PODGAUGE4 },
    { 8, 95, 40, 223, 255, 2, ICON_MIXER_PODGAUGE5 },
    { -9, 53, 40, 223, 255, 0, ICON_MIXER_PODICONBOX },
    { 17, 55, 40, 223, 255, 0, ICON_MIXER_EFFECTS_SMALL },
    { 6, 54, 40, 223, 255, 0, ICON_MIXER_VOLUME_SMALL },
    { -5, 54, 40, 223, 255, 0, ICON_MIXER_LOWPASS_FILTER_SMALL },
    { 64, 103, 40, 223, 255, 2, ICON_MIXER_PODSIDELIGHT },
    { 34, 53, 40, 223, 255, 0, ICON_MIXER_RIFF_SELECTED },
    { 67, -2, 40, 223, 255, 0, ICON_MIXER_PODNUM4 }
};
const int g_nPodGaugeOffs[6][5][2] = {
    { { 0, 1 }, { 3, 3 }, { -3, 4 }, { 0, 6 }, { 0, 8 } }, { { 0, 1 }, { 3, 2 }, { -3, 4 }, { 0, 7 }, { 0, 8 } },
    { { 0, 1 }, { 3, 3 }, { -3, 4 }, { 0, 6 }, { 0, 8 } }, { { 0, 1 }, { -1, 3 }, { 1, 4 }, { 0, 6 }, { 0, 8 } },
    { { 0, 1 }, { -1, 2 }, { 1, 4 }, { 0, 7 }, { 0, 8 } }, { { 0, 1 }, { -1, 3 }, { 1, 4 }, { 0, 6 }, { 0, 8 } }
};
const XY_ETC_JON pod_graph_icon_info[12] = {
    { 3, 1, 255, 0, 0, 0, ICON_MIXER_POD_VU_TOP },
    { 3, 8, 31, 113, 232, 0, ICON_MIXER_POD_VU_MIDDLE },
    { 3, 15, 224, 97, 161, 0, ICON_MIXER_POD_VU_BOTTOM },
    { 3, 65, 255, 0, 0, 1, ICON_MIXER_POD_VU_TOP },
    { 3, 57, 31, 113, 232, 1, ICON_MIXER_POD_VU_MIDDLE },
    { 3, 50, 224, 97, 161, 1, ICON_MIXER_POD_VU_BOTTOM },
    { 1, 1, 255, 0, 0, 2, ICON_MIXER_POD_VU_TOP },
    { 9, 9, 31, 113, 232, 2, ICON_MIXER_POD_VU_MIDDLE },
    { 15, 16, 224, 97, 161, 2, ICON_MIXER_POD_VU_BOTTOM },
    { 1, 65, 255, 0, 0, 3, ICON_MIXER_POD_VU_TOP },
    { 9, 57, 31, 113, 232, 3, ICON_MIXER_POD_VU_MIDDLE },
    { 15, 50, 224, 97, 161, 3, ICON_MIXER_POD_VU_BOTTOM }
};
const XY_ETC_JON global_graph_icon_info[30] = {
    { 199, 121, 255, 0, 0, 0, ICON_MIXER_LARGE_VU_LEFT1 },
    { 203, 101, 255, 0, 0, 0, ICON_MIXER_LARGE_VU_LEFT2 },
    { 211, 81, 255, 0, 0, 0, ICON_MIXER_LARGE_VU_LEFT3 },
    { 223, 61, 255, 0, 0, 0, ICON_MIXER_LARGE_VU_LEFT4 },
    { 244, 41, 255, 0, 0, 0, ICON_MIXER_LARGE_VU_LEFT5 },
    { 279, 34, 255, 0, 0, 0, ICON_MIXER_LARGE_VU_LEFT6 },
    { 214, 121, 31, 113, 232, 0, ICON_MIXER_LARGE_VU_MIDDLE1 },
    { 219, 101, 31, 113, 232, 0, ICON_MIXER_LARGE_VU_MIDDLE2 },
    { 229, 81, 31, 113, 232, 0, ICON_MIXER_LARGE_VU_MIDDLE3 },
    { 243, 61, 31, 113, 232, 0, ICON_MIXER_LARGE_VU_MIDDLE4 },
    { 270, 50, 31, 113, 232, 0, ICON_MIXER_LARGE_VU_MIDDLE5 },
    { 230, 121, 224, 97, 161, 0, ICON_MIXER_LARGE_VU_RIGHT1 },
    { 236, 101, 224, 97, 161, 0, ICON_MIXER_LARGE_VU_RIGHT2 },
    { 247, 81, 224, 97, 161, 0, ICON_MIXER_LARGE_VU_RIGHT3 },
    { 269, 66, 224, 97, 161, 0, ICON_MIXER_LARGE_VU_RIGHT4 },
    { 419, 121, 255, 0, 0, 2, ICON_MIXER_LARGE_VU_LEFT1 },
    { 411, 101, 255, 0, 0, 2, ICON_MIXER_LARGE_VU_LEFT2 },
    { 397, 81, 255, 0, 0, 2, ICON_MIXER_LARGE_VU_LEFT3 },
    { 371, 61, 255, 0, 0, 2, ICON_MIXER_LARGE_VU_LEFT4 },
    { 332, 41, 255, 0, 0, 2, ICON_MIXER_LARGE_VU_LEFT5 },
    { 331, 34, 255, 0, 0, 2, ICON_MIXER_LARGE_VU_LEFT6 },
    { 402, 121, 31, 113, 232, 2, ICON_MIXER_LARGE_VU_MIDDLE1 },
    { 393, 101, 31, 113, 232, 2, ICON_MIXER_LARGE_VU_MIDDLE2 },
    { 373, 81, 31, 113, 232, 2, ICON_MIXER_LARGE_VU_MIDDLE3 },
    { 335, 61, 31, 113, 232, 2, ICON_MIXER_LARGE_VU_MIDDLE4 },
    { 332, 50, 31, 113, 232, 2, ICON_MIXER_LARGE_VU_MIDDLE5 },
    { 386, 121, 224, 97, 161, 2, ICON_MIXER_LARGE_VU_RIGHT1 },
    { 372, 101, 224, 97, 161, 2, ICON_MIXER_LARGE_VU_RIGHT2 },
    { 345, 81, 224, 97, 161, 2, ICON_MIXER_LARGE_VU_RIGHT3 },
    { 331, 66, 224, 97, 161, 2, ICON_MIXER_LARGE_VU_RIGHT4 }
};
const XY_ETC_JON options_info[14] = {
    { 254, 208, 40, 223, 255, 0, ICON_MIXER_1P },
    { 346, 208, 40, 223, 255, 0, ICON_MIXER_2P },
    { 241, 208, 40, 223, 255, 0, ICON_MIXER_PLAYER_BORDER },
    { 296, 208, 40, 223, 255, 2, ICON_MIXER_PLAYER_BORDER },
    { 333, 208, 40, 223, 255, 0, ICON_MIXER_PLAYER_BORDER },
    { 388, 208, 40, 223, 255, 2, ICON_MIXER_PLAYER_BORDER },
    { 272, 230, 40, 223, 255, 2, ICON_MIXER_BIGLINKLINE },
    { 272, 242, 40, 223, 255, 2, ICON_MIXER_BIGLINKLINE },
    { 272, 254, 40, 223, 255, 2, ICON_MIXER_BIGLINKLINE },
    { 364, 230, 40, 223, 255, 2, ICON_MIXER_BIGLINKLINE },
    { 364, 242, 40, 223, 255, 2, ICON_MIXER_BIGLINKLINE },
    { 364, 254, 40, 223, 255, 2, ICON_MIXER_BIGLINKLINE },
    { 237, 262, 40, 223, 255, 2, ICON_MIXER_PLAYER_TOP },
    { 233, 425, 40, 223, 255, 2, ICON_MIXER_PLAYER_BOTTOM }
};

/*
================
mixer_load_video

Loads the movie behind the mixer
================
*/
void mixer_load_video(void)
{
    wipe_entire_song();
    Clear_all_video();

    riff_nr = New_video_Riff(0);
    processing_riff = riff_nr;
    strcpy(vid_riff_ptr[riff_nr]->filename, "SUPERMIX/SUPERMIXER");
    video_set_to_default(vid_riff_ptr[riff_nr]);

    vid_riff_ptr[riff_nr]->video_index = New_Video_data(riff_nr);
    Load_Video_to_mem(vid_riff_ptr[riff_nr], &movies[vid_riff_ptr[riff_nr]->video_index]->video, 0,
            vid_riff_ptr[riff_nr]->filename);
}

/*
================
dj_init_options

Sets up the screen where the players choose the song
================
*/
void dj_init_options(void)
{
    int c1;
    DIRECTORYINFO temp_directory;
    char name[128];

    dj_player = 1;
    remove_pointer();
    g_nMixerMask = 15;

    controller[0] = &controller1;
    controller[1] = &controller2;

    for (c1 = 0; c1 < NUM_OPT_ELEMENTS; c1++) {
        opt_icon_id[c1] = BF_IconPrint(options_info[c1].icon, 0, 0, 0,
                options_info[c1].r | (options_info[c1].g << 8) | (options_info[c1].b << 16) | (128 << 24),
                options_info[c1].mirror);
    }

    for (c1 = 0; c1 < NUM_DJ_ICONS; c1++) {
        if (c1 == NUM_P1_R) {
            dj_icon_id[c1] = BF_IconPrint(dj_icon_info[c1].icon - (dj_player == 1), 0, 0, 0,
                    dj_icon_info[c1].r | (dj_icon_info[c1].g << 8) | (dj_icon_info[c1].b << 16) | (128 << 24),
                    dj_icon_info[c1].mirror);
        } else {
            dj_icon_id[c1] = BF_IconPrint(dj_icon_info[c1].icon, 0, 0, 0,
                    dj_icon_info[c1].r | (dj_icon_info[c1].g << 8) | (dj_icon_info[c1].b << 16) | (128 << 24),
                    dj_icon_info[c1].mirror);
        }
    }

    DirectoryRead(0, &temp_directory, "ee/dj_songs");
    dj_num_tracks = DirectoryCount(&temp_directory);
    opt_tracks_listbox = LB_Create(NULL, options_info[OPT_BAR_TOP].x + 83, options_info[OPT_BAR_TOP].y + 14,
            FONT_SIZE_NORM, 10, 0, 0, 14000);
    opt_tracks_listbox->nColour = 0x80808080;
    opt_tracks_listbox->nColour2 = 0x80FFFFFF;

    for (c1 = 0; c1 < dj_num_tracks; c1++) {
        DirectoryItem(&temp_directory, c1, name);
        LB_AddText(opt_tracks_listbox, name);
    }
    TL_Get(opt_tracks_listbox->pText, opt_tracks_listbox->nDispBase)->bSelected = 1;
    opt_track_lb_offset = 0;
    opt_tracks_listbox->nYSpace = 3;
    opt_tracks_listbox->nOptions |= 0x40;

    dj_button_repeat_counter[0] = 0;
    dj_button_repeat_speed[0] = 15;
    dj_button_repeat_acceleration[0] = 2;
    dj_button_repeat_max_speed[0] = 1;

    g_fMixerOffset[2][1] = -280.0f;
    g_fMixerOffset[0][1] = 370.0f;
    g_fMixerOffset[4][1] = 370.0f;
    g_fMixerOffset[5][1] = 370.0f;
    dj_slide = OPEN_DJ;

    memset(dj_master_settings, 0, sizeof(dj_master_settings));
    current_deck[0] = 7;
    current_deck[1] = 7;
    init_global_graph_triangles(0, g_fMixerOffset[2][1]);
}

/*
================
destroy_options
================
*/
void destroy_options(void)
{
    int c1;

    for (c1 = 0; c1 < NUM_DJ_ICONS; c1++) {
        BF_IconUnPrint(&dj_icon_id[c1]);
    }
    for (c1 = 0; c1 < NUM_OPT_ELEMENTS; c1++) {
        BF_IconUnPrint(&opt_icon_id[c1]);
    }
    LB_Destroy(&opt_tracks_listbox);
}

/*
================
render_options
================
*/
void render_options(int x_offset, int y_offset)
{
    int c1;

    for (c1 = 0; c1 < NUM_OPT_ELEMENTS; c1++) {
        BF_IconEditXYZ(opt_icon_id[c1], x_offset + options_info[c1].x, y_offset + options_info[c1].y, 14000,
                options_info[c1].mirror);
    }
    opt_tracks_listbox->nBaseX = options_info[OPT_BAR_TOP].x + 81 + x_offset;
    opt_tracks_listbox->nBaseY = options_info[OPT_BAR_TOP].y + 14 + y_offset;
}

/*
================
render_main_top

Places the icons at the top, and makes the lights flash with the beat
================
*/
void render_main_top(int x_offset, int y_offset)
{
    int c1;
    static int last_beat = 0;
    static int beat_alpha = 128;

    for (c1 = 0; c1 < NUM_DJ_ICONS; c1++) {
        BF_IconEditXYZ(dj_icon_id[c1], x_offset + dj_icon_info[c1].x, y_offset + dj_icon_info[c1].y, 14000,
                dj_icon_info[c1].mirror);
    }

    if (dj_mode[0] == DJ_MODE_OPTIONS) {
        beat_alpha = 128;
    } else {
        if (last_beat != counters[7]) {
            beat_alpha = 128;
        } else {
            beat_alpha = MAX(beat_alpha - 10, 64);
        }
        last_beat = counters[7];
    }
    for (c1 = LEFT_SIDE_LIGHT_T; c1 <= LEFT_SIDE_LIGHT_B; c1++) {
        BF_IconEditRGBA(dj_icon_id[c1], dj_icon_info[c1].r | (dj_icon_info[c1].g << 8) | (dj_icon_info[c1].b << 16)
                | (beat_alpha << 24));
    }
    for (c1 = RIGHT_SIDE_LIGHT_T; c1 <= RIGHT_SIDE_LIGHT_B; c1++) {
        BF_IconEditRGBA(dj_icon_id[c1], dj_icon_info[c1].r | (dj_icon_info[c1].g << 8) | (dj_icon_info[c1].b << 16)
                | (beat_alpha << 24));
    }
    BF_IconEditIcon(dj_icon_id[NUM_P1_R], ICON_MIXER_P + dj_player);
}

/*
================
render_dj_options

Shows whether one or two players are chosen: the brighter one
================
*/
void render_dj_options(void)
{
    LB_Print(opt_tracks_listbox);

    BF_IconEditRGBA(opt_icon_id[OPT_PLAYER_1], options_info[OPT_PLAYER_1].r | (options_info[OPT_PLAYER_1].g << 8)
            | (options_info[OPT_PLAYER_1].b << 16) | ((dj_player % 2 * 64 + 64) << 24));

    BF_IconEditRGBA(opt_icon_id[OPT_PLAYER_2], options_info[OPT_PLAYER_2].r | (options_info[OPT_PLAYER_2].g << 8)
            | (options_info[OPT_PLAYER_2].b << 16) | ((dj_player / 2 * 64 + 64) << 24));

    BF_IconEditRGBA(opt_icon_id[OPT_PLAYER_BORDER_L1],
            options_info[OPT_PLAYER_BORDER_L1].r | (options_info[OPT_PLAYER_BORDER_L1].g << 8)
            | (options_info[OPT_PLAYER_BORDER_L1].b << 16) | ((dj_player % 2 * 128) << 24));

    BF_IconEditRGBA(opt_icon_id[OPT_PLAYER_BORDER_R1],
            options_info[OPT_PLAYER_BORDER_R1].r | (options_info[OPT_PLAYER_BORDER_R1].g << 8)
            | (options_info[OPT_PLAYER_BORDER_R1].b << 16) | ((dj_player % 2 * 128) << 24));

    BF_IconEditRGBA(opt_icon_id[OPT_PLAYER_BORDER_L2],
            options_info[OPT_PLAYER_BORDER_L2].r | (options_info[OPT_PLAYER_BORDER_L2].g << 8)
            | (options_info[OPT_PLAYER_BORDER_L2].b << 16) | ((dj_player / 2 * 128) << 24));

    BF_IconEditRGBA(opt_icon_id[OPT_PLAYER_BORDER_R2],
            options_info[OPT_PLAYER_BORDER_R2].r | (options_info[OPT_PLAYER_BORDER_R2].g << 8)
            | (options_info[OPT_PLAYER_BORDER_R2].b << 16) | ((dj_player / 2 * 128) << 24));
}

/*
================
process_dj_option_buttons

The buttons of the screen where the song is chosen
================
*/
void process_dj_option_buttons(void)
{
    if (new_button_pressed(0)) {
        dj_button_repeat_counter[0] = 0;
        dj_button_repeat_speed[0] = 15;
        dj_button_repeat_acceleration[0] = 2;
        dj_button_repeat_max_speed[0] = 1;
    }
    if (controller[0]->OFFTriangle && dj_slide == NOT_SLIDING) {
        dj_slide = CLOSE_DJ;
        comms_play_vag(11);
    }
    if (controller[0]->ONCross && dj_slide == NOT_SLIDING) {
        if (callback_djtrack(opt_track_lb_offset)) {
            callback_enddjslider();
            dj_slide = SLIDE_OFF;
            comms_play_vag(17);
        }
    }

    TL_Get(opt_tracks_listbox->pText, opt_tracks_listbox->nDispBase + opt_track_lb_offset)->bSelected = 0;

    if (dj_slide == NOT_SLIDING) {
        if (controller[0]->Down) {
            if (button_repeat(&dj_button_repeat_counter[0], &dj_button_repeat_speed[0],
                    &dj_button_repeat_acceleration[0], &dj_button_repeat_max_speed[0])) {
                if (opt_tracks_listbox->nDispBase + opt_track_lb_offset < dj_num_tracks - 1) {
                    if (opt_track_lb_offset < 9) {
                        opt_track_lb_offset++;
                    } else {
                        LB_ScrollNext(opt_tracks_listbox);
                    }
                    comms_play_vag(1);
                }
            }
        }
        if (controller[0]->Up) {
            if (button_repeat(&dj_button_repeat_counter[0], &dj_button_repeat_speed[0],
                    &dj_button_repeat_acceleration[0], &dj_button_repeat_max_speed[0])) {
                if (opt_tracks_listbox->nDispBase + opt_track_lb_offset > 0) {
                    if (opt_track_lb_offset > 0) {
                        opt_track_lb_offset--;
                    } else if (opt_tracks_listbox->nDispBase > 0) {
                        LB_ScrollPrev(opt_tracks_listbox);
                    }
                    comms_play_vag(1);
                }
            }
        }
    }

    TL_Get(opt_tracks_listbox->pText, opt_tracks_listbox->nDispBase + opt_track_lb_offset)->bSelected = 1;

    if (tutorialmode == 0) {
        if (controller[0]->ONLeft) {
            if (dj_player != 1) {
                comms_play_vag(1);
            }
            dj_player = 1;
        }
        if (controller[0]->ONRight) {
            if (dj_player != 2) {
                comms_play_vag(1);
            }
            dj_player = 2;
        }
    }
}

/*
================
load_defaults

Settings of a deck from a saved song
================
*/
void load_defaults(int deck, int song, int volume, int effect, int filter, int group)
{
    dj_decks[deck].current_track = song;
    dj_decks[deck].volume = volume;
    dj_decks[deck].effects = effect;
    dj_decks[deck].low_pass_filter = filter;
    dj_decks[deck].group = group;
}

/*
================
load_group_defaults
================
*/
void load_group_defaults(int group, int mute, int volume)
{
    int i;

    for (i = 0; i < 2; i++) {
        dj_deck_group[i][group].volume = volume;
        dj_deck_group[i][group].mute = mute;
    }
}

const XY_ETC_JON pod_led_icon_info[8] = {
    { -78, -16, 40, 223, 255, 0, ICON_MIXER_SPINNER },
    { -4, -17, 40, 223, 255, 2, ICON_MIXER_SPINNER },
    { -3, 57, 40, 223, 255, 3, ICON_MIXER_SPINNER },
    { -77, 58, 40, 223, 255, 1, ICON_MIXER_SPINNER },
    { -17, -16, 40, 223, 255, 0, ICON_MIXER_SPINNER },
    { 57, -17, 40, 223, 255, 2, ICON_MIXER_SPINNER },
    { 58, 57, 40, 223, 255, 3, ICON_MIXER_SPINNER },
    { -16, 58, 40, 223, 255, 1, ICON_MIXER_SPINNER }
};

/*
================
int_pod_leds

Makes the light that turns round a pod: four triangles with one corner in the middle
================
*/
void int_pod_leds(int deck)
{
    TRI_LIST_SMOOTH *pTris;
    int c1;

    pod_led_tri[deck] = create_tri_list_smooth(4);
    pTris = pod_led_tri[deck];
    for (c1 = 0; c1 < 4; c1++) {
        pTris->tri_set->tri_list[c1].xyz1.z = 14001;
        pTris->tri_set->tri_list[c1].xyz2.z = 14001;
        pTris->tri_set->tri_list[c1].xyz3.z = 14001;
        *(long *) &pTris->tri_set->tri_list[c1].rgb1 = 0x3F80000060000000L;
        *(long *) &pTris->tri_set->tri_list[c1].rgb2 = 0x3F80000060000000L;
        *(long *) &pTris->tri_set->tri_list[c1].rgb3 = 0x3F80000060000000L;
    }
    *(long *) &pTris->tri_set->tri_list[0].rgb3 = 0x3F80000000000000L;
    for (c1 = 0; c1 < 4; c1++) {
        pod_led_icons[deck][c1] = BF_IconPrintUnManaged(pod_led_icon_info[c1].icon,
                pod_led_icon_info[c1].x + dj_decks_xyz[deck].x, pod_led_icon_info[c1].y + dj_decks_xyz[deck].y, 14000,
                pod_led_icon_info[c1].r | (pod_led_icon_info[c1].g << 8) | (pod_led_icon_info[c1].b << 16)
                | (128 << 24), pod_led_icon_info[c1].mirror);
    }
}

/*
================
pod_leds

Turns the light of a pod. The louder the deck, the less of it is covered
================
*/
void pod_leds(int deck, int volume, int x)
{
    TRI_LIST_SMOOTH *pTris;
    int c1;
    int alpha;
    float *angle;
    sceVu0FMATRIX MatZ;
    sceVu0FVECTOR point;
    sceVu0FVECTOR origin;

    alpha = (100 - volume) * 96 / 100;

    angle = &led_angle;

    pTris = pod_led_tri[deck];
    *(long *) &pTris->tri_set->tri_list[0].rgb3 = ((long) alpha << 24) | 0x3F80000000000000L;

    origin[0] = deck < 3 ? dj_decks_xyz[deck].x - 2 : dj_decks_xyz[deck].x + 57;
    origin[1] = dj_decks_xyz[deck].y + 59;

    sceVu0UnitMatrix(MatZ);
    sceVu0RotMatrixZ(MatZ, MatZ, *angle);

    for (c1 = 0; c1 < 4; c1++) {
        pTris->tri_set->tri_list[c1].xyz1.x = (((int) origin[0] + x) << 4) + 27648;
        pTris->tri_set->tri_list[c1].xyz1.y = ((int) origin[1] << 4) + 28672;
    }

    point[0] = -110.0f;
    point[1] = 0.0f;
    sceVu0ApplyMatrix(point, MatZ, point);
    pTris->tri_set->tri_list[0].xyz2.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
    pTris->tri_set->tri_list[0].xyz2.y = (((int) point[1] + (int) origin[1]) << 4) + 28672;
    pTris->tri_set->tri_list[3].xyz3.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
    pTris->tri_set->tri_list[3].xyz3.y = (((int) point[1] + (int) origin[1]) << 4) + 28672;

    point[0] = 0.0f;
    point[1] = -110.0f;
    sceVu0ApplyMatrix(point, MatZ, point);
    pTris->tri_set->tri_list[0].xyz3.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
    pTris->tri_set->tri_list[0].xyz3.y = (((int) point[1] + (int) origin[1]) << 4) + 28672;
    pTris->tri_set->tri_list[1].xyz2.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
    pTris->tri_set->tri_list[1].xyz2.y = (((int) point[1] + (int) origin[1]) << 4) + 28672;

    point[0] = 110.0f;
    point[1] = 0.0f;
    sceVu0ApplyMatrix(point, MatZ, point);
    pTris->tri_set->tri_list[1].xyz3.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
    pTris->tri_set->tri_list[1].xyz3.y = (((int) point[1] + (int) origin[1]) << 4) + 28672;
    pTris->tri_set->tri_list[2].xyz2.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
    pTris->tri_set->tri_list[2].xyz2.y = (((int) point[1] + (int) origin[1]) << 4) + 28672;

    point[0] = 0.0f;
    point[1] = 110.0f;
    sceVu0ApplyMatrix(point, MatZ, point);
    pTris->tri_set->tri_list[2].xyz3.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
    pTris->tri_set->tri_list[2].xyz3.y = (((int) point[1] + (int) origin[1]) << 4) + 28672;
    pTris->tri_set->tri_list[3].xyz2.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
    pTris->tri_set->tri_list[3].xyz2.y = (((int) point[1] + (int) origin[1]) << 4) + 28672;

    for (c1 = 0; c1 < 4; c1++) {
        pod_led_icons[deck][c1]->sprite_set->sprite_list[0].xyz2.x -= pod_led_icons[deck][c1]->sprite_set->sprite_list[0].xyz1.x;

        pod_led_icons[deck][c1]->sprite_set->sprite_list[0].xyz1.x = ((pod_led_icon_info[deck < 3 ? c1 : c1 + 4].x
                + dj_decks_xyz[deck].x + x) << 4) + 27648;
        pod_led_icons[deck][c1]->sprite_set->sprite_list[0].xyz2.x += pod_led_icons[deck][c1]->sprite_set->sprite_list[0].xyz1.x;
        render_sprite_list_tex(pod_led_icons[deck][c1]);
    }

    SetGsRegister(SCE_GS_ZBUF_1, g_nZOff);
    SetScissor(0, dj_decks_xyz[deck].y - 19, 640, dj_decks_xyz[deck].y + 131);
    render_tri_list_smooth(pTris);
    SetGsRegister(SCE_GS_ZBUF_1, g_nZOn);
    SetScissor(0, 0, 640, 512);
}

/*
================
destroy_pod_leds
================
*/
void destroy_pod_leds(int deck)
{
    int c1;

    free_tri_list_smooth(pod_led_tri[deck]);
    for (c1 = 0; c1 < 4; c1++) {
        free_sprite_list_tex(pod_led_icons[deck][c1]);
    }
}
