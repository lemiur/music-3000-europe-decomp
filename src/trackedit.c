// trackedit.c -- the track editor: the song as a grid with a row for each bar, 64 tracks for music, 5 for video, one
// for volume and one for tempo. Also the windows for the effects' parameters and for the changes of volume and tempo
// Four grids lie side by side and scroll together: video (its fifth track has the effects), numbers, volume and tempo
// (fx), music. Above each is a small one that mutes the tracks or deletes them. song_selection_mode: 0 nothing, 1 an
// area is being selected, 2 and 3 its ring menu opens, 5 an entry is chosen, 4 it is done, 6 the copy is being pasted.
// The hundreds say what was copied: 0x100 riffs, 0x200 volume or tempo, 0x300 video, 0x400 volume layers.
// trackedit_mode, the window at the bottom: 1 tempo, 2 effects, 3 volume, 4 automatic video. The top two bits of a
// track's entry: 0x8000 a riff starts here and goes on, 0x4000 its middle, 0xC000 its end, 0 it is one bar long.

#include "common.h"

enum {
    BPM_RAMP_1_ICON,
    BPM_RAMP_2_ICON,
    BPM_RAMP_3_ICON,
    BPM_VOL_ICON,
    NUM_BPM_ICONS
};
enum {
    BPM_SLIDER_1_LEFT_ARROW_ICON,
    BPM_SLIDER_2_LEFT_ARROW_ICON,
    BPM_SLIDER_1_RIGHT_ARROW_ICON,
    BPM_SLIDER_2_RIGHT_ARROW_ICON,
    BPM_SLIDERBAR_1_ICON,
    BPM_SLIDERBAR_2_ICON
};
enum {
    FX_1_OFF_ICON,
    FX_2_OFF_ICON,
    FX_3_OFF_ICON,
    FX_4_OFF_ICON,
    FX_ICON,
    NUM_FX_PARAMETER_ICONS
};

int ignore_start_playback = 0;
int DEFAULT_RIFF_WIDTH = 14;
int DEFAULT_RIFF_HEIGHT = 14;
int DEFAULT_RIFF_SPACING = 2;
int MUTE_TRACK_HEIGHT = 16;
int TRACK_NUMBER_WIDTH = 10;
int track_horiz_scroll = 0;
int riff_horiz_scroll = 0;
int playing_area = 0;
RIFF_COLOUR riff_colour[6][8] = {
    {
        { 0, 53, 58 },
        { 20, 71, 78 },
        { 47, 100, 102 },
        { 38, 104, 109 },
        { 68, 123, 128 },
        { 96, 145, 145 },
        { 97, 149, 155 },
        { 88, 155, 180 }
    },
    {
        { 122, 91, 15 },
        { 141, 98, 18 },
        { 175, 117, 5 },
        { 199, 134, 8 },
        { 218, 140, 2 },
        { 224, 150, 13 },
        { 235, 161, 26 },
        { 252, 153, 17 }
    },
    {
        { 112, 38, 39 },
        { 120, 49, 55 },
        { 127, 56, 58 },
        { 142, 71, 73 },
        { 153, 75, 81 },
        { 171, 87, 93 },
        { 178, 97, 102 },
        { 184, 103, 107 }
    },
    {
        { 7, 142, 7 },
        { 11, 154, 11 },
        { 11, 168, 11 },
        { 10, 168, 10 },
        { 11, 181, 11 },
        { 15, 182, 15 },
        { 10, 191, 10 },
        { 24, 204, 24 }
    },
    {
        { 122, 15, 91 },
        { 141, 18, 98 },
        { 175, 5, 117 },
        { 199, 8, 134 },
        { 218, 2, 140 },
        { 224, 13, 150 },
        { 235, 26, 161 },
        { 252, 17, 153 }
    },
    {
        { 91, 15, 122 },
        { 98, 18, 141 },
        { 117, 5, 175 },
        { 134, 8, 199 },
        { 140, 2, 218 },
        { 150, 13, 224 },
        { 161, 26, 235 },
        { 153, 17, 252 }
    }
};
int string_count = 0;
PALETTE *riff_palette = NULL;
int pasting_riff_nr = 0;
int trackedit_loop_frame = 0;
COPY_BUFFER *trackedit_copy_buffer = NULL;
int song_selection_mode = 0;
int trackedit_mode = 0;
int trackedit_bottom_window_x = 0;
int trackedit_bottom_window_y = 0;
int trackedit_bottom_window_z = 2900;
int trackedit_bottom_window_alpha = 127;
GRID *current_grid = NULL;
BPM_TRACK *fx_copy_buffer_items = NULL;
int pgazedebug = 0;
int TRACK_VIDEO_WIDTH;
int TRACK_FX_WIDTH;
GRID *song_grid;
GRID *video_grid;
GRID *fx_grid;
GRID *number_grid;
GRID *song_mute_grid;
GRID *video_mute_grid;
GRID *fx_mute_grid;
GRID *number_mute_grid;
FX_PARAMETERS fx_parameters[4];
int save_mute_track[64];
BPM_TRACK bpm_vol_editing;
BPM_TRACK undo_redo_bpm_vol_track;
int deletecolumn;
SPRITE_LIST *song_sprites;
SPRITE_LIST *video_sprites;
SPRITE_LIST *fx_sprites;
STRING_ITEM string_list[55];
int delete_riff_palette_index;
DOUGHNUT *trackedit_doughnut_area;
DOUGHNUT *trackedit_doughnut;
int lastbookmark;
int labelrow;
int bpm_vol_pasting;
int start_bpm_offset;
int end_bpm_offset;
int next_bpm;
int previous_bpm;
BPM_TRACK pasting_bpm_track;
int saved_spectrum_modes;
char label_undo_buffer[128];
int label_undo_row;
int bpm_vol_icon_id[NUM_BPM_ICONS];
BUTTON *bpm_vol_button[3];
int bpm_vol_cursor_over[3];
int bpm_vol_index;
int bpm_vol_max;
int bpm_vol_min;
int fx_parameters_icon_id[NUM_FX_PARAMETER_ICONS];
BUTTON *fx_parameters_button[4];
int fx_parameters_cursor_over[4];
int current_fx;
FX_PARAMETERS temp_fx_parameters[4];

/*
================
debugon
================
*/
int debugon(void)
{
    return pgazedebug;
}

/*
================
setdebug
================
*/
void setdebug(int x)
{
    pgazedebug = x;
}

/*
================
find_song_riff_head

Goes back to the row where a riff starts
================
*/
void find_song_riff_head(int *row, int column)
{
    int i;
    int riff_nr = song_data.track[column].riff[*row] & ~0xC000;

    for (i = *row; i >= 0; i--) {
        if (song_data.track[column].riff[i] == (riff_nr | 0x8000)) {
            *row = i;
            break;
        }
    }
}

/*
================
find_video_riff_head
================
*/
void find_video_riff_head(int *row, int column)
{
    int i;
    int riff_nr = video_data.Video_tracks[column].video_riff[*row] & ~0xC000;

    for (i = *row; i >= 0; i--) {
        if (video_data.Video_tracks[column].video_riff[i] == (riff_nr | 0x8000)) {
            *row = i;
            break;
        }
    }
}

/*
================
undo_redo_unuse_action
================
*/
int undo_redo_unuse_action(int a, int b, int c, int d, int e, int f)
{
    RiffUnUse(c, 0);
    if (!riff_ptr[c]) {
        int palette_index = find_palette_item(riff_palette, (void *) c);

        if (palette_index != -1) {
            remove_item_from_palette(riff_palette, palette_index);
        }

        if (c == pasting_riff_nr) {
            pasting_riff_nr = 0;
        }
    }

    return 0;
}

/*
================
undo_redo_use_action
================
*/
int undo_redo_use_action(int a, int b, int c, int d, int e, int f)
{
    RiffUse(c);

    return 0;
}

/*
================
undo_redo_paste_riff_in_track
================
*/
int undo_redo_paste_riff_in_track(int a, int b, int c, int d, int e, int f)
{
    paste_riff_in_track(c, b, a);
    undoredo_add_item(1, a, b, c, 0, 0, 0, undo_redo_paste_riff_in_track, undo_redo_delete_riff_from_track,
            undo_redo_use_action, undo_redo_unuse_action);
    update_grid(song_grid);
    return 0;
}

/*
================
undo_redo_delete_riff_from_track
================
*/
int undo_redo_delete_riff_from_track(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, a, b, c, 0, 0, 0, undo_redo_paste_riff_in_track, undo_redo_delete_riff_from_track,
            undo_redo_use_action, undo_redo_unuse_action);
    delete_riff_from_track(b, a);
    update_grid(song_grid);
    return 0;
}

/*
================
trackedit_undo_label_change
================
*/
int trackedit_undo_label_change(void)
{
    char t[128];
    int r;

    memset(t, 0, sizeof(t));
    strcpy(t, label_undo_buffer);
    r = label_undo_row;

    memset(label_undo_buffer, 0, sizeof(label_undo_buffer));
    if (song_data.label.label[r]) {
        strcpy(label_undo_buffer, song_data.label.label[r]);
    }

    set_label(r, t);

    reset_undo_buffer();
    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, trackedit_undo_label_change, NULL, NULL, NULL);

    return 0;
}

/*
================
trackedit_label_confirmed
================
*/
void trackedit_label_confirmed(char *the_text)
{
    memset(label_undo_buffer, 0, sizeof(label_undo_buffer));
    if (song_data.label.label[labelrow]) {
        strcpy(label_undo_buffer, song_data.label.label[labelrow]);
    }
    label_undo_row = labelrow;

    set_label(labelrow, the_text);
    update_grid(song_grid);
    update_grid(number_grid);

    reset_undo_buffer();
    undoredo_add_item(2, 0, 0, 0, 0, 0, 0, trackedit_undo_label_change, NULL, NULL, NULL);
}

/*
================
trackedit_rename_confirmed
================
*/
void trackedit_rename_confirmed(char *the_text)
{
    if (the_text) {
        strcpy(memcard_save_name, the_text);
    }
    trackedit_show_song_name();
}

/*
================
trackedit_rename
================
*/
void trackedit_rename(BUTTON *btn)
{
    qwerty_slide_out();
    qwerty_set_text(memcard_save_name);
    qwerty_set_confirm_callback(trackedit_rename_confirmed);
    qwerty_set_max_chars(20);
    qwerty_special_enabled = 0;
}

/*
================
trackedit_show_song_name
================
*/
void trackedit_show_song_name(void)
{
    set_scroll_name(memcard_save_name);
    set_title_click_action(trackedit_rename);
}

/*
================
initialise_bpm_vol_paste

Starts to draw a change of volume or tempo. next_bpm and previous_bpm are how far it may reach down and up
================
*/
void initialise_bpm_vol_paste(int start_point, int column, BPM_TRACK *previous_bpm_track, int new_entry)
{
    int i;
    BPM_TRACK *track = column ? track_envelopes.bpm_track : track_envelopes.vol_track;

    callback_startbpmpaste();

    bpm_vol_pasting = column ? 1 : 3;
    if (new_entry == 0) {
        bpm_vol_pasting |= 0x10;
    }
    start_bpm_offset = start_point;

    for (i = start_point + 1; i < 999; i++) {
        if (track[i].to) {
            next_bpm = i - start_point;
            break;
        }

        next_bpm = i - start_point;
    }

    for (i = start_point - 1; i >= 0; i--) {
        if (track[i].to) {
            previous_bpm = start_point - i - track[i].length + 1;
            break;
        }

        previous_bpm = start_point - i + 1;
    }
    memcpy(&pasting_bpm_track, previous_bpm_track, sizeof(pasting_bpm_track));

    if (new_entry) {
        pasting_bpm_track.from = track[i].to;
    }

    if (pasting_bpm_track.from <= pasting_bpm_track.to) {
        if (pasting_bpm_track.ramp_id % 2 == 0) {
            pasting_bpm_track.ramp_id--;
        }
        return;
    }
    if (pasting_bpm_track.ramp_id % 2 == 1) {
        pasting_bpm_track.ramp_id++;
    }
}

/*
================
process_trackedit_selection
================
*/
void process_trackedit_selection(GRID *grid)
{
    if (!grid) {
        return;
    }
    switch (song_selection_mode & 0xFF) {
    case 0:
        grid->selection.selection_mode = 0;
        grid->selection.sprite->nr_sprites = 0;
        break;
    case 1:
        {
            int row;
            int column;

            grid->selection.selection_mode = 1;

            if (over_grid(grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                if (grid_get_row_column_at_cursor(grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)) {
                    if (grid == fx_grid) {
                        grid->selection.column_end = grid->selection.column_start;
                    } else if (grid == video_grid) {
                        if (grid->selection.column_start == 4) {
                            grid->selection.column_end = grid->selection.column_start;
                        } else {
                            if (column >= 4) {
                                column = 3;
                            }
                            grid->selection.column_end = column;
                        }
                    } else {
                        grid->selection.column_end = column;
                    }
                    grid->selection.row_end = row;
                    if (*controller1.OFFcancel_btn) {
                        *controller1.OFFcancel_btn = 0;
                        song_selection_mode = 0;
                        set_pointer_bounds_to_default();
                    }
                    if (*controller1.ONaction_btn) {
                        song_selection_mode = 2;
                    }
                    process_doughnut_shortcut_keys(trackedit_doughnut_area);
                }
            }
            update_grid(grid);
        }
        break;
    case 2:
        reset_doughnut(trackedit_doughnut_area);
        current_doughnut = trackedit_doughnut_area;
        song_selection_mode = 3;
        break;
    case 3:
        if (process_doughnut(trackedit_doughnut_area) != -1) {
            song_selection_mode = (song_selection_mode & 0xF00) | 5;
        }
        break;
    case 5:
        if (process_doughnut(trackedit_doughnut_area) == -2) {
            if (trackedit_doughnut_area->chosen_opt == 6) {
                song_selection_mode = 1;
            } else {
                song_selection_mode = (song_selection_mode & 0xF00) | 4;
            }
            current_doughnut = NULL;
        }
        break;
    case 4:
        if (playing_area) {
            if (song_grid->playline.row > grid->selection.row_end || PS_get_song_mode() != 2) {
                int row;
                int cell_height;
                int thispos;

                row = grid->selection.row_start;
                cell_height = song_grid->columns->h + song_grid->columns->spacing;
                thispos = row * (DEFAULT_RIFF_HEIGHT + 2);

                video_grid->snap_to_y = video_grid->y_pos = thispos;
                fx_grid->snap_to_y = fx_grid->y_pos = thispos;
                number_grid->snap_to_y = number_grid->y_pos = thispos;
                song_grid->snap_to_y = song_grid->y_pos = thispos;

                song_grid->playline.start_row = row - song_grid->y_pos / cell_height;
                init_song_play(row);
                song_grid->changed = 1;
                song_grid->snap_y_on = 0;
                update_grid_playlines();
            }
        } else {
            if ((trackedit_doughnut_area->chosen_opt == 0 || trackedit_doughnut_area->chosen_opt == 1)
                    && trackedit_copy_buffer) {
                song_selection_mode = (song_selection_mode & 0xF00) | 6;
            } else {
                set_pointer_bounds_to_default();
                song_selection_mode = 0;
            }
        }

        break;
    case 6:
        update_grid(grid);
        if (*controller1.OFFcancel_btn) {
            *controller1.OFFcancel_btn = 0;
            song_selection_mode = 0;
            set_pointer_bounds_to_default();
        }
        if (trackedit_copy_buffer->total_nr_items == 0) {
            song_selection_mode = 0;
            set_pointer_bounds_to_default();
        }
        break;
    }
}

/*
================
DoGravityOnGrid
================
*/
static void DoGravityOnGrid(GRID *pGrid)
{
    int gx;
    int gy;
    int gw;
    int gh;

    if (grid_get_row_column_at_cursor(pGrid, pointer.x, pointer.y, NULL, NULL, &gx, &gy, &gw, &gh) == 1) {
        if (pGrid->x_pos == pGrid->snap_to_x && pGrid->y_pos == pGrid->snap_to_y) {
            check_gravity_point_manual(gx - 27648, gy - 28672, gw, gh);
        }
    }
}

/*
================
trackedit_process_grid_gravity
================
*/
void trackedit_process_grid_gravity(void)
{
    DoGravityOnGrid(song_grid);

    video_grid->snap_to_x = video_grid->x_pos;
    video_grid->snap_to_y = song_grid->snap_to_y;
    fx_grid->snap_to_x = fx_grid->x_pos;
    fx_grid->snap_to_y = song_grid->snap_to_y;
    number_grid->snap_to_x = number_grid->x_pos;
    number_grid->snap_to_y = song_grid->snap_to_y;

    DoGravityOnGrid(video_grid);
    DoGravityOnGrid(fx_grid);
    DoGravityOnGrid(number_grid);
    DoGravityOnGrid(song_mute_grid);
    DoGravityOnGrid(video_mute_grid);
    DoGravityOnGrid(fx_mute_grid);
    DoGravityOnGrid(number_mute_grid);
}

/*
================
get_song_grid
================
*/
GRID *get_song_grid(void)
{
    return song_grid;
}

/*
================
get_song_mute_grid
================
*/
GRID *get_song_mute_grid(void)
{
    return song_mute_grid;
}

/*
================
get_video_mute_grid
================
*/
GRID *get_video_mute_grid(void)
{
    return video_mute_grid;
}

/*
================
update_grid_playlines
================
*/
void update_grid_playlines(void)
{
    number_grid->changed = fx_grid->changed = video_grid->changed = song_grid->changed;

    number_grid->playline.on = fx_grid->playline.on = video_grid->playline.on = song_grid->playline.on;
    number_grid->playline.row = fx_grid->playline.row = video_grid->playline.row = song_grid->playline.row;
    number_grid->playline.column = fx_grid->playline.column = video_grid->playline.column = song_grid->playline.column;
    number_grid->playline.r = fx_grid->playline.r = video_grid->playline.r = song_grid->playline.r;
    number_grid->playline.g = fx_grid->playline.g = video_grid->playline.g = song_grid->playline.g;
    number_grid->playline.b = fx_grid->playline.b = video_grid->playline.b = song_grid->playline.b;
    number_grid->playline.a = fx_grid->playline.a = video_grid->playline.a = song_grid->playline.a;

    number_grid->playline.start_row =
            fx_grid->playline.start_row = video_grid->playline.start_row = song_grid->playline.start_row;
    number_grid->playline.sub_position =
            fx_grid->playline.sub_position = video_grid->playline.sub_position = song_grid->playline.sub_position;
    number_grid->playline.max_sub_position =
            fx_grid->playline.max_sub_position =
            video_grid->playline.max_sub_position = song_grid->playline.max_sub_position;
}

/*
================
deletevideocolumn_doit
================
*/
void deletevideocolumn_doit(void)
{
    int i;
    int r;

    reset_undo_buffer();
    for (i = 0; i < 999; i++) {
        r = get_video_info(i, deletecolumn) & ~0xC000;
        if (r <= 0) {
            continue;
        }
        undoredo_add_item(2, deletecolumn, i, r, 0, 0, 0, undo_redo_video_paste_riff_in_track,
                undo_redo_video_delete_riff_from_track, undo_redo_VIDEO_use_action, undo_redo_VIDEO_unuse_action);
        delete_video_riff_from_track(i, deletecolumn);
    }
    update_grid(video_grid);
    update_grid(fx_grid);
    update_grid(number_grid);
    update_grid(song_grid);
}

/*
================
deletevideocolumn
================
*/
void deletevideocolumn(void)
{
    Kill_Messages();
    Create_Message2(1, DELETE_TRACK_ARE_YOU_SURE, 1, 1, 1, deletevideocolumn_doit, NULL);
}

/*
================
deletenumbercolumn_doit
================
*/
void deletenumbercolumn_doit(void)
{
    int i;

    reset_undo_buffer();
    for (i = 0; i < 999; i++) {
    }

    update_grid(video_grid);
    update_grid(fx_grid);
    update_grid(number_grid);
    update_grid(song_grid);
}

/*
================
deletenumbercolumn
================
*/
void deletenumbercolumn(void)
{
    Kill_Messages();
    Create_Message2(1, DELETE_TRACK_ARE_YOU_SURE, 1, 1, 1, deletenumbercolumn_doit, NULL);
}

/*
================
deletefxcolumn_doit
================
*/
void deletefxcolumn_doit(void)
{
    int i;
    int r;

    reset_undo_buffer();
    for (i = 1; i < 999; i++) {
        if (deletecolumn == 0) {
            r = track_envelopes.vol_track[i].ramp_id;
        } else {
            r = track_envelopes.bpm_track[i].ramp_id;
        }
        if (r == 0) {
            continue;
        }
        delete_bpm_vol_track_env(i, deletecolumn, 0, 1);
    }

    bpm_update_fast_lookup();

    update_grid(video_grid);
    update_grid(fx_grid);
    update_grid(number_grid);
    update_grid(song_grid);
}

/*
================
deletefxcolumn
================
*/
void deletefxcolumn(void)
{
    Kill_Messages();
    Create_Message2(1, DELETE_TRACK_ARE_YOU_SURE, 1, 1, 1, deletefxcolumn_doit, NULL);
}

/*
================
deletesongcolumn_doit
================
*/
void deletesongcolumn_doit(void)
{
    int i;
    int r;

    reset_undo_buffer();
    for (i = 0; i < 999; i++) {
        r = get_song_info(i, deletecolumn) & ~0xC000;
        if (r <= 0) {
            continue;
        }
        undoredo_add_item(2, deletecolumn, i, r, 0, 0, 0, undo_redo_paste_riff_in_track,
                undo_redo_delete_riff_from_track, undo_redo_use_action, undo_redo_unuse_action);
        delete_riff_from_track(i, deletecolumn);
    }
    update_grid(video_grid);
    update_grid(fx_grid);
    update_grid(number_grid);
    update_grid(song_grid);
}

/*
================
deletesongcolumn
================
*/
void deletesongcolumn(void)
{
    Kill_Messages();
    Create_Message2(1, DELETE_TRACK_ARE_YOU_SURE, 1, 1, 1, deletesongcolumn_doit, NULL);
}

/*
================
find_begining_of_video_riff
================
*/
int find_begining_of_video_riff(int column, int row, int riff_nr)
{
    int i;

    if ((video_data.Video_tracks[column].video_riff[row] & 0xC000) == 0x8000) {
        return row;
    } else {
        for (i = row; i > row - 16; i--) {
            if ((video_data.Video_tracks[column].video_riff[i] & 0xC000) == 0x8000) {
                return i;
            }
        }
    }
    return 0;
}

/*
================
find_begining_of_song_riff
================
*/
int find_begining_of_song_riff(int column, int row, int riff_nr)
{
    int i;

    if ((song_data.track[column].riff[row] & 0xC000) == 0x8000) {
        return row;
    } else {
        for (i = row; i > row - 16; i--) {
            if ((song_data.track[column].riff[i] & 0xC000) == 0x8000) {
                return i;
            }
        }
    }
    return 0;
}

/*
================
trackedit_loop
================
*/
int trackedit_loop(void)
{
    int x = 0;
    int y = 0;
    int row;
    int column;
    int cell_height;
    int bpm;
    int beat;
    int song_cell;
    int riff_start = 0;
    int i;

    if (trackedit_loop_frame == frame_cnt) {
        return -1;
    }
    trackedit_loop_frame = frame_cnt;

    if (playing_song && PS_get_song_mode() != 2) {
        stop_song_play(0);
        song_grid->playline.on = 0;
        song_grid->changed = 1;
        song_grid->snap_y_on = 1;
        update_grid_playlines();
    } else if (controller1.Start && playing_song == 0) {
        if (controller1.ONUp) {
            comms_play_vag(1);
            ignore_start_playback = 1;

            video_grid->snap_to_y = video_grid->y_pos = 0;
            fx_grid->snap_to_y = fx_grid->y_pos = 0;
            number_grid->snap_to_y = number_grid->y_pos = 0;
            song_grid->snap_to_y = song_grid->y_pos = 0;
            update_grid(video_grid);
            update_grid(fx_grid);
            update_grid(number_grid);
            update_grid(song_grid);
        }
        if (controller1.ONDown) {
            comms_play_vag(1);
            ignore_start_playback = 1;

            row = get_last_song_pos(1, 1, 1) * (DEFAULT_RIFF_HEIGHT + 2);
            video_grid->snap_to_y = video_grid->y_pos = row;
            fx_grid->snap_to_y = fx_grid->y_pos = row;
            number_grid->snap_to_y = number_grid->y_pos = row;
            song_grid->snap_to_y = song_grid->y_pos = row;
            update_grid(video_grid);
            update_grid(fx_grid);
            update_grid(number_grid);
            update_grid(song_grid);
        }
    }

    if (controller1.OFFStart && ignore_start_playback) {
        ignore_start_playback = 0;
    } else if (controller1.OFFStart && playing_song) {
        stop_song_play(1);
        song_grid->playline.on = 0;
        song_grid->changed = 1;
        song_grid->snap_y_on = 1;
        update_grid_playlines();
        controller1.OFFStart = 0;

        if (playing_area) {
            if (song_grid->overgrid.found) {
                for (i = 0; i < 64; i++) {
                    song_data.track_header[i].track_mute = save_mute_track[i];
                }
                update_grid(song_mute_grid);
            } else if (video_grid->overgrid.found) {
                for (i = 0; i < 4; i++) {
                    video_data.Video_tracks[i].mute = save_mute_track[i];
                }
                update_grid(video_mute_grid);
            }
        }
        playing_area = 0;
    } else if (controller1.OFFStart && playing_song == 0 && !current_doughnut && trackedit_mode == 0
            && message_active == 0 && (song_selection_mode == 0 || song_selection_mode == 1)
            && (layers_displayed == 0 || (layers_displayed && resizing_selected_layer == 0
            && editing_selected_layer == 0))) {
        int s;
        int v;
        int f;
        int n;
        int start_pos;

        s = 0;
        v = 0;
        f = 0;
        n = 0;
        start_pos = 0;

        playing_area = 0;

        if ((s = over_grid(song_grid, pointer.x >> 4, pointer.y >> 4))
                || (v = over_grid(video_grid, pointer.x >> 4, pointer.y >> 4))
                || (f = over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4))
                || (n = over_grid(number_grid, pointer.x >> 4, pointer.y >> 4))) {
            GRID *grid;

            grid = NULL;
            if (s) {
                grid = song_grid;
            } else if (v) {
                grid = video_grid;
            } else if (f) {
                grid = fx_grid;
            } else if (n) {
                grid = number_grid;
            }
            cell_height = song_grid->columns->h + song_grid->columns->spacing;
            if (grid_get_row_column_at_cursor(grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)) {
                if (song_selection_mode == 1) {
                    int i;
                    int thispos;

                    song_selection_mode = 4;

                    playing_area = 1;

                    if (grid->selection.row_start > grid->selection.row_end) {
                        i = grid->selection.row_start;
                        grid->selection.row_start = grid->selection.row_end;
                        grid->selection.row_end = i;
                    }

                    if (grid->selection.column_start > grid->selection.column_end) {
                        i = grid->selection.column_start;
                        grid->selection.column_start = grid->selection.column_end;
                        grid->selection.column_end = i;
                    }

                    row = grid->selection.row_start;
                    column = grid->selection.column_start;

                    thispos = row * (DEFAULT_RIFF_HEIGHT + 2);

                    video_grid->snap_to_y = video_grid->y_pos = thispos;
                    fx_grid->snap_to_y = fx_grid->y_pos = thispos;
                    number_grid->snap_to_y = number_grid->y_pos = thispos;
                    song_grid->snap_to_y = song_grid->y_pos = thispos;

                    update_grid(video_grid);
                    update_grid(fx_grid);
                    update_grid(number_grid);
                    update_grid(song_grid);

                    if (s) {
                        for (i = 0; i < 64; i++) {
                            save_mute_track[i] = song_data.track_header[i].track_mute;
                            song_track_mute(i);
                            if (i >= grid->selection.column_start && i <= grid->selection.column_end) {
                                song_track_unmute(i);
                            }
                        }
                        update_grid(song_mute_grid);
                    } else if (v) {
                        for (i = 0; i < 4; i++) {
                            save_mute_track[i] = video_data.Video_tracks[i].mute;
                            video_data.Video_tracks[i].mute = 1;
                            if (i >= grid->selection.column_start && i <= grid->selection.column_end) {
                                video_data.Video_tracks[i].mute = 0;
                            }
                        }
                        update_grid(video_mute_grid);
                    }
                }
                start_pos = row;
                song_grid->playline.start_row = start_pos - song_grid->y_pos / cell_height;
            }
            song_grid->playline.max_sub_position = PS_notes_per_beat * PS_beats_per_bar * 32;
            song_grid->playline.on = 1;
            song_grid->playline.g = 128;
            song_grid->playline.a = 64;
            init_song_play(row);
            song_grid->changed = 1;
            song_grid->snap_y_on = 0;
            update_grid_playlines();
        } else if (over_full_screen == 1) {
            cell_height = song_grid->columns->h + song_grid->columns->spacing;

            row = song_grid->y_pos / cell_height;
            start_pos = row;

            song_grid->playline.max_sub_position = PS_notes_per_beat * PS_beats_per_bar * 32;
            song_grid->playline.start_row = start_pos - song_grid->y_pos / cell_height;
            song_grid->playline.on = 1;
            song_grid->playline.g = 128;
            song_grid->playline.a = 64;
            init_song_play(row);
            song_grid->changed = 1;
            song_grid->snap_y_on = 0;
            update_grid_playlines();
        }
    }
    if (playing_song) {
        cell_height = song_grid->columns->h + song_grid->columns->spacing;
        song_cell = PS_get_song_position() * cell_height;
        y = -song_grid->y_pos;
        y += song_cell - song_grid->playline.start_row * cell_height;
        song_grid->playline.row = PS_get_song_position();
        song_grid->changed = 1;
        bpm = PS_get_current_bpm();
        Set_Bpm_At_Pointer(bpm);
        beat = PS_get_the_beat();
        Set_Bpm_Light(beat);
    }

    if (playing_song && controller1.OFFSelect) {
        if (over_grid(video_mute_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (grid_get_row_column_at_cursor(video_mute_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                    NULL, NULL)) {
                video_mute_track(column);
                update_grid(video_mute_grid);
                comms_play_vag(1);
            }
        }
        if (over_grid(song_mute_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (grid_get_row_column_at_cursor(song_mute_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                    NULL, NULL)) {
                if (get_song_track_mute_status(column)) {
                    song_track_unmute(column);
                } else {
                    song_track_mute(column);
                }
                update_grid(song_mute_grid);
                comms_play_vag(1);
            }
        }
    }

    prime_grid_scroll(song_grid);
    prime_grid_scroll(video_grid);
    prime_grid_scroll(fx_grid);
    prime_grid_scroll(number_grid);
    prime_grid_scroll(song_mute_grid);
    prime_grid_scroll(video_mute_grid);
    prime_grid_scroll(fx_mute_grid);
    prime_grid_scroll(number_mute_grid);

    if (trackedit_mode == 0 && message_active == 0 && !current_doughnut && controller1.Start == 0
            && (layers_displayed == 0 || (layers_displayed && editing_selected_layer == 0))) {
        if (options.track_scroll_v_h == 0) {
            if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4) == 1
                    || over_grid(video_grid, pointer.x >> 4, pointer.y >> 4) == 1
                    || over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4) == 1
                    || over_grid(number_grid, pointer.x >> 4, pointer.y >> 4) == 1
                    || over_grid(song_mute_grid, pointer.x >> 4, pointer.y >> 4) == 1
                    || over_grid(video_mute_grid, pointer.x >> 4, pointer.y >> 4) == 1
                    || over_grid(fx_mute_grid, pointer.x >> 4, pointer.y >> 4) == 1
                    || over_grid(number_mute_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                int gravity;

                gravity = 1;

                if (controller1.Left) {
                    x = -(controller1.Left >> 4);
                    gravity = 0;
                }
                if (controller1.Right) {
                    x = controller1.Right >> 4;
                    gravity = 0;
                }
                if (playing_song == 0 && controller1.Up) {
                    y = -(controller1.Up >> 4);
                    gravity = 0;
                }
                if (playing_song == 0 && controller1.Down) {
                    y = controller1.Down >> 4;
                    gravity = 0;
                }
                if (gravity) {
                    trackedit_process_grid_gravity();
                }
            }
        } else if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(video_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(number_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(song_mute_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(video_mute_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(fx_mute_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(number_mute_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
            int gravity;

            gravity = 1;

            if (controller1.Up) {
                x = -(controller1.Up >> 4);
                gravity = 0;
            }
            if (controller1.Down) {
                x = controller1.Down >> 4;
                gravity = 0;
            }
            if (playing_song == 0 && controller1.Left) {
                y = -(controller1.Left >> 4);
                gravity = 0;
            }
            if (playing_song == 0 && controller1.Right) {
                y = controller1.Right >> 4;
                gravity = 0;
            }
            if (gravity) {
                trackedit_process_grid_gravity();
            }
        }
    }
    scroll_grid_position(song_grid, x, y);

    song_mute_grid->last_x_scroll = song_grid->last_x_scroll;
    song_mute_grid->x_pos = song_grid->x_pos;
    song_mute_grid->changed = song_grid->changed;
    song_mute_grid->scrolled = song_grid->scrolled;

    video_grid->last_y_scroll = fx_grid->last_y_scroll = number_grid->last_y_scroll = song_grid->last_y_scroll;
    video_grid->y_pos = fx_grid->y_pos = number_grid->y_pos = song_grid->y_pos;
    video_grid->changed = fx_grid->changed = number_grid->changed = song_grid->changed;
    video_grid->scrolled = fx_grid->scrolled = number_grid->scrolled = song_grid->scrolled;
    video_grid->snap_to_y = fx_grid->snap_to_y = number_grid->snap_to_y = song_grid->snap_to_y;

    update_grid_playlines();

    update_grid_sprites(song_grid, pointer.x, pointer.y);
    update_grid_sprites(video_grid, pointer.x, pointer.y);
    update_grid_sprites(fx_grid, pointer.x, pointer.y);
    update_grid_sprites(number_grid, pointer.x, pointer.y);
    update_grid_sprites(song_mute_grid, pointer.x, pointer.y);
    update_grid_sprites(video_mute_grid, pointer.x, pointer.y);
    update_grid_sprites(fx_mute_grid, pointer.x, pointer.y);
    update_grid_sprites(number_mute_grid, pointer.x, pointer.y);

    if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)) {
        Set_Bpm_At_Pointer(get_bpm_at_cursor(row));
    } else if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)) {
        Set_Bpm_At_Pointer(get_bpm_at_cursor(row));
    } else if (grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)) {
        if (bpm_vol_pasting == 0 || column == 0) {
            Set_Bpm_At_Pointer(get_bpm_at_cursor(row));
        }
    } else if (grid_get_row_column_at_cursor(number_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
            NULL, NULL)) {
        Set_Bpm_At_Pointer(get_bpm_at_cursor(row));
    }
    if (layers_displayed == 0 && !current_doughnut && trackedit_mode == 0 && playing_song == 0 && message_active == 0) {
        if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (*controller1.OFFaccept_btn && song_selection_mode == 0) {
                if (options.riff_edit_on_off) {
                    if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                            NULL, NULL)) {
                        int riff_nr;
                        int max_riff_length;

                        callback_startriff();
                        riff_nr = get_song_info(row, column) & ~0xC000;
                        max_riff_length = get_max_riff_length(row, column);
                        prime_riffedit(riff_nr, max_riff_length, row, column);
                        scePrintf("riff_nr to edit = %d\n", riff_nr);
                        update_grid(song_grid);
                        ToolTip_SetMode(2, 2);

                        set_gamemode(riffedit_loop);
                    }
                }
            }

            if (*controller1.ONdelete_btn) {
                if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    if (song_selection_mode == 0) {
                        int riff_nr;

                        riff_nr = get_song_info(row, column) & ~0xC000;
                        if (riff_nr) {
                            reset_undo_buffer();
                            riff_start = row;
                            if (riff_ptr[riff_nr]->nr_bars >= 2) {
                                riff_start = find_begining_of_song_riff(column, row, riff_nr);
                            }

                            undoredo_add_item(2, column, riff_start, riff_nr, 0, 0, 0, undo_redo_paste_riff_in_track,
                                    undo_redo_delete_riff_from_track, undo_redo_use_action, undo_redo_unuse_action);
                            delete_riff_from_track(row, column);
                            update_grid(song_grid);
                            comms_play_vag(1);
                        } else {
                            comms_play_vag(0);
                        }
                    } else if (song_selection_mode == 1) {
                        comms_play_vag(1);
                        trackedit_doughnut_area->option[0].action(2);
                        trackedit_doughnut_area->chosen_opt = 2;
                    }
                }
            }

            if (*controller1.ONaction_btn) {
                if (song_selection_mode == 0 || song_selection_mode == 4) {
                    if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                            NULL, NULL)) {
                        if (!get_song_info(row, column)) {
                            if (pasting_riff_nr) {
                                if (paste_riff_in_track(pasting_riff_nr, row, column) != -1) {
                                    reset_undo_buffer();
                                    undoredo_add_item(1, column, row, pasting_riff_nr, 0, 0, 0,
                                            undo_redo_paste_riff_in_track, undo_redo_delete_riff_from_track,
                                            undo_redo_use_action, undo_redo_unuse_action);
                                    update_grid(song_grid);
                                    comms_play_vag(1);
                                }
                            } else {
                                comms_play_vag(0);
                            }
                        } else {
                            reset_doughnut(trackedit_doughnut);
                            current_doughnut = trackedit_doughnut;
                        }
                    }
                } else if (song_selection_mode == 0x106) {
                    int cursor_offset;
                    int cursor_track;

                    grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &cursor_offset, &cursor_track, NULL,
                            NULL, NULL, NULL);
                    paste_area_song(cursor_track, cursor_offset);

                    update_grid(song_grid);
                }
            }
        }

        if (over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (*controller1.OFFaccept_btn && song_selection_mode == 0) {
                if (options.videoeditor_on_off) {
                    if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                            NULL, NULL)) {
                        int riff_nr;

                        riff_nr = get_video_info(row, column) & 0x3FFF;

                        callback_startvideoriff();
                        if (column == 4) {
                            vfx_init(riff_nr, column, row);
                            ToolTip_SetMode(2, 4);
                        } else {
                            init_Video_Riff_Edit(riff_nr, column, row);
                            ToolTip_SetMode(2, 3);
                        }
                        *controller1.OFFaccept_btn = 0;
                    }
                }
            }

            if (*controller1.ONdelete_btn) {
                if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    if (song_selection_mode == 0) {
                        int riff_nr;

                        riff_nr = get_video_info(row, column) & ~0xC000;
                        if (riff_nr) {
                            reset_undo_buffer();

                            riff_start = row;
                            if (vid_riff_ptr[riff_nr]->length >= 2) {
                                riff_start = find_begining_of_video_riff(column, row, riff_nr);
                            }

                            undoredo_add_item(2, column, riff_start, riff_nr, 0, 0, 0,
                                    undo_redo_video_paste_riff_in_track, undo_redo_video_delete_riff_from_track,
                                    undo_redo_VIDEO_use_action, undo_redo_VIDEO_unuse_action);
                            delete_video_riff_from_track(row, column);
                            update_grid(song_grid);
                            update_grid(video_grid);
                            comms_play_vag(1);
                        } else {
                            comms_play_vag(0);
                        }
                    } else if (song_selection_mode == 1) {
                        trackedit_doughnut_area->option[0].action(2);
                        trackedit_doughnut_area->chosen_opt = 2;
                    }
                }
            }

            if (*controller1.ONaction_btn) {
                if (song_selection_mode == 0 || song_selection_mode == 4) {
                    if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                            NULL, NULL)) {
                        int riff_nr;

                        riff_nr = get_video_info(row, column);
                        if (riff_nr == 0) {
                            if (video_paste_riff) {
                                if (paste_video_riff_in_track(video_paste_riff, row, column) != -1) {
                                    reset_undo_buffer();

                                    undoredo_add_item(1, column, row, video_paste_riff, 0, 0, 0,
                                            undo_redo_video_paste_riff_in_track, undo_redo_video_delete_riff_from_track,
                                            undo_redo_VIDEO_use_action, undo_redo_VIDEO_unuse_action);
                                    update_grid(video_grid);
                                    update_grid(song_grid);
                                    comms_play_vag(1);
                                }
                            }
                        } else {
                            reset_doughnut(trackedit_doughnut);
                            current_doughnut = trackedit_doughnut;
                        }
                    } else {
                        comms_play_vag(0);
                    }
                } else if (song_selection_mode == 0x306) {
                    int cursor_offset;
                    int cursor_track;

                    grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &cursor_offset, &cursor_track, NULL,
                            NULL, NULL, NULL);
                    paste_area_video(cursor_track, cursor_offset);

                    update_grid(video_grid);
                    update_grid(song_grid);
                    callback_exit();
                }
            }
        }

        if (over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (*controller1.ONaction_btn) {
                if (grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    if (song_selection_mode == 0 || song_selection_mode == 4) {
                        BPM_TRACK *track;
                        int i;
                        int x1;
                        int x2;
                        int y1;
                        int y2;

                        track = column ? track_envelopes.bpm_track : track_envelopes.vol_track;

                        if (track[row].ramp_id == 0) {
                            for (i = row - 1; i >= 0; i--) {
                                if (track[i].to) {
                                    initialise_bpm_vol_paste(row, column, &track[i], 1);
                                    break;
                                }
                            }
                        } else {
                            row = bpm_vol_find_riff_head(column, row);
                            initialise_bpm_vol_paste(row, column, &track[row], 0);
                            reset_undo_buffer();
                            undoredo_add_item(2, column, row, 0, 1, 0, 0, undo_redo_bpm_env_resize, NULL, NULL, NULL);

                            memcpy(&undo_redo_bpm_vol_track, &track[row], sizeof(undo_redo_bpm_vol_track));
                            delete_bpm_vol_track_env(row, column, 1, 0);
                        }

                        if (*fx_grid->pVScroll) {
                            x1 = fx_grid->x + 1;
                            y1 = fx_grid->y + 1 + (fx_grid->rows->w + fx_grid->rows->spacing) * column;
                            x2 = fx_grid->x + fx_grid->w - 1;
                            y2 = y1 + fx_grid->rows->h - 2;
                        } else {
                            x1 = fx_grid->x + 1 + (fx_grid->columns->w + fx_grid->columns->spacing) * column;
                            y1 = fx_grid->y + 1;
                            x2 = x1 + fx_grid->columns->w - 2;
                            y2 = fx_grid->y + fx_grid->h - 1;
                        }
                        set_pointer_bounds(x1 << 4, y1 << 4, x2 << 4, y2 << 4);
                    } else if (song_selection_mode == 0x206) {
                        int cursor_offset;
                        int cursor_track;

                        grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &cursor_offset, &cursor_track,
                                NULL, NULL, NULL, NULL);
                        paste_area_fx(cursor_track, cursor_offset);
                        update_grid(fx_grid);
                    }
                }
            }

            if (*controller1.OFFaccept_btn) {
                if (grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    if (song_selection_mode == 0 || song_selection_mode == 4) {
                        BPM_TRACK *track;

                        track = column ? track_envelopes.bpm_track : track_envelopes.vol_track;
                        if (track[row].ramp_id) {
                            int i;

                            for (i = row; i >= 0; i--) {
                                if (track[i].ramp_id & 0xF) {
                                    bpm_vol_parameters_init(i, column);
                                    break;
                                }
                            }
                        }
                    }
                }
            }

            if (*controller1.ONdelete_btn) {
                if (grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    if (song_selection_mode == 0) {
                        BPM_TRACK *p_track;

                        p_track = column ? track_envelopes.bpm_track : track_envelopes.vol_track;
                        row = bpm_vol_find_riff_head(column, row);
                        if (row != -1 && row) {
                            reset_undo_buffer();
                            undoredo_add_item(2, column, row, 0, 0, 0, 0, undo_redo_bpm_env_delete, NULL, NULL, NULL);

                            memcpy(&undo_redo_bpm_vol_track, &p_track[row], sizeof(undo_redo_bpm_vol_track));
                            delete_bpm_vol_track_env(row, column, 0, 0);
                            update_grid(fx_grid);
                            comms_play_vag(1);
                        } else if (row == 0) {
                            comms_play_vag(0);
                        }
                    } else if (song_selection_mode == 1) {
                        trackedit_doughnut_area->option[0].action(2);
                        trackedit_doughnut_area->chosen_opt = 2;
                    }
                }
            }

            if (grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)) {
                int r;
                int overblock;
                char pgmbuffer[32];

                overblock = 0;
                if (column == 0 && track_envelopes.vol_track[row].ramp_id > 0) {
                    overblock = 1;
                }
                if (column == 1 && track_envelopes.bpm_track[row].ramp_id > 0) {
                    overblock = 1;
                }
                for (r = row; r >= 0; r--) {
                    if (column == 0 && track_envelopes.vol_track[r].ramp_id > 0
                            && track_envelopes.vol_track[r].ramp_id < 16) {
                        if (overblock) {
                            sprintf(pgmbuffer, "%s %d%%-%d%%", language[TOOL_TIP_0478].string,
                                    track_envelopes.vol_track[r].from / 327, track_envelopes.vol_track[r].to / 327);
                        } else {
                            sprintf(pgmbuffer, "%s %d%%", language[TOOL_TIP_0478].string,
                                    track_envelopes.vol_track[r].to / 327);
                        }
                        TT_show_string(pgmbuffer);
                        break;
                    }

                    if (column == 1 && track_envelopes.bpm_track[r].ramp_id > 0
                            && track_envelopes.bpm_track[r].ramp_id < 16) {
                        if (overblock) {
                            sprintf(pgmbuffer, "%s %d-%d", language[TOOL_TIP_0479].string,
                                    track_envelopes.bpm_track[r].from, track_envelopes.bpm_track[r].to);
                        } else {
                            sprintf(pgmbuffer, "%s %d", language[TOOL_TIP_0479].string,
                                    track_envelopes.bpm_track[r].to);
                        }
                        TT_show_string(pgmbuffer);
                        break;
                    }
                }
            }
        }

        if (bpm_vol_pasting) {
            update_grid(fx_grid);
            if (*controller1.OFFaction_btn) {
                if (over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)) {
                    if (grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                            NULL, NULL)) {
                        int length;
                        int max_length;

                        end_bpm_offset = row;

                        if (!callback_bpmpasteokay(row, column)) {
                            scePrintf("BAD BPM RIFF\n");
                        } else {
                            scePrintf("COOL BPM RIFF\n");
                            if (start_bpm_offset > end_bpm_offset) {
                                max_length = previous_bpm;
                            } else {
                                max_length = next_bpm;
                            }
                            length = abs(end_bpm_offset - start_bpm_offset) + 1;

                            if (length > max_length) {
                                length = max_length;
                                if (start_bpm_offset > end_bpm_offset) {
                                    end_bpm_offset = start_bpm_offset;
                                    start_bpm_offset = start_bpm_offset - length + 1;
                                }
                            } else if (start_bpm_offset > end_bpm_offset) {
                                int temp;

                                temp = start_bpm_offset;
                                start_bpm_offset = end_bpm_offset;
                                end_bpm_offset = temp;
                            }
                            new_bpm_vol_track_env(start_bpm_offset, length, pasting_bpm_track.from,
                                    pasting_bpm_track.to, pasting_bpm_track.ramp_id, column);

                            update_grid(fx_grid);

                            if (!(bpm_vol_pasting & 0x10)) {
                                bpm_vol_parameters_init(start_bpm_offset, column);
                                reset_undo_buffer();
                                undoredo_add_item(2, column, start_bpm_offset, 1, 0, 0, 0, undo_redo_bpm_env_delete,
                                        NULL, NULL, NULL);

                                memset(&undo_redo_bpm_vol_track, 0, sizeof(undo_redo_bpm_vol_track));
                            }
                        }
                    }
                }
                set_pointer_bounds_to_default();
                bpm_vol_pasting = 0;
            }
        }

        if (over_grid(fx_mute_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (grid_get_row_column_at_cursor(fx_mute_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                    NULL, NULL)) {
                if (*controller1.OFFdelete_btn) {
                    deletecolumn = column;
                    deletefxcolumn();
                    comms_play_vag(1);
                }
            }
        }

        if (over_grid(number_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (grid_get_row_column_at_cursor(number_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                    NULL, NULL)) {
                if (*controller1.ONaction_btn) {
                    comms_play_vag(1);
                    toggle_bookmark(row);
                    update_grid(number_grid);
                    update_grid(song_grid);
                    lastbookmark = 0;
                }

                if (song_data.label.label[row]) {
                    TT_show_string(song_data.label.label[row]);
                }

                if (*controller1.OFFaccept_btn) {
                    callback_songlabel();
                    labelrow = row;
                    qwerty_slide_out();
                    qwerty_set_text(song_data.label.label[labelrow]);
                    qwerty_set_confirm_callback(trackedit_label_confirmed);
                    qwerty_set_max_chars(20);
                    comms_play_vag(1);
                }
            }
        }

        if (over_grid(number_mute_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (*controller1.ONaction_btn) {
                int thisbookmark;
                int thispos;

                callback_gotobookmark();
                thisbookmark = get_next_bookmark(lastbookmark);
                if (thisbookmark < 0) {
                    thisbookmark = get_next_bookmark(0);
                }
                if (thisbookmark < 0) {
                    comms_play_vag(0);
                    lastbookmark = 0;
                    scePrintf("No Bookmark Found\n");
                } else {
                    comms_play_vag(1);

                    lastbookmark = thisbookmark + 1;
                    if (lastbookmark >= 999) {
                        lastbookmark = 0;
                    }
                    thispos = thisbookmark * (DEFAULT_RIFF_HEIGHT + 2);

                    video_grid->snap_to_y = video_grid->y_pos = thispos;
                    fx_grid->snap_to_y = fx_grid->y_pos = thispos;
                    number_grid->snap_to_y = number_grid->y_pos = thispos;
                    song_grid->snap_to_y = song_grid->y_pos = thispos;

                    update_grid(video_grid);
                    update_grid(fx_grid);
                    update_grid(number_grid);
                    update_grid(song_grid);
                }
            }

            if (grid_get_row_column_at_cursor(number_mute_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                    NULL, NULL)) {
                if (*controller1.OFFdelete_btn) {
                    deletecolumn = column;
                    deletenumbercolumn();
                    comms_play_vag(1);
                }
            }
        }

        if (over_grid(video_mute_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (grid_get_row_column_at_cursor(video_mute_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                    NULL, NULL)) {
                if (song_data.video_track_label[column]) {
                    TT_show_string(song_data.video_track_label[column]);
                }

                if (*controller1.OFFaccept_btn) {
                    labelrow = column + 3000;
                    qwerty_slide_out();
                    qwerty_set_text(song_data.video_track_label[column]);
                    qwerty_set_confirm_callback(trackedit_label_confirmed);
                    qwerty_set_max_chars(20);
                    comms_play_vag(1);
                }

                if (controller1.OFFSelect) {
                    video_mute_track(column);
                    update_grid(video_mute_grid);
                    comms_play_vag(1);
                }

                if (*controller1.OFFdelete_btn) {
                    deletecolumn = column;
                    deletevideocolumn();
                    comms_play_vag(1);
                }
            }
        }

        if (over_grid(song_mute_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (grid_get_row_column_at_cursor(song_mute_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                    NULL, NULL)) {
                if (song_data.song_track_label[column]) {
                    TT_show_string(song_data.song_track_label[column]);
                }

                if (*controller1.OFFaccept_btn) {
                    labelrow = column + 2000;
                    qwerty_slide_out();
                    qwerty_set_text(song_data.song_track_label[column]);
                    qwerty_set_confirm_callback(trackedit_label_confirmed);
                    qwerty_set_max_chars(20);
                    comms_play_vag(1);
                }

                if (controller1.OFFSelect) {
                    if (get_song_track_mute_status(column)) {
                        song_track_unmute(column);
                    } else {
                        song_track_mute(column);
                    }
                    update_grid(song_mute_grid);
                    comms_play_vag(1);
                }

                if (*controller1.OFFdelete_btn) {
                    deletecolumn = column;
                    deletesongcolumn();
                    comms_play_vag(1);
                }
            }
        }

        if (song_selection_mode == 0 || song_selection_mode == 4) {
            int row;
            int column;

            if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
                if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr;

                    riff_nr = get_song_info(row, column);
                    if (riff_nr) {
                        process_doughnut_shortcut_keys(trackedit_doughnut);
                    }
                }
            } else if (over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
                if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr;

                    riff_nr = get_video_info(row, column);
                    if (riff_nr) {
                        process_doughnut_shortcut_keys(trackedit_doughnut);
                    }
                }
            }
        }
    }

    if (!current_doughnut && trackedit_mode == 0 && playing_song == 0 && message_active == 0 && controller1.ONSelect) {
        if (song_selection_mode == 1) {
            song_selection_mode = 0;
            set_pointer_bounds_to_default();
        } else {
            int x1;
            int y1;
            int x2;
            int y2;

            if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)
                    && (layers_displayed == 0 || (layers_displayed && resizing_selected_layer == 0
                    && editing_selected_layer == 0))) {
                if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    reset_undo_buffer();
                    song_selection_mode = 1;
                    song_grid->selection.row_end = song_grid->selection.row_start = row;
                    song_grid->selection.column_end = song_grid->selection.column_start = column;
                    current_grid = song_grid;

                    x1 = song_grid->x + 1;
                    y1 = song_grid->y + 1;
                    x2 = song_grid->x + song_grid->w - 1;
                    y2 = song_grid->y + song_grid->h - 1;
                    set_pointer_bounds(x1 << 4, y1 << 4, x2 << 4, y2 << 4);
                }
            } else if (layers_displayed == 0 && over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)) {
                if (grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    reset_undo_buffer();
                    song_selection_mode = 1;
                    fx_grid->selection.row_end = fx_grid->selection.row_start = row;
                    fx_grid->selection.column_end = fx_grid->selection.column_start = column;
                    current_grid = fx_grid;

                    if (*fx_grid->pVScroll) {
                        x1 = fx_grid->x + 1;
                        y1 = fx_grid->y + 1 + (fx_grid->rows->w + fx_grid->rows->spacing) * column;
                        x2 = fx_grid->x + fx_grid->w - 1;
                        y2 = y1 + fx_grid->rows->h - 2;
                    } else {
                        x1 = fx_grid->x + 1 + (fx_grid->columns->w + fx_grid->columns->spacing) * column;
                        y1 = fx_grid->y + 1;
                        x2 = x1 + fx_grid->columns->w - 2;
                        y2 = fx_grid->y + fx_grid->h - 1;
                    }
                    set_pointer_bounds(x1 << 4, y1 << 4, x2 << 4, y2 << 4);
                }
            } else if (layers_displayed == 0 && over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
                if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    reset_undo_buffer();
                    song_selection_mode = 1;
                    video_grid->selection.row_end = video_grid->selection.row_start = row;
                    video_grid->selection.column_end = video_grid->selection.column_start = column;
                    current_grid = video_grid;

                    if (*video_grid->pVScroll) {
                        x1 = video_grid->x + 1;
                        y1 = video_grid->y + 1;
                        x2 = video_grid->x + video_grid->w - 2;
                        y2 = video_grid->y + video_grid->h - 2;
                        if (column == 4) {
                            y1 = video_grid->y + (video_grid->rows->w + video_grid->rows->spacing) * 4 + 1;
                        } else {
                            y2 = video_grid->y + (video_grid->rows->w + video_grid->rows->spacing) * 4 - 4;
                        }
                    } else {
                        x1 = video_grid->x + 1;
                        y1 = video_grid->y + 1;
                        x2 = video_grid->x + video_grid->w - 2;
                        y2 = video_grid->y + video_grid->h - 2;
                        if (column == 4) {
                            x1 = video_grid->x + (video_grid->columns->w + video_grid->columns->spacing) * 4 + 1;
                        } else {
                            x2 = video_grid->x + (video_grid->columns->w + video_grid->columns->spacing) * 4 - 4;
                        }
                    }
                    set_pointer_bounds(x1 << 4, y1 << 4, x2 << 4, y2 << 4);
                }
            }
        }
    }
    process_trackedit_selection(current_grid);

    if (current_doughnut == trackedit_doughnut) {
        if (process_doughnut(trackedit_doughnut) == -2) {
            current_doughnut = NULL;
        }
    }
    if (!current_doughnut) {
        if (trackedit_doughnut->change_mode == 1) {
            trackedit_doughnut->change_mode = 0;
            if (options.riff_edit_on_off) {
                int row;
                int column;

                if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int max_riff_length;
                    int riff_nr;

                    riff_nr = get_song_info(row, column) & ~0xC000;
                    max_riff_length = get_max_riff_length(row, column);
                    prime_riffedit(riff_nr, max_riff_length, row, column);
                    scePrintf("riff_nr to edit = %d\n", riff_nr);
                    update_grid(song_grid);
                    set_gamemode(riffedit_loop);
                }
            }
            if (options.videoeditor_on_off) {
                if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr;

                    riff_nr = get_video_info(row, column) & 0x3FFF;

                    if (pointer.x >> 4 > video_grid->x + video_grid->w - video_grid->rows->w) {
                        vfx_init(riff_nr, column, row);
                        ToolTip_SetMode(2, 4);
                    } else {
                        init_Video_Riff_Edit(riff_nr, column, row);
                        ToolTip_SetMode(2, 3);
                    }
                    *controller1.OFFaccept_btn = 0;
                }
            }
        }
    }

    if (preview_video_riff != -1 && library_previewing) {
        VS_Preview_Play();
    }

    if (trackedit_mode == 2) {
        fx_parameters_editor_loop();
    } else if (trackedit_mode == 1 || trackedit_mode == 3) {
        bpm_vol_parameters_loop();
    } else if (trackedit_mode == 4) {
        Autogen_Param_Loop();
    }
    return 0;
}

/*
================
render_track_grids
================
*/
void render_track_grids(void)
{
    render_grid(song_grid, pointer.x, pointer.y);
    render_grid(video_grid, pointer.x, pointer.y);
    render_grid(fx_grid, pointer.x, pointer.y);
    render_grid(number_grid, pointer.x, pointer.y);
    render_grid(song_mute_grid, pointer.x, pointer.y);
    render_grid(video_mute_grid, pointer.x, pointer.y);
    render_grid(fx_mute_grid, pointer.x, pointer.y);
    render_grid(number_mute_grid, pointer.x, pointer.y);
}

/*
================
video_init_data
================
*/
void video_init_data(struct _grid_ *grid)
{
    video_sprites->nr_sprites = 0;
}

/*
================
video_get_data

Draws the part of a riff that is in a cell. If the riff goes on, the gap to the next cell is filled too
================
*/
void video_get_data(int track_nr, int offset, int width, int height, int screen_x, int screen_y, int sprite_nr,
        struct _grid_ *grid)
{
    int riff_info;
    int riff_colour_index;
    int riff_category;
    int t;
    int r;

    riff_info = get_video_info(offset, track_nr);
    if (riff_info == 0) {
        return;
    }

    r = riff_info & ~0xC000;
    riff_colour_index = get_video_riff_colour_index(r);
    if (vid_riff_ptr[r]->type == 0 && vid_riff_ptr[r]->nr_frames >= 2) {
        riff_category = 0;
    } else {
        riff_category = vid_riff_ptr[r]->type + 1;
    }

    if (*grid->pVScroll) {
        t = screen_x;
        screen_x = grid->x + (screen_y - grid->y);
        screen_y = grid->y + (t - grid->x);
    }

    if (*grid->pVScroll) {
        if ((riff_info & 0xC000) == 0x8000) {
            width += 2;
        }
        if ((riff_info & 0xC000) == 0x4000) {
            width += 2;
        }
    } else {
        if ((riff_info & 0xC000) == 0x8000) {
            height += 2;
        }
        if ((riff_info & 0xC000) == 0x4000) {
            height += 2;
        }
    }

    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz1.x = (screen_x << 4) + 27648;
    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz1.y = (screen_y << 4) + 28672;
    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz2.x = ((screen_x + width) << 4) + 27648;
    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz2.y = ((screen_y + height) << 4) + 28672;
    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz1.z = grid->default_z_value + 2;
    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz2.z = grid->default_z_value + 2;
    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].rgb.r =
            riff_colour[riff_category][riff_colour_index].r;
    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].rgb.g =
            riff_colour[riff_category][riff_colour_index].g;
    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].rgb.b =
            riff_colour[riff_category][riff_colour_index].b;
    video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].rgb.a = 128;
    video_sprites->nr_sprites++;
}

/*
================
draw_video_copy_buffer
================
*/
void draw_video_copy_buffer(void)
{
    int i;
    int nr_items;
    int pointer_column;
    int pointer_row;
    int ox;
    int oy;
    int ow;
    int ows;
    int oh;
    int ohs;
    int cb_offset;
    int cb_track;
    int cb_riff_nr;
    int riff_colour_index;
    int riff_category;
    int x;
    int y;
    int w;
    int h;
    int r;
    int g;
    int b;
    int a;
    int t;
    int dw;
    int dh;

    if (song_selection_mode != 0x306) {
        return;
    }
    if (!over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
        return;
    }
    if (!grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &pointer_row, &pointer_column, NULL, NULL,
            NULL, NULL)) {
        return;
    }

    grid_get_screen_coordinates(video_grid, pointer_row, pointer_column, &ox, &oy, &x, &y);
    ox = (ox - 27648) >> 4;
    oy = (oy - 28672) >> 4;
    ow = video_grid->columns->w;
    oh = video_grid->rows->h;
    ows = video_grid->columns->spacing;
    ohs = video_grid->rows->spacing;

    nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);
    for (i = 0; i < nr_items; i++) {
        get_copy_buffer_item(trackedit_copy_buffer, i, &cb_offset, &cb_track, &cb_riff_nr);

        if (cb_track + pointer_column >= 4 && pointer_column != 4) {
            continue;
        }

        if (*video_grid->pVScroll) {
            x = ox + (ow + ows) * cb_offset;
            y = oy + (oh + ohs) * cb_track;
        } else {
            x = ox + (ow + ows) * cb_track;
            y = oy + (oh + ohs) * cb_offset;
        }

        if (x > video_grid->x + video_grid->w) {
            continue;
        }
        if (y > video_grid->y + video_grid->h) {
            continue;
        }

        cb_riff_nr &= ~0xC000;

        dw = 1;
        dh = vid_riff_ptr[cb_riff_nr]->length;
        w = (ow + ows) * dw - ows;
        h = (oh + ohs) * dh - ohs;
        if (*video_grid->pVScroll) {
            t = w;
            w = h;
            h = t;
        }

        riff_colour_index = get_video_riff_colour_index(cb_riff_nr);
        if (vid_riff_ptr[cb_riff_nr]->type == 0 && vid_riff_ptr[cb_riff_nr]->nr_frames >= 2) {
            riff_category = 0;
        } else {
            riff_category = vid_riff_ptr[cb_riff_nr]->type + 1;
        }
        r = riff_colour[riff_category][riff_colour_index].r;
        g = riff_colour[riff_category][riff_colour_index].g;
        b = riff_colour[riff_category][riff_colour_index].b;
        a = 64;

        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz1.x = (x << 4) + 27648;
        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz1.y = (y << 4) + 28672;
        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz2.x = ((x + w) << 4) + 27648;
        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz2.y = ((y + h) << 4) + 28672;
        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz1.z = song_grid->default_z_value + 2;
        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].xyz2.z = song_grid->default_z_value + 2;
        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].rgb.r = r;
        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].rgb.g = g;
        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].rgb.b = b;
        video_sprites->sprite_set->sprite_list[video_sprites->nr_sprites].rgb.a = a;
        video_sprites->nr_sprites++;
    }
}

/*
================
video_render_data
================
*/
void video_render_data(struct _grid_ *grid)
{
    draw_video_copy_buffer();
    render_sprite_list(video_sprites);
}

/*
================
number_init_data
================
*/
void number_init_data(struct _grid_ *grid)
{
    string_count = 0;
}

/*
================
number_get_data

Notes a bar's number, and behind it L if it has a label or B if it has a bookmark
================
*/
void number_get_data(int cell_x, int cell_y, int cell_w, int cell_h, int physical_x, int physical_y, int sprite,
        struct _grid_ *grid)
{
    int t;

    if (string_count >= 55) {
        string_count--;
    }
    if (*grid->pVScroll) {
        if (cell_y % 4) {
            return;
        }
        t = physical_x;
        physical_x = grid->x + (physical_y - grid->y);
        physical_y = grid->y + (t - grid->x);
    }

    memset(&string_list[string_count], 0, sizeof(string_list[string_count]));
    sprintf(string_list[string_count].string, "%03d", cell_y + 1);
    if (song_data.label.label[cell_y]) {
        string_list[string_count].string[4] = 'L';
    }
    if (song_data.bookmark.mark[cell_y]) {
        string_list[string_count].string[4] = 'B';
    }
    if (*grid->pVScroll == 0) {
        string_list[string_count].x = cell_x * cell_w + grid->x - grid->x_pos;
        string_list[string_count].y = (DEFAULT_RIFF_HEIGHT + DEFAULT_RIFF_SPACING) * cell_y + grid->y - grid->y_pos;
    } else {
        string_list[string_count].x = physical_x;
        string_list[string_count].y = physical_y;
    }

    string_count++;
}

/*
================
number_render_data
================
*/
void number_render_data(struct _grid_ *grid)
{
    int i;
    int yoffset = -4;
    int fontheight;
    int rgba;
    char s[2];

    if (DEFAULT_RIFF_HEIGHT >= 13) {
        fontheight = 12;
        yoffset += (DEFAULT_RIFF_HEIGHT - fontheight) / 2;
    } else if (DEFAULT_RIFF_HEIGHT >= 9) {
        fontheight = 10;
        yoffset += (DEFAULT_RIFF_HEIGHT - fontheight + 4) / 2;
    } else {
        return;
    }
    BF_SetCachedPrint();
    for (i = 0; i < string_count; i++) {
        rgba = 0x80FFFFFF;
        if (string_list[i].string[4] == 'L') {
            rgba = g_pCurIconCol[1].r | (g_pCurIconCol[1].g << 8) | (g_pCurIconCol[1].b << 16) | 0x80000000;
        }
        if (string_list[i].string[4] == 'B') {
            rgba = g_pCurIconCol->r | (g_pCurIconCol->g << 8) | (g_pCurIconCol->b << 16) | 0x80000000;
        }

        if (*grid->pVScroll) {
            s[1] = '\0';
            s[0] = string_list[i].string[0];
            BF_FntPrint(s, string_list[i].x + 5, string_list[i].y + yoffset, grid->default_z_value + 2,
                    rgba, fontheight);
            s[0] = string_list[i].string[1];
            BF_FntPrint(s, string_list[i].x + 15, string_list[i].y + yoffset, grid->default_z_value + 2,
                    rgba, fontheight);
            s[0] = string_list[i].string[2];
            BF_FntPrint(s, string_list[i].x + 25, string_list[i].y + yoffset, grid->default_z_value + 2,
                    rgba, fontheight);
        } else {
            s[1] = '\0';
            s[0] = string_list[i].string[0];
            BF_FntPrint(s, TRACK_VIDEO_WIDTH + 217, string_list[i].y + yoffset, grid->default_z_value + 2,
                    rgba, fontheight);
            s[0] = string_list[i].string[1];
            BF_FntPrint(s, TRACK_VIDEO_WIDTH + 227, string_list[i].y + yoffset, grid->default_z_value + 2,
                    rgba, fontheight);
            s[0] = string_list[i].string[2];
            BF_FntPrint(s, TRACK_VIDEO_WIDTH + 237, string_list[i].y + yoffset, grid->default_z_value + 2,
                    rgba, fontheight);
        }
    }
    BF_PrintCached();
}

/*
================
fx_init_data
================
*/
void fx_init_data(struct _grid_ *grid)
{
    fx_sprites->nr_sprites = 0;
}

/*
================
fx_get_data
================
*/
void fx_get_data(int track_nr, int offset, int width, int height, int screen_x, int screen_y, int sprite_nr,
        struct _grid_ *grid)
{
    int riff_category = 0;
    int riff_colour_index = 0;
    int i;
    int l;
    int part;
    int t;
    int saved_height;
    int saved_width;

    saved_height = height;
    saved_width = width;

    part = 0;
    for (i = offset; i >= 0; i--) {
        l = 0;
        if (track_nr == 0) {
            riff_colour_index = track_envelopes.vol_track[i].ramp_id;
            l = track_envelopes.vol_track[i].length;
        } else if (track_nr == 1) {
            riff_colour_index = track_envelopes.bpm_track[i].ramp_id;
            l = track_envelopes.bpm_track[i].length;
        }
        if (l == 0) {
            continue;
        }
        riff_category = track_nr + 4;

        if (i == offset && l == 1) {
            part = 1;
            break;
        }
        if (i == offset) {
            part = 2;
            break;
        }
        if (i < offset && i + l - 1 > offset) {
            part = 3;
            break;
        }
        if (i + l - 1 == offset) {
            part = 4;
            break;
        }
        break;
    }

    if (part) {
        if (*grid->pVScroll) {
            t = screen_x;
            screen_x = grid->x + (screen_y - grid->y);
            screen_y = grid->y + (t - grid->x);
        }

        if (*grid->pVScroll) {
            if (part == 2) {
                width += 2;
            }
            if (part == 3) {
                width += 2;
            }
        } else {
            if (part == 2) {
                height += 2;
            }
            if (part == 3) {
                height += 2;
            }
        }

        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz1.x = (screen_x << 4) + 27648;
        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz1.y = (screen_y << 4) + 28672;
        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz2.x = ((screen_x + width) << 4) + 27648;
        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz2.y = ((screen_y + height) << 4) + 28672;
        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz1.z = grid->default_z_value + 2;
        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz2.z = grid->default_z_value + 2;
        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.r =
                riff_colour[riff_category][riff_colour_index].r;
        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.g =
                riff_colour[riff_category][riff_colour_index].g;
        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.b =
                riff_colour[riff_category][riff_colour_index].b;
        fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.a = 128;
        fx_sprites->nr_sprites++;
    }

    if (((bpm_vol_pasting & ~0x10) == 1 && track_nr) || ((bpm_vol_pasting & ~0x10) == 3 && track_nr == 0)) {
        int row;
        int column;
        int end;
        int start;
        int length;
        int max_length;

        start = start_bpm_offset;

        if (grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)) {
            end = row;
            riff_colour_index = pasting_bpm_track.ramp_id;
            riff_category = track_nr + 4;

            if (*grid->pVScroll) {
                if (grid->y_pos >> 4 > start) {
                    start = grid->y_pos >> 4;
                }
                if (end > (grid->y_pos + grid->w) >> 4) {
                    end = (grid->y_pos + grid->w) >> 4;
                }
            } else {
                if (grid->y_pos >> 4 > start) {
                    start = grid->y_pos >> 4;
                }
                if (end > (grid->y_pos + grid->h) >> 4) {
                    end = (grid->y_pos + grid->h) >> 4;
                }
            }

            if (start > end) {
                max_length = previous_bpm;
            } else {
                max_length = next_bpm;
            }
            length = abs(end - start) + 1;

            if (length > max_length) {
                length = max_length;
                if (start > end) {
                    end = start;
                    start = start - length + 1;
                }
            } else if (start > end) {
                int temp;

                temp = start;
                start = end;
                end = temp;
            }
            if (start == offset) {
                height = saved_height;
                width = saved_width;

                if (*grid->pVScroll) {
                    width += 2;
                    width *= length;
                    width -= 2;
                } else {
                    height += 2;
                    height *= length;
                    height -= 2;
                }

                if (*grid->pVScroll) {
                    t = screen_x;
                    screen_x = grid->x + (screen_y - grid->y);
                    screen_y = grid->y + (t - grid->x);
                }

                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz1.x = (screen_x << 4) + 27648;
                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz1.y = (screen_y << 4) + 28672;
                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz2.x = ((screen_x + width) << 4) + 27648;
                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz2.y = ((screen_y + height) << 4) + 28672;
                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz1.z = grid->default_z_value + 2;
                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz2.z = grid->default_z_value + 2;
                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.r =
                        riff_colour[riff_category][riff_colour_index].r;
                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.g =
                        riff_colour[riff_category][riff_colour_index].g;
                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.b =
                        riff_colour[riff_category][riff_colour_index].b;
                fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.a = 128;
                fx_sprites->nr_sprites++;
            }
        }
    }

    if (song_selection_mode == 0x206) {
        int cursor_offset;
        int cursor_track;
        int draw_it = 0;
        int cb_offset;
        int cb_track;
        int riff_nr;
        int i;
        int nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);

        grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &cursor_offset, &cursor_track, NULL,
                NULL, NULL, NULL);
        for (i = 0; i < nr_items; i++) {
            get_copy_buffer_item(trackedit_copy_buffer, i, &cb_offset, &cb_track, &riff_nr);
            if (offset == cb_offset + cursor_offset && track_nr == cb_track) {
                draw_it = 1;
                break;
            }
        }

        if (draw_it) {
            if (*grid->pVScroll) {
                t = screen_x;
                screen_x = grid->x + (screen_y - grid->y);
                screen_y = grid->y + (t - grid->x);
            }

            height = saved_height;
            width = saved_width;

            if (*grid->pVScroll) {
                width += 2;
                width *= fx_copy_buffer_items[i].length;
                width -= 2;
            } else {
                height += 2;
                height *= fx_copy_buffer_items[i].length;
                height -= 2;
            }

            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz1.x = (screen_x << 4) + 27648;
            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz1.y = (screen_y << 4) + 28672;
            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz2.x = ((screen_x + width) << 4) + 27648;
            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz2.y = ((screen_y + height) << 4) + 28672;
            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz1.z = grid->default_z_value + 2;
            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].xyz2.z = grid->default_z_value + 2;
            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.r =
                    riff_colour[riff_category][riff_colour_index].r;
            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.g =
                    riff_colour[riff_category][riff_colour_index].g;
            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.b =
                    riff_colour[riff_category][riff_colour_index].b;
            fx_sprites->sprite_set->sprite_list[fx_sprites->nr_sprites].rgb.a = 60;
            fx_sprites->nr_sprites++;
        }
    }
}

/*
================
fx_render_data
================
*/
void fx_render_data(struct _grid_ *grid)
{
    render_sprite_list(fx_sprites);
}

/*
================
song_init_data
================
*/
void song_init_data(struct _grid_ *grid)
{
    song_sprites->nr_sprites = 0;
}

/*
================
song_get_data
================
*/
void song_get_data(int track_nr, int offset, int width, int height, int screen_x, int screen_y, int sprite_nr,
        struct _grid_ *grid)
{
    int riff_info;
    int riff_colour_index;
    int riff_category;
    int layer_info;
    int l;
    int r;
    int g;
    int b;
    int a;
    int x;
    int y;
    int w;
    int h;

    if (layers_displayed) {
        layer_info = get_layer_info(offset, track_nr);
        if (layer_info) {
            if (*grid->pVScroll) {
                x = grid->x + (screen_y - grid->y);
                y = grid->y + (screen_x - grid->x);
            } else {
                x = screen_x;
                y = screen_y;
            }

            h = height;
            w = width;
            if (*grid->pVScroll) {
                if (layer_info == 2) {
                    h += 2;
                } else if (layer_info == 3) {
                    w += 2;
                } else if (layer_info == 4) {
                    h += 2;
                    w += 2;
                }
            } else if (layer_info == 2) {
                w += 2;
            } else if (layer_info == 3) {
                h += 2;
            } else if (layer_info == 4) {
                w += 2;
                h += 2;
            }

            l = song_data.track[track_nr].volume_layer[offset] & ~0xC000;

            r = 255;
            g = 255;
            b = 255;
            a = 128;
            if (l == selected_layer && editing_selected_layer) {
                r >>= 1;
                r = (int) (r + r * global_sinf);
                g >>= 1;
                g = (int) (g + g * global_sinf);
                b >>= 1;
                b = (int) (b + b * global_sinf);
                a >>= 1;
                a = (int) (a + a * global_sinf);
            }

            if ((track_nr == layer_ptr[l]->start_column && *grid->pVScroll == 1)
                    || (offset == layer_ptr[l]->start_row && *grid->pVScroll == 0)) {
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.x = (x << 4) + 27648;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.y = (y << 4) + 28672;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.x = ((x + w) << 4) + 27648;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.y = ((y + 2) << 4) + 28672;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.z = grid->default_z_value + 7;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.z = grid->default_z_value + 7;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.r = r;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.g = g;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.b = b;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.a = a;
                song_sprites->nr_sprites++;
            }
            if ((track_nr == layer_ptr[l]->end_column && *grid->pVScroll == 1)
                    || (offset == layer_ptr[l]->end_row && *grid->pVScroll == 0)) {
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.x = (x << 4) + 27648;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.y = ((y + h - 2) << 4) + 28672;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.x = ((x + w) << 4) + 27648;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.y = ((y + h) << 4) + 28672;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.z = grid->default_z_value + 7;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.z = grid->default_z_value + 7;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.r = r;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.g = g;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.b = b;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.a = a;
                song_sprites->nr_sprites++;
            }
            if ((offset == layer_ptr[l]->start_row && *grid->pVScroll == 1)
                    || (track_nr == layer_ptr[l]->start_column && *grid->pVScroll == 0)) {
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.x = (x << 4) + 27648;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.y = (y << 4) + 28672;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.x = ((x + 2) << 4) + 27648;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.y = ((y + h) << 4) + 28672;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.z = grid->default_z_value + 7;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.z = grid->default_z_value + 7;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.r = r;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.g = g;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.b = b;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.a = a;
                song_sprites->nr_sprites++;
            }
            if ((offset == layer_ptr[l]->end_row && *grid->pVScroll == 1)
                    || (track_nr == layer_ptr[l]->end_column && *grid->pVScroll == 0)) {
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.x = ((x + w - 2) << 4) + 27648;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.y = (y << 4) + 28672;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.x = ((x + w) << 4) + 27648;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.y = ((y + h) << 4) + 28672;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.z = grid->default_z_value + 7;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.z = grid->default_z_value + 7;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.r = r;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.g = g;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.b = b;
                song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.a = a;
                song_sprites->nr_sprites++;
            }
        }
    }

    riff_info = get_song_info(offset, track_nr);
    if (riff_info) {
        riff_colour_index = get_riff_colour_index(riff_info & ~0xC000);
        riff_category = get_riff_category(riff_info & ~0xC000);

        if (*grid->pVScroll) {
            x = grid->x + (screen_y - grid->y);
            y = grid->y + (screen_x - grid->x);
        } else {
            x = screen_x;
            y = screen_y;
        }

        h = height;
        w = width;
        if (*grid->pVScroll) {
            if ((riff_info & 0xC000) == 0x8000) {
                w += 2;
            }
            if ((riff_info & 0xC000) == 0x4000) {
                w += 2;
            }
        } else {
            if ((riff_info & 0xC000) == 0x8000) {
                h += 2;
            }
            if ((riff_info & 0xC000) == 0x4000) {
                h += 2;
            }
        }

        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.x = (x << 4) + 27648;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.y = (y << 4) + 28672;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.x = ((x + w) << 4) + 27648;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.y = ((y + h) << 4) + 28672;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.z = grid->default_z_value + 2;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.z = grid->default_z_value + 2;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.r =
                riff_colour[riff_category][riff_colour_index].r;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.g =
                riff_colour[riff_category][riff_colour_index].g;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.b =
                riff_colour[riff_category][riff_colour_index].b;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.a = 128;
        song_sprites->nr_sprites++;
    }
}

/*
================
draw_song_copy_buffer
================
*/
void draw_song_copy_buffer(void)
{
    int i;
    int nr_items;
    int pointer_column;
    int pointer_row;
    int ox;
    int oy;
    int ow;
    int ows;
    int oh;
    int ohs;
    int cb_offset;
    int cb_track;
    int cb_riff_nr;
    int riff_colour_index;
    int riff_category;
    int x;
    int y;
    int w;
    int h;
    int r;
    int g;
    int b;
    int a;
    int t;
    int dw;
    int dh;

    if (song_selection_mode != 0x106 && song_selection_mode != 0x406) {
        return;
    }
    if (!over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
        return;
    }
    if (!grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &pointer_row, &pointer_column, NULL, NULL,
            NULL, NULL)) {
        return;
    }

    grid_get_screen_coordinates(song_grid, pointer_row, pointer_column, &ox, &oy, &x, &y);
    ox = (ox - 27648) >> 4;
    oy = (oy - 28672) >> 4;
    ow = song_grid->columns->w;
    oh = song_grid->rows->h;
    ows = song_grid->columns->spacing;
    ohs = song_grid->rows->spacing;

    nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);
    for (i = 0; i < nr_items; i++) {
        get_copy_buffer_item(trackedit_copy_buffer, i, &cb_offset, &cb_track, &cb_riff_nr);

        if (*song_grid->pVScroll) {
            x = ox + (ow + ows) * cb_offset;
            y = oy + (oh + ohs) * cb_track;
        } else {
            x = ox + (ow + ows) * cb_track;
            y = oy + (oh + ohs) * cb_offset;
        }

        if (x > song_grid->x + song_grid->w) {
            continue;
        }
        if (y > song_grid->y + song_grid->h) {
            continue;
        }

        cb_riff_nr &= ~0xC000;

        if (song_selection_mode == 0x106) {
            dw = 1;
            dh = riff_ptr[cb_riff_nr]->nr_bars;
        } else {
            dw = layer_ptr[cb_riff_nr]->end_column + 1 - layer_ptr[cb_riff_nr]->start_column;
            dh = layer_ptr[cb_riff_nr]->end_row + 1 - layer_ptr[cb_riff_nr]->start_row;
        }
        w = (ow + ows) * dw - ows;
        h = (oh + ohs) * dh - ohs;
        if (*song_grid->pVScroll) {
            t = w;
            w = h;
            h = t;
        }

        if (song_selection_mode == 0x106) {
            riff_colour_index = get_riff_colour_index(cb_riff_nr);
            riff_category = get_riff_category(cb_riff_nr);
            r = riff_colour[riff_category][riff_colour_index].r;
            g = riff_colour[riff_category][riff_colour_index].g;
            b = riff_colour[riff_category][riff_colour_index].b;
            a = 64;
        } else {
            r = 128;
            g = 128;
            b = 128;
            a = 64;
        }

        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.x = (x << 4) + 27648;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.y = (y << 4) + 28672;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.x = ((x + w) << 4) + 27648;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.y = ((y + h) << 4) + 28672;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz1.z = song_grid->default_z_value + 2;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].xyz2.z = song_grid->default_z_value + 2;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.r = r;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.g = g;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.b = b;
        song_sprites->sprite_set->sprite_list[song_sprites->nr_sprites].rgb.a = a;
        song_sprites->nr_sprites++;
    }
}

/*
================
song_render_data
================
*/
void song_render_data(struct _grid_ *grid)
{
    draw_song_copy_buffer();
    render_sprite_list(song_sprites);
}

/*
================
trackedit_mode_init
================
*/
int trackedit_mode_init(void)
{
    trackedit_init();
    return 0;
}

/*
================
trackedit_close
================
*/
int trackedit_close(void)
{
    if (song_grid) {
        adjust_track_grids();
    }
    return 0;
}

/*
================
trackedit_can_close

While the song plays, only the full screen may be opened
================
*/
int trackedit_can_close(void)
{
    if (playing_song == 0) {
        return 1;
    } else if (req_mode == 9) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
trackedit_xyzaoffset
================
*/
int trackedit_xyzaoffset(int x, int y, int z, unsigned char alpha)
{
    trackedit_bottom_window_x = x;
    trackedit_bottom_window_y = y;
    trackedit_bottom_window_z = 2900;
    trackedit_bottom_window_alpha = 128;
    return 1;
}

/*
================
trackedit_song_xyzaoffset
================
*/
int trackedit_song_xyzaoffset(int x, int y, int z, unsigned char alpha)
{
    track_grids_setpos();

    song_grid->x += x;
    video_grid->x += x;
    fx_grid->x += x;
    number_grid->x += x;
    song_mute_grid->x += x;
    video_mute_grid->x += x;
    fx_mute_grid->x += x;
    number_mute_grid->x += x;

    song_grid->y += y;
    video_grid->y += y;
    fx_grid->y += y;
    number_grid->y += y;
    song_mute_grid->y += y;
    video_mute_grid->y += y;
    fx_mute_grid->y += y;
    number_mute_grid->y += y;

    track_grids_resize();

    return 1;
}

/*
================
riff_library_click_action

Loads a riff, unless it is there already and unchanged
================
*/
void riff_library_click_action(char *fullpath, char *name, int index)
{
    int riff_nr;
    int i;
    int x;
    char propername[32];

    strcpy(propername, name);
    for (i = 0; i < strlen(propername); i++) {
        if (propername[i] == '.') {
            propername[i] = '\0';
        }
    }
    x = 0;
    i = 0;
    while (i != -1) {
        i = find_palette_item_by_name(riff_palette, name, x);
        if (i != -1) {
            x = i + 1;
            riff_nr = (int) get_palette_item_data(riff_palette, i);
            if (!riff_ptr[riff_nr]->modified) {
                pasting_riff_nr = riff_nr;
                return;
            }
        }
    }

    riff_nr = load_library_riff(fullpath, propername);
    if (riff_nr < 0) {
        library_load_out_of_mem();
    } else {
        add_item_to_palette(riff_palette, name, (void *) riff_nr);
        pasting_riff_nr = riff_nr;
    }
}

/*
================
riff_palette_click_action
================
*/
void riff_palette_click_action(char *name, PALETTE *palette, int palette_index)
{
    int data_item;

    data_item = (int) get_palette_item_data(palette, palette_index);
    pasting_riff_nr = data_item;
}

/*
================
riff_palette_delete_ok
================
*/
void riff_palette_delete_ok(void)
{
    int riff_nr;

    riff_nr = (int) get_palette_item_data(riff_palette, delete_riff_palette_index);

    song_replace_riff_nr(riff_nr, 0);
    remove_item_from_palette(riff_palette, delete_riff_palette_index);
    update_grid(song_grid);

    Optimise_Riff(riff_nr);
}

/*
================
riff_palette_delete
================
*/
void riff_palette_delete(char *name, PALETTE *palette, int palette_index)
{
    int riff_nr;

    delete_riff_palette_index = palette_index;

    reset_undo_buffer();

    riff_nr = (int) get_palette_item_data(palette, palette_index);
    Create_Message2(0, DELETE_RIFF_ARE_YOU_SURE, 1, 1, 1, riff_palette_delete_ok, NULL);
}

/*
================
buffer_add_fx_riff

Adds a change of volume or tempo to the copies in fx_copy_buffer_items, whose memory grows with each
================
*/
void buffer_add_fx_riff(int row)
{
    BPM_TRACK *items;
    BPM_TRACK *track;
    BPM_TRACK *new_copy_buffer_items;
    int oldsize;
    int newsize;
    int column;

    oldsize = 0;

    column = fx_grid->selection.column_start;
    track = column ? track_envelopes.bpm_track : track_envelopes.vol_track;

    if (trackedit_copy_buffer->total_nr_items) {
        oldsize = trackedit_copy_buffer->total_nr_items * sizeof(BPM_TRACK);
    }
    newsize = (trackedit_copy_buffer->total_nr_items + 1) * sizeof(BPM_TRACK);

    new_copy_buffer_items = memalign(64, newsize);
    memset(new_copy_buffer_items, 0, newsize);
    memcpy(new_copy_buffer_items, fx_copy_buffer_items, oldsize);
    if (fx_copy_buffer_items) {
        free(fx_copy_buffer_items);
    }
    fx_copy_buffer_items = new_copy_buffer_items;

    items = &fx_copy_buffer_items[trackedit_copy_buffer->total_nr_items];

    items->from = track[row].from;
    items->to = track[row].to;
    items->length = track[row].length;
    items->ramp_id = track[row].ramp_id;
    items->envelope_nr = track[row].envelope_nr;
}

/*
================
buffer_destroy_fx_riff
================
*/
void buffer_destroy_fx_riff(void)
{
    if (fx_copy_buffer_items) {
        free(fx_copy_buffer_items);
    }
    fx_copy_buffer_items = NULL;
}

/*
================
buffer_increment_riff_instance
================
*/
void buffer_increment_riff_instance(int item_nr)
{
}

/*
================
buffer_decrement_riff_instance
================
*/
void buffer_decrement_riff_instance(int item_nr)
{
}

/*
================
buffer_increment_layer_instance
================
*/
void buffer_increment_layer_instance(void)
{
}

/*
================
buffer_decrement_layer_instance
================
*/
void buffer_decrement_layer_instance(void)
{
}

/*
================
paste_area_song
================
*/
void paste_area_song(int col, int row)
{
    int cb_offset;
    int cb_track;
    int riff_nr;
    int i;
    int nr_items;
    int column_end;
    int row_end;

    nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);

    column_end = col + abs(song_grid->selection.column_start - song_grid->selection.column_end);
    row_end = row + abs(song_grid->selection.row_start - song_grid->selection.row_end);

    reset_undo_buffer();
    undoredo_add_item(2, row, col, row_end, column_end, 0, 1, undo_redo_delete_song_area, NULL, NULL, NULL);

    callback_pastetrackblock();
    for (i = 0; i < nr_items; i++) {
        int pasted;

        get_copy_buffer_item(trackedit_copy_buffer, i, &cb_offset, &cb_track, &riff_nr);
        pasted = paste_riff_in_track_fast_as_f__k(riff_nr, cb_offset + row, cb_track + col);
        if (pasted != -1) {
            trackedit_copy_buffer->items[i].paste_flag = 1;
        } else {
            trackedit_copy_buffer->items[i].paste_flag = 0;
        }
    }
}

/*
================
paste_area_video
================
*/
void paste_area_video(int col, int row)
{
    int cb_offset;
    int cb_track;
    int riff_nr;
    int i;
    int nr_items;
    int column_end;
    int row_end;

    nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);

    column_end = col + abs(video_grid->selection.column_start - video_grid->selection.column_end);
    row_end = row + abs(video_grid->selection.row_start - video_grid->selection.row_end);

    reset_undo_buffer();
    undoredo_add_item(2, row, col, row_end, column_end, 0, 1, undo_redo_delete_video_area, NULL, NULL, NULL);

    callback_pastetrackblock();
    for (i = 0; i < nr_items; i++) {
        int pasted;

        get_copy_buffer_item(trackedit_copy_buffer, i, &cb_offset, &cb_track, &riff_nr);
        pasted = paste_video_riff_in_track(riff_nr, cb_offset + row, cb_track + col);
        if (pasted != -1) {
            trackedit_copy_buffer->items[i].paste_flag = 1;
        } else {
            trackedit_copy_buffer->items[i].paste_flag = 0;
        }
    }
}

/*
================
paste_area_fx
================
*/
void paste_area_fx(int col, int row)
{
    int cb_offset;
    int cb_track;
    int riff_nr;
    int i;
    int nr_items;
    int column_end;
    int row_end;

    nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);

    column_end = col + abs(fx_grid->selection.column_start - fx_grid->selection.column_end);
    row_end = row + abs(fx_grid->selection.row_start - fx_grid->selection.row_end);

    reset_undo_buffer();
    undoredo_add_item(2, row, col, row_end, column_end, 0, 1, undo_redo_delete_fx_area, NULL, NULL, NULL);

    for (i = 0; i < nr_items; i++) {
        int pasted;
        BPM_TRACK *track;

        track = &fx_copy_buffer_items[i];
        get_copy_buffer_item(trackedit_copy_buffer, i, &cb_offset, &cb_track, &riff_nr);

        pasted = new_bpm_vol_track_env(cb_offset + row, track->length, track->from, track->to,
                track->ramp_id, cb_track);

        if (pasted != -1) {
            trackedit_copy_buffer->items[i].paste_flag = 1;
        } else {
            trackedit_copy_buffer->items[i].paste_flag = 0;
        }
    }
}

/*
================
copy_area_layer
================
*/
void copy_area_layer(int row_start, int row_end, int column_start, int column_end)
{
    int col;
    int row;
    int layer_nr;
    int found;

    if (trackedit_copy_buffer) {
        destroy_copy_buffer(trackedit_copy_buffer);
    }
    trackedit_copy_buffer = NULL;
    trackedit_copy_buffer = create_copy_buffer(buffer_increment_layer_instance, buffer_decrement_layer_instance);

    found = 0;
    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            layer_nr = get_layer(row, col);
            if (layer_nr > 0) {
                row_start = row;
                found = 1;
                break;
            }
        }

        if (found) {
            break;
        }
    }

    found = 0;
    for (col = column_start; col <= column_end; col++) {
        for (row = row_start; row <= row_end; row++) {
            layer_nr = get_layer(row, col);
            if (layer_nr > 0) {
                column_start = col;
                found = 1;
                break;
            }
        }

        if (found) {
            break;
        }
    }

    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            layer_nr = song_data.track[col].volume_layer[row];
            if (layer_nr == 0) {
                continue;
            }
            if ((layer_nr & 0xC000) != 0x8000 && (layer_nr & 0xC000) != 0) {
                continue;
            }
            add_item_to_copy_buffer(trackedit_copy_buffer, row - row_start, col - column_start, layer_nr & ~0xC000);
        }
    }

    song_selection_mode = 0x406;
}

/*
================
copy_area_song

Copies the riffs that start in the area. Empty rows and columns in front are left out
================
*/
void copy_area_song(int row_start, int row_end, int column_start, int column_end)
{
    int col;
    int row;
    int riff_nr;
    int found;

    if (trackedit_copy_buffer) {
        destroy_copy_buffer(trackedit_copy_buffer);
    }
    trackedit_copy_buffer = NULL;
    trackedit_copy_buffer = create_copy_buffer(buffer_increment_riff_instance, buffer_decrement_riff_instance);

    found = 0;
    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            riff_nr = get_song_info(row, col) & ~0xC000;
            if (riff_nr > 0) {
                row_start = row;
                found = 1;
                break;
            }
        }

        if (found) {
            break;
        }
    }

    found = 0;
    for (col = column_start; col <= column_end; col++) {
        for (row = row_start; row <= row_end; row++) {
            riff_nr = get_song_info(row, col) & ~0xC000;
            if (riff_nr > 0) {
                column_start = col;
                found = 1;
                break;
            }
        }

        if (found) {
            break;
        }
    }

    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            riff_nr = get_song_info(row, col);
            if (riff_nr == 0) {
                continue;
            }
            if ((riff_nr & 0xC000) != 0x8000 && (riff_nr & 0xC000) != 0) {
                continue;
            }
            add_item_to_copy_buffer(trackedit_copy_buffer, row - row_start, col - column_start, riff_nr & ~0xC000);
        }
    }

    song_selection_mode = 0x106;
}

/*
================
copy_area_fx
================
*/
void copy_area_fx(int row_start, int row_end, int column_start, int column_end)
{
    int col;
    int row;
    int found;

    if (trackedit_copy_buffer) {
        destroy_copy_buffer(trackedit_copy_buffer);
    }
    trackedit_copy_buffer = NULL;
    trackedit_copy_buffer = create_copy_buffer(buffer_add_fx_riff, buffer_destroy_fx_riff);

    found = 0;
    col = fx_grid->selection.column_start;
    for (row = row_start; row <= row_end; row++) {
        BPM_TRACK *track = col ? track_envelopes.bpm_track : track_envelopes.vol_track;

        if (track[row].ramp_id & 0xF) {
            if (found == 0) {
                row_start = row;
            }
            found = 1;
            add_item_to_copy_buffer(trackedit_copy_buffer, row - row_start, col, row);
        }
    }

    song_selection_mode = 0x206;
}

/*
================
buffer_increment_video_riff_instance
================
*/
void buffer_increment_video_riff_instance(void)
{
}

/*
================
buffer_decrement_video_riff_instance
================
*/
void buffer_decrement_video_riff_instance(void)
{
}

/*
================
undo_redo_clone_riff
================
*/
int undo_redo_clone_riff(int a, int b, int c, int d, int e, int f)
{
    if (e) {
        int palette_index;

        undoredo_add_item(2, a, b, c, d, e == 0, 0, undo_redo_clone_riff, NULL, NULL, NULL);

        delete_riff_from_track(a, b);

        paste_riff_in_track_fast_as_f__k(c, a, b);

        palette_index = find_palette_item(riff_palette, (void *) d);
        remove_item_from_palette(riff_palette, palette_index);
        pasting_riff_nr = c;
    } else {
        int riff_nr = CloneRiff(c);

        if (riff_nr != -1) {
            undoredo_add_item(2, a, b, c, riff_nr, e == 0, 0, undo_redo_clone_riff, NULL, NULL, NULL);

            pasting_riff_nr = riff_nr;
            add_item_to_palette(riff_palette, riff_ptr[pasting_riff_nr]->riff_name, (void *) pasting_riff_nr);

            delete_riff_from_track(a, b);

            paste_riff_in_track_fast_as_f__k(pasting_riff_nr, a, b);
        }
    }
    return 0;
}

/*
================
undo_redo_clone_video_riff
================
*/
int undo_redo_clone_video_riff(int a, int b, int c, int d, int e, int f)
{
    if (e) {
        int palette_index;

        undoredo_add_item(2, a, b, c, d, e == 0, 0, undo_redo_clone_video_riff, NULL, NULL, NULL);

        delete_video_riff_from_track(a, b);

        paste_video_riff_in_track(c, a, b);

        palette_index = find_palette_item(Video_riff_palette, (void *) d);
        remove_item_from_palette(Video_riff_palette, palette_index);
        pasting_riff_nr = c;
    } else {
        video_paste_riff = clone_video_riff(c);

        undoredo_add_item(2, a, b, c, video_paste_riff, e == 0, 0, undo_redo_clone_video_riff, NULL, NULL, NULL);

        delete_video_riff_from_track(a, b);

        paste_video_riff_in_track(video_paste_riff, a, b);
    }
    return 0;
}

/*
================
copy_area_video
================
*/
void copy_area_video(int row_start, int row_end, int column_start, int column_end)
{
    int col;
    int row;
    int riff_nr;
    int found;

    if (trackedit_copy_buffer) {
        destroy_copy_buffer(trackedit_copy_buffer);
    }
    trackedit_copy_buffer = NULL;
    trackedit_copy_buffer = create_copy_buffer(buffer_increment_video_riff_instance,
            buffer_decrement_video_riff_instance);

    found = 0;
    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            riff_nr = get_video_info(row, col);
            if (riff_nr > 0) {
                row_start = row;
                found = 1;
                break;
            }
        }

        if (found) {
            break;
        }
    }

    found = 0;
    for (col = column_start; col <= column_end; col++) {
        for (row = row_start; row <= row_end; row++) {
            riff_nr = get_video_info(row, col);
            if (riff_nr > 0) {
                column_start = col;
                found = 1;
                break;
            }
        }

        if (found) {
            break;
        }
    }

    for (col = column_start; col <= column_end; col++) {
        for (row = row_start; row <= row_end; row++) {
            riff_nr = get_video_info(row, col);
            if (riff_nr == 0) {
                continue;
            }
            if ((riff_nr & 0xC000) != 0x8000 && (riff_nr & 0xC000) != 0) {
                continue;
            }
            add_item_to_copy_buffer(trackedit_copy_buffer, row - row_start, col - column_start, riff_nr & ~0xC000);
        }
    }

    song_selection_mode = 0x306;
}

/*
================
undo_redo_delete_song_area
================
*/
int undo_redo_delete_song_area(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, a, b, c, d, e == 0, f, undo_redo_delete_song_area, NULL, NULL, NULL);

    if (e) {
        paste_area_song(b, a);
    } else {
        delete_area_song(a, c, b, d, f);
    }
    update_grid(song_grid);
    return 0;
}

/*
================
undo_redo_delete_video_area
================
*/
int undo_redo_delete_video_area(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, a, b, c, d, e == 0, f, undo_redo_delete_video_area, NULL, NULL, NULL);

    if (e) {
        paste_area_video(b, a);
    } else {
        delete_area_video(a, c, b, d, f);
    }
    update_grid(song_grid);
    return 0;
}

/*
================
undo_redo_delete_fx_area
================
*/
int undo_redo_delete_fx_area(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, a, b, c, d, e == 0, f, undo_redo_delete_fx_area, NULL, NULL, NULL);

    if (e) {
        paste_area_fx(b, a);
    } else {
        delete_area_fx(a, c, b, d, f);
    }
    update_grid(song_grid);
    return 0;
}

/*
================
delete_area_song

Deletes the riffs that start in the area. With paste_undo only those that the last pasting has added
================
*/
void delete_area_song(int row_start, int row_end, int column_start, int column_end, int paste_undo)
{
    int col;
    int row;
    int riff_nr;

    if (paste_undo == 0) {
        int found;

        found = 0;
        for (row = row_start; row <= row_end; row++) {
            for (col = column_start; col <= column_end; col++) {
                riff_nr = get_song_info(row, col) & ~0xC000;
                if (riff_nr > 0) {
                    row_start = row;
                    found = 1;
                    break;
                }
            }

            if (found) {
                break;
            }
        }

        found = 0;
        for (col = column_start; col <= column_end; col++) {
            for (row = row_start; row <= row_end; row++) {
                riff_nr = get_song_info(row, col) & ~0xC000;
                if (riff_nr > 0) {
                    column_start = col;
                    found = 1;
                    break;
                }
            }

            if (found) {
                break;
            }
        }
    }
    reset_undo_buffer();
    undoredo_add_item(2, row_start, column_start, row_end, column_end, 1, 0, undo_redo_delete_song_area,
            NULL, NULL, NULL);

    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            riff_nr = get_song_info(row, col);
            if ((riff_nr & 0xC000) == 0x8000 || (riff_nr & 0xC000) == 0) {
                riff_nr &= ~0xC000;
                if (riff_nr) {
                    int delete_it;

                    delete_it = 1;
                    if (paste_undo) {
                        int i;
                        int nr_items;

                        nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);
                        delete_it = 0;

                        for (i = 0; i < nr_items; i++) {
                            int cb_offset;
                            int cb_track;
                            int cb_note_nr;

                            get_copy_buffer_item(trackedit_copy_buffer, i, &cb_offset, &cb_track, &cb_note_nr);
                            if (row_start + cb_offset == row && column_start + cb_track == col) {
                                if (trackedit_copy_buffer->items[i].paste_flag == 1) {
                                    delete_it = 1;
                                }
                                break;
                            }
                        }
                    }
                    if (delete_it) {
                        delete_riff_from_track(row, col);
                    }
                }
            }
        }
    }
}

/*
================
delete_area_fx
================
*/
void delete_area_fx(int row_start, int row_end, int column_start, int column_end, int paste_undo)
{
    int col;
    int row;

    if (paste_undo == 0) {
        col = column_start;
        for (row = row_start; row <= row_end; row++) {
            BPM_TRACK *track = col ? track_envelopes.bpm_track : track_envelopes.vol_track;

            if (track[row].ramp_id & 0xF) {
                row_start = row;
                break;
            }
        }
    }

    reset_undo_buffer();
    undoredo_add_item(2, row_start, column_start, row_end, column_end, 1, 0, undo_redo_delete_fx_area,
            NULL, NULL, NULL);

    col = fx_grid->selection.column_start;
    for (row = row_start; row <= row_end; row++) {
        BPM_TRACK *track = col ? track_envelopes.bpm_track : track_envelopes.vol_track;

        if (track[row].ramp_id & 0xF) {
            int delete_it = 1;

            if (paste_undo) {
                int i;
                int nr_items;

                nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);
                delete_it = 0;

                for (i = 0; i < nr_items; i++) {
                    int cb_offset;
                    int cb_track;
                    int cb_note_nr;

                    get_copy_buffer_item(trackedit_copy_buffer, i, &cb_offset, &cb_track, &cb_note_nr);
                    if (row_start + cb_offset == row) {
                        if (trackedit_copy_buffer->items[i].paste_flag == 1) {
                            delete_it = 1;
                        }
                        break;
                    }
                }
            }
            if (delete_it) {
                delete_bpm_vol_track_env(row, col, 0, 0);
            }
        }
    }
}

/*
================
delete_area_video
================
*/
void delete_area_video(int row_start, int row_end, int column_start, int column_end, int paste_undo)
{
    int col;
    int row;
    int riff_nr;

    if (paste_undo == 0) {
        int found;

        found = 0;
        for (row = row_start; row <= row_end; row++) {
            for (col = column_start; col <= column_end; col++) {
                riff_nr = get_video_info(row, col);
                if (riff_nr > 0) {
                    row_start = row;
                    found = 1;
                    break;
                }
            }

            if (found) {
                break;
            }
        }

        found = 0;
        for (col = column_start; col <= column_end; col++) {
            for (row = row_start; row <= row_end; row++) {
                riff_nr = get_video_info(row, col);
                if (riff_nr > 0) {
                    column_start = col;
                    found = 1;
                    break;
                }
            }

            if (found) {
                break;
            }
        }
    }
    reset_undo_buffer();
    undoredo_add_item(2, row_start, column_start, row_end, column_end, 1, 0, undo_redo_delete_video_area,
            NULL, NULL, NULL);

    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            riff_nr = get_video_info(row, col);
            if ((riff_nr & 0xC000) == 0x8000 || (riff_nr & 0xC000) == 0) {
                riff_nr &= ~0xC000;
                if (riff_nr) {
                    int delete_it;

                    delete_it = 1;
                    if (paste_undo) {
                        int i;
                        int nr_items;

                        nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);
                        delete_it = 0;

                        for (i = 0; i < nr_items; i++) {
                            int cb_offset;
                            int cb_track;
                            int cb_note_nr;

                            get_copy_buffer_item(trackedit_copy_buffer, i, &cb_offset, &cb_track, &cb_note_nr);
                            if (row_start + cb_offset == row && column_start + cb_track == col) {
                                if (trackedit_copy_buffer->items[i].paste_flag == 1) {
                                    delete_it = 1;
                                }
                                break;
                            }
                        }
                    }
                    if (delete_it) {
                        delete_video_riff_from_track(row, col);
                    }
                }
            }
        }
    }
}

/*
================
trackedit_doughnut_area_action

The ring menu of an area: 0 copy, 1 cut, 2 delete
================
*/
void trackedit_doughnut_area_action(int action_nr)
{
    int column_start;
    int column_end;
    int row_start;
    int row_end;

    column_start = MIN(current_grid->selection.column_end, current_grid->selection.column_start);
    column_end = MAX(current_grid->selection.column_end, current_grid->selection.column_start);
    row_start = MIN(current_grid->selection.row_end, current_grid->selection.row_start);
    row_end = MAX(current_grid->selection.row_end, current_grid->selection.row_start);

    if (trackedit_copy_buffer) {
        destroy_copy_buffer(trackedit_copy_buffer);
        trackedit_copy_buffer = NULL;
    }

    switch (action_nr) {
    case 0:
        if (layers_displayed) {
            copy_area_layer(row_start, row_end, column_start, column_end);
        } else if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            copy_area_song(row_start, row_end, column_start, column_end);
        } else if (over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)) {
            copy_area_fx(row_start, row_end, column_start, column_end);
        }
        if (over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            copy_area_video(row_start, row_end, column_start, column_end);
        }

        current_grid->selection.selection_mode = 4;
        current_grid->selection.sprite->nr_sprites = 0;
        break;
    case 1:
        if (layers_displayed) {
            copy_area_layer(row_start, row_end, column_start, column_end);
            delete_area_layer(row_start, row_end, column_start, column_end);
        } else if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            copy_area_song(row_start, row_end, column_start, column_end);
            delete_area_song(row_start, row_end, column_start, column_end, 0);
        } else if (over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)) {
            copy_area_fx(row_start, row_end, column_start, column_end);
            delete_area_fx(row_start, row_end, column_start, column_end, 0);
        } else if (over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            copy_area_video(row_start, row_end, column_start, column_end);
            delete_area_video(row_start, row_end, column_start, column_end, 0);
        }
        update_grid(current_grid);

        current_grid->selection.selection_mode = 4;
        current_grid->selection.sprite->nr_sprites = 0;
        break;
    case 2:
        if (layers_displayed) {
            delete_area_layer(row_start, row_end, column_start, column_end);
        } else if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            copy_area_song(row_start, row_end, column_start, column_end);
            delete_area_song(row_start, row_end, column_start, column_end, 0);
        } else if (over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)) {
            copy_area_fx(row_start, row_end, column_start, column_end);
            delete_area_fx(row_start, row_end, column_start, column_end, 0);
        } else if (over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            copy_area_video(row_start, row_end, column_start, column_end);
            delete_area_video(row_start, row_end, column_start, column_end, 0);
        }
        update_grid(current_grid);

        current_grid->selection.selection_mode = 4;
        current_grid->selection.sprite->nr_sprites = 0;
        song_selection_mode = 4;
        break;
    }
}

/*
================
trackedit_doughnut_action

The ring menu of a riff: 0 move, 1 make a copy of its own, 2 change its colour, 3 delete, 4 play it, 5 open the editor
================
*/
void trackedit_doughnut_action(int action_nr)
{
    int col;
    int row;
    int riff_nr = 0;

    if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL)) {
        riff_nr = get_song_info(row, col) & ~0xC000;
    } else if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL)) {
        riff_nr = get_video_info(row, col) & ~0xC000;
    }
    if (riff_nr) {
        switch (action_nr) {
        case 0:
            if (trackedit_copy_buffer) {
                destroy_copy_buffer(trackedit_copy_buffer);
                trackedit_copy_buffer = NULL;
            }

            if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
                if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &col, NULL, NULL,
                        NULL, NULL)) {
                    find_song_riff_head(&row, col);
                    copy_area_song(row, row, col, col);
                    delete_area_song(row, row, col, col, 0);
                    current_grid = song_grid;
                    set_pointer_bounds((song_grid->x + 1) << 4, (song_grid->y + 1) << 4,
                            (song_grid->x + song_grid->w - 1) << 4, (song_grid->y + song_grid->h - 1) << 4);
                }
            }
            if (over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
                if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &col, NULL, NULL,
                        NULL, NULL)) {
                    int x1;
                    int y1;
                    int x2;
                    int y2;

                    find_video_riff_head(&row, col);
                    copy_area_video(row, row, col, col);
                    delete_area_video(row, row, col, col, 0);
                    current_grid = video_grid;

                    if (*video_grid->pVScroll) {
                        x1 = video_grid->x + 1;
                        y1 = video_grid->y + 1;
                        x2 = video_grid->x + video_grid->w - 2;
                        y2 = video_grid->y + video_grid->h - 2;
                        if (col == 4) {
                            y1 = video_grid->y + (video_grid->rows->w + video_grid->rows->spacing) * 4 + 1;
                        } else {
                            y2 = video_grid->y + (video_grid->rows->w + video_grid->rows->spacing) * 4 - 4;
                        }
                    } else {
                        x1 = video_grid->x + 1;
                        y1 = video_grid->y + 1;
                        x2 = video_grid->x + video_grid->w - 2;
                        y2 = video_grid->y + video_grid->h - 2;
                        if (col == 4) {
                            x1 = video_grid->x + (video_grid->columns->w + video_grid->columns->spacing) * 4 + 1;
                        } else {
                            x2 = video_grid->x + (video_grid->columns->w + video_grid->columns->spacing) * 4 - 4;
                        }
                    }
                    set_pointer_bounds(x1 << 4, y1 << 4, x2 << 4, y2 << 4);
                }
            }
            update_grid(current_grid);

            current_grid->selection.selection_mode = 4;
            current_grid->selection.sprite->nr_sprites = 0;
            break;
        case 1:
            {
                int row;
                int column;

                if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int old_riff_nr = get_song_info(row, column) & ~0xC000;
                    int riff_nr = CloneRiff(old_riff_nr);

                    if (riff_nr != -1) {
                        find_song_riff_head(&row, column);
                        reset_undo_buffer();
                        undoredo_add_item(2, row, column, old_riff_nr, riff_nr, 1, 0, undo_redo_clone_riff,
                                NULL, NULL, NULL);

                        RiffUse(riff_nr);
                        pasting_riff_nr = riff_nr;
                        add_item_to_palette(riff_palette, riff_ptr[pasting_riff_nr]->riff_name,
                                (void *) pasting_riff_nr);

                        delete_riff_from_track(row, column);

                        paste_riff_in_track_fast_as_f__k(pasting_riff_nr, row, column);
                    }
                } else if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr = get_video_info(row, column) & ~0xC000;

                    video_paste_riff = clone_video_riff(riff_nr);
                    find_video_riff_head(&row, column);
                    reset_undo_buffer();
                    undoredo_add_item(2, row, column, riff_nr, video_paste_riff, 1, 0, undo_redo_clone_video_riff,
                            NULL, NULL, NULL);

                    delete_video_riff_from_track(row, column);

                    paste_video_riff_in_track(video_paste_riff, row, column);
                }
            }
            break;
        case 2:
            {
                int row;
                int column;

                if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr = get_song_info(row, column) & ~0xC000;

                    ReColourRiff(riff_nr);
                    update_grid(song_grid);
                } else if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr = get_video_info(row, column) & ~0xC000;

                    change_riff_colour(riff_nr);
                    update_grid(video_grid);
                }
            }
            break;
        case 3:
            {
                int row;
                int column;

                if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr = get_song_info(row, column) & ~0xC000;

                    if (riff_nr) {
                        reset_undo_buffer();
                        undoredo_add_item(2, column, row, riff_nr, 0, 0, 0, undo_redo_paste_riff_in_track,
                                undo_redo_delete_riff_from_track, undo_redo_use_action, undo_redo_unuse_action);

                        delete_riff_from_track(row, column);

                        update_grid(song_grid);
                    }
                } else if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr = get_video_info(row, column) & ~0xC000;

                    if (riff_nr) {
                        reset_undo_buffer();

                        undoredo_add_item(2, column, row, riff_nr, 0, 0, 0, undo_redo_video_paste_riff_in_track,
                                undo_redo_video_delete_riff_from_track, undo_redo_VIDEO_use_action,
                                undo_redo_VIDEO_unuse_action);

                        delete_video_riff_from_track(row, column);

                        update_grid(song_grid);
                        update_grid(video_grid);
                    } else {
                        comms_play_vag(0);
                    }
                }
            }
            break;
        case 4:
            {
                int row;
                int column;

                if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr = get_song_info(row, column) & ~0xC000;

                    PS_demo_riff(riff_nr);
                } else if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    int riff_nr = get_video_info(row, column) & ~0xC000;

                    if (column != 4) {
                        VS_Preview_Riff(NULL, 1, riff_nr);
                        library_previewing = 1;
                    }
                }
            }
            break;
        case 5:
            trackedit_doughnut->change_mode = 1;
            break;
        }
    }
}

/*
================
trackedit_init
================
*/
int trackedit_init(void)
{
    int i;

    if (options.video_mode) {
        TRACK_VIDEO_WIDTH = (DEFAULT_RIFF_WIDTH + DEFAULT_RIFF_SPACING) * 5;
    } else {
        TRACK_VIDEO_WIDTH = 0;
    }

    TRACK_FX_WIDTH = (DEFAULT_RIFF_WIDTH + DEFAULT_RIFF_SPACING) * 2;

    video_mute_grid = create_grid(212, 82, TRACK_VIDEO_WIDTH, MUTE_TRACK_HEIGHT, 1, 5, 1, 5, DEFAULT_RIFF_WIDTH,
            DEFAULT_RIFF_HEIGHT, 800, &options.track_scroll_v_h, "trackedit.c", 4144);

    video_mute_grid->rows->a = 64;
    for (i = 0; i < 5; i++) {
        video_mute_grid->columns[i].r = 81;
        video_mute_grid->columns[i].g = 0;
        video_mute_grid->columns[i].b = 81;
        video_mute_grid->columns[i].a = 64;
    }
    video_grid = create_grid(212, MUTE_TRACK_HEIGHT + 82, TRACK_VIDEO_WIDTH, 306 - MUTE_TRACK_HEIGHT, 999, 5, 55, 5,
            DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT, 800, &options.track_scroll_v_h, "trackedit.c", 4156);

    video_grid->initialise_data = video_init_data;
    video_grid->get_data = video_get_data;
    video_grid->render_data = video_render_data;

    for (i = 0; i < video_grid->nr_rows; i++) {
        if (!(i & 3)) {
            video_grid->rows[i].r = 0;
            video_grid->rows[i].g = 0;
            video_grid->rows[i].b = 0;
        } else {
            video_grid->rows[i].r = 17;
            video_grid->rows[i].g = 11;
            video_grid->rows[i].b = 13;
        }
    }

    video_grid->columns[4].r = 107;
    video_grid->columns[4].g = 95;
    video_grid->columns[4].b = 41;

    video_grid->snap_y_on = 1;
    video_sprites = create_sprite_list(330, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT);

    number_mute_grid = create_grid(TRACK_VIDEO_WIDTH + 212, 82, TRACK_NUMBER_WIDTH, MUTE_TRACK_HEIGHT, 1, 1, 1, 1,
            TRACK_NUMBER_WIDTH - 2, DEFAULT_RIFF_HEIGHT, 800, &options.track_scroll_v_h, "trackedit.c", 4190);

    number_mute_grid->columns->r = 81;
    number_mute_grid->columns->g = 0;
    number_mute_grid->columns->b = 81;
    number_mute_grid->columns->a = 64;
    number_mute_grid->rows->a = 64;

    number_grid = create_grid(TRACK_VIDEO_WIDTH + 212, MUTE_TRACK_HEIGHT + 82, TRACK_NUMBER_WIDTH,
            306 - MUTE_TRACK_HEIGHT, 999, 1, 55, 1, TRACK_NUMBER_WIDTH - 2, DEFAULT_RIFF_HEIGHT, 800,
            &options.track_scroll_v_h, "trackedit.c", 4200);

    number_grid->columns->w = 41;
    number_grid->initialise_data = number_init_data;
    number_grid->get_data = number_get_data;
    number_grid->render_data = number_render_data;
    number_grid->snap_y_on = 1;

    fx_mute_grid = create_grid(TRACK_VIDEO_WIDTH + 212 + TRACK_NUMBER_WIDTH, 82, TRACK_FX_WIDTH, MUTE_TRACK_HEIGHT, 1,
            2, 1, 2, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT, 800, &options.track_scroll_v_h, "trackedit.c", 4213);

    fx_mute_grid->columns->r = 81;
    fx_mute_grid->columns->g = 0;
    fx_mute_grid->columns->b = 81;
    fx_mute_grid->columns->a = 64;
    fx_mute_grid->columns[1].r = 81;
    fx_mute_grid->columns[1].g = 0;
    fx_mute_grid->columns[1].b = 81;
    fx_mute_grid->columns[1].a = 64;
    fx_mute_grid->rows->a = 64;

    fx_grid = create_grid(TRACK_VIDEO_WIDTH + 212 + TRACK_NUMBER_WIDTH, MUTE_TRACK_HEIGHT + 82, TRACK_FX_WIDTH,
            306 - MUTE_TRACK_HEIGHT, 999, 2, 55, 2, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT, 800,
            &options.track_scroll_v_h, "trackedit.c", 4229);

    fx_grid->columns->r = 82;
    fx_grid->columns->g = 83;
    fx_grid->columns->b = 41;
    fx_grid->columns[1].r = 0;
    fx_grid->columns[1].g = 70;
    fx_grid->columns[1].b = 130;
    fx_grid->initialise_data = fx_init_data;
    fx_grid->get_data = fx_get_data;
    fx_grid->render_data = fx_render_data;
    fx_grid->snap_y_on = 1;

    fx_sprites = create_sprite_list(220, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT);

    song_mute_grid = create_grid(TRACK_VIDEO_WIDTH + 212 + TRACK_NUMBER_WIDTH + TRACK_FX_WIDTH, 82,
            406 - TRACK_VIDEO_WIDTH - TRACK_NUMBER_WIDTH - TRACK_FX_WIDTH, MUTE_TRACK_HEIGHT, 1, 64, 1, 64,
            DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT, 100, &options.track_scroll_v_h, "trackedit.c", 4250);

    song_mute_grid->rows->a = 64;
    for (i = 0; i < song_mute_grid->nr_columns; i++) {
        song_mute_grid->columns[i].r = 81;
        song_mute_grid->columns[i].g = 0;
        song_mute_grid->columns[i].b = 81;
        song_mute_grid->columns[i].a = 64;
    }
    song_mute_grid->initialise_data = song_mute_init_data;
    song_mute_grid->get_data = song_mute_get_data;
    song_mute_grid->render_data = song_mute_render_data;

    song_grid = create_grid(TRACK_VIDEO_WIDTH + 212 + TRACK_NUMBER_WIDTH + TRACK_FX_WIDTH, MUTE_TRACK_HEIGHT + 82,
            406 - TRACK_VIDEO_WIDTH - TRACK_NUMBER_WIDTH - TRACK_FX_WIDTH, 306 - MUTE_TRACK_HEIGHT, 999, 64, 55, 65,
            DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT, 800, &options.track_scroll_v_h, "trackedit.c", 4271);

    song_grid->initialise_data = song_init_data;
    song_grid->get_data = song_get_data;
    song_grid->render_data = song_render_data;
    song_grid->snap_x_on = 1;
    song_grid->snap_y_on = 1;
    song_grid->playline.sub_position = &PS_bar_count;
    song_grid->playline.max_sub_position = PS_notes_per_beat * PS_beats_per_bar * 32;

    song_sprites = create_sprite_list(7370, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT);

    initialise_library();
    set_library_click_action(0, riff_library_click_action);
    riff_palette = create_palette();
    set_library_palette(0, riff_palette);
    set_palette_click_action(0, riff_palette_click_action);
    set_palette_delete_action(0, riff_palette_delete);

    Video_riff_palette = create_palette();
    set_library_palette(3, Video_riff_palette);
    set_library_click_action(3, Load_Video_Library_Riff);
    set_palette_click_action(3, Load_Video_User_Riff);
    set_palette_delete_action(3, video_riff_palette_delete);

    pasting_riff_nr = 0;
    i = PS_get_current_bpm();
    Set_Bpm_At_Pointer(i);

    if (trackedit_copy_buffer) {
        destroy_copy_buffer(trackedit_copy_buffer);
    }
    trackedit_copy_buffer = NULL;
    trackedit_copy_buffer = create_copy_buffer(buffer_increment_riff_instance, buffer_decrement_riff_instance);

    trackedit_doughnut_area = create_doughnut6(ICON_DONUT_COPY, trackedit_doughnut_area_action, ICON_DONUT_CUT,
            trackedit_doughnut_area_action, ICON_DONUT_DELETE, trackedit_doughnut_area_action, 0,
            trackedit_doughnut_area_action, 0, trackedit_doughnut_area_action, 0, trackedit_doughnut_area_action);

    trackedit_doughnut = create_doughnut6(ICON_DONUT_MOVE, trackedit_doughnut_action, ICON_DONUT_CLONE,
            trackedit_doughnut_action, ICON_DONUT_RECOLOUR_RIFF, trackedit_doughnut_action, ICON_DONUT_DELETE,
            trackedit_doughnut_action, ICON_DONUT_DEMO_RIFF, trackedit_doughnut_action, ICON_DONUT_RIFFEDIT,
            trackedit_doughnut_action);

    adjust_track_grids();
    return 0;
}

/*
================
song_mute_init_data
================
*/
void song_mute_init_data(struct _grid_ *grid)
{
}

/*
================
song_mute_get_data
================
*/
void song_mute_get_data(int cell_x, int cell_y, int cell_w, int cell_h, int physical_x, int physical_y, int sprite,
        struct _grid_ *grid)
{
}

/*
================
song_mute_render_data
================
*/
void song_mute_render_data(struct _grid_ *grid)
{
}

ICON_INFO bpm_icon_info[4] = {
    { 336, 428, ICON_BPMRAMP0_OFF, TOOL_TIP_0230 },
    { 388, 428, ICON_BPMRAMP1_OFF, TOOL_TIP_0231 },
    { 440, 428, ICON_BPMRAMP2_OFF, TOOL_TIP_0232 },
    { 222, 412, ICON_BPM_MODE, NO_MESSAGE }
};

const ICON_INFO bpm_vol_slider_info[2][3] = {
    {
        { 491, 423, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0233 },
        { 603, 423, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0235 },
        { 500, 423, ICON_HUM_SCROLLBAR, TOOL_TIP_0237 }
    },
    {
        { 491, 444, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0234 },
        { 603, 444, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0236 },
        { 500, 444, ICON_HUM_SCROLLBAR, TOOL_TIP_0238 }
    }
};

int ramp_icons[6] = { ICON_BPMRAMP0_OFF, ICON_BPMRAMP1_OFF, ICON_BPMRAMP2_OFF, ICON_BPMRAMP0_ON, ICON_BPMRAMP1_ON, ICON_BPMRAMP2_ON };

int bpm_vol_slider[2] = { -1, -1 };

int bpm_vol_changed = 0;

/*
================
get_ramp1_button

The tutorial points at these buttons
================
*/
BUTTON *get_ramp1_button(void)
{
    return bpm_vol_button[0];
}

/*
================
get_ramp2_button
================
*/
BUTTON *get_ramp2_button(void)
{
    return bpm_vol_button[1];
}

/*
================
get_ramp3_button
================
*/
BUTTON *get_ramp3_button(void)
{
    return bpm_vol_button[2];
}

/*
================
get_left1_button
================
*/
BUTTON *get_left1_button(void)
{
    return bpm_vol_button[0];
}

/*
================
get_left2_button
================
*/
BUTTON *get_left2_button(void)
{
    return bpm_vol_button[1];
}

/*
================
get_right1_button
================
*/
BUTTON *get_right1_button(void)
{
    return bpm_vol_button[2];
}

/*
================
get_right2_button
================
*/
BUTTON *get_right2_button(void)
{
    return bpm_vol_button[3];    // BUG: there are only three
}

/*
================
undo_redo_bpm_env_resize
================
*/
int undo_redo_bpm_env_resize(int a, int b, int c, int d, int e, int f)
{
    BPM_TRACK *p_track;
    BPM_TRACK temp_track;

    if (d) {
        c = bpm_vol_find_riff_head(a, b);
    }
    undoredo_add_item(2, a, c, b, 0, 0, 0, undo_redo_bpm_env_resize, NULL, NULL, NULL);

    p_track = a ? &track_envelopes.bpm_track[c] : &track_envelopes.vol_track[c];
    memcpy(&temp_track, p_track, sizeof(temp_track));
    delete_bpm_vol_track_env(c, a, 1, 0);
    new_bpm_vol_track_env(b, undo_redo_bpm_vol_track.length, undo_redo_bpm_vol_track.from, undo_redo_bpm_vol_track.to,
            undo_redo_bpm_vol_track.ramp_id, a);
    memcpy(&undo_redo_bpm_vol_track, &temp_track, sizeof(undo_redo_bpm_vol_track));
    update_grid(song_grid);

    if (trackedit_mode == 1 || trackedit_mode == 3) {
        bpm_vol_parameters_destroy_icons();
    }
    return 0;
}

/*
================
undo_redo_bpm_env_delete
================
*/
int undo_redo_bpm_env_delete(int a, int b, int c, int d, int e, int f)
{
    BPM_TRACK *p_track;

    undoredo_add_item(2, a, b, c == 0, 0, 0, 0, undo_redo_bpm_env_delete, NULL, NULL, NULL);

    p_track = a ? &track_envelopes.bpm_track[b] : &track_envelopes.vol_track[b];
    if (c) {
        memcpy(&undo_redo_bpm_vol_track, p_track, sizeof(undo_redo_bpm_vol_track));
        delete_bpm_vol_track_env(b, a, 0, 0);
    } else {
        new_bpm_vol_track_env(b, undo_redo_bpm_vol_track.length, undo_redo_bpm_vol_track.from,
                undo_redo_bpm_vol_track.to, undo_redo_bpm_vol_track.ramp_id, a);
    }
    update_grid(song_grid);

    if (trackedit_mode == 1 || trackedit_mode == 3) {
        bpm_vol_parameters_destroy_icons();
    }
    return 0;
}

/*
================
undo_redo_bpm_env_from
================
*/
int undo_redo_bpm_env_from(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, bpm_vol_editing.from, 0, 0, 0, 0, 0, undo_redo_bpm_env_from, NULL, NULL, NULL);

    bpm_vol_editing.from = a;
    set_slider_value(bpm_vol_slider[0], bpm_vol_editing.from);

    return 0;
}

/*
================
undo_redo_bpm_env_to
================
*/
int undo_redo_bpm_env_to(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, bpm_vol_editing.to, 0, 0, 0, 0, 0, undo_redo_bpm_env_to, NULL, NULL, NULL);

    bpm_vol_editing.to = a;
    set_slider_value(bpm_vol_slider[1], bpm_vol_editing.to);

    return 0;
}

/*
================
undo_redo_vol_env_from
================
*/
int undo_redo_vol_env_from(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, bpm_vol_editing.from, 0, 0, 0, 0, 0, undo_redo_vol_env_from, NULL, NULL, NULL);

    bpm_vol_editing.from = a;
    set_slider_value(bpm_vol_slider[0], bpm_vol_editing.from / 327);

    return 0;
}

/*
================
undo_redo_vol_env_to
================
*/
int undo_redo_vol_env_to(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, bpm_vol_editing.to, 0, 0, 0, 0, 0, undo_redo_vol_env_to, NULL, NULL, NULL);

    bpm_vol_editing.to = a;
    set_slider_value(bpm_vol_slider[1], bpm_vol_editing.to / 327);

    return 0;
}

/*
================
undo_redo_bpm_vol_ramp
================
*/
int undo_redo_bpm_vol_ramp(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, bpm_vol_editing.ramp_id, 0, 0, 0, 0, 0, undo_redo_bpm_vol_ramp, NULL, NULL, NULL);

    bpm_vol_editing.ramp_id = a;

    return 0;
}

/*
================
bpm_from_slider_callback
================
*/
void bpm_from_slider_callback(int value)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
        bpm_vol_changed = 1;
    }
    if (logit) {
        reset_undo_buffer();
        undoredo_add_item(2, bpm_vol_editing.from, 0, 0, 0, 0, 0, undo_redo_bpm_env_from, NULL, NULL, NULL);
    }

    bpm_vol_editing.from = value;
}

/*
================
bpm_to_slider_callback
================
*/
void bpm_to_slider_callback(int value)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
        bpm_vol_changed = 1;
    }
    if (logit) {
        reset_undo_buffer();
        undoredo_add_item(2, bpm_vol_editing.to, 0, 0, 0, 0, 0, undo_redo_bpm_env_to, NULL, NULL, NULL);
    }

    bpm_vol_editing.to = value;
}

/*
================
vol_from_slider_callback
================
*/
void vol_from_slider_callback(int value)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
        bpm_vol_changed = 1;
    }
    if (logit) {
        reset_undo_buffer();
        undoredo_add_item(2, bpm_vol_editing.from, 0, 0, 0, 0, 0, undo_redo_vol_env_from, NULL, NULL, NULL);
    }

    bpm_vol_editing.from = value * 32767 / 100;
}

/*
================
vol_to_slider_callback
================
*/
void vol_to_slider_callback(int value)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
        bpm_vol_changed = 1;
    }
    if (logit) {
        reset_undo_buffer();
        undoredo_add_item(2, bpm_vol_editing.to, 0, 0, 0, 0, 0, undo_redo_vol_env_to, NULL, NULL, NULL);
    }

    bpm_vol_editing.to = value * 32767 / 100;
}

/*
================
bpm_vol_parameters_init

Opens the window for a change of tempo, 40 to 300, or of volume, 0 to 100 percent
================
*/
void bpm_vol_parameters_init(int index, int column)
{
    int i;

    callback_editbpm();
    deactivate_all_icons_but_savesess();

    bpm_vol_index = index;
    bpm_vol_max = column ? 300 : 100;
    bpm_vol_min = column ? 40 : 0;

    saved_spectrum_modes = spectrum_modes;
    spectrum_modes = 0;
    Remove_icon(1, 0);
    Remove_icon(2, 0);
    Remove_icon(0, 0);

    memcpy(&bpm_vol_editing, (column ? &track_envelopes.bpm_track[bpm_vol_index]
            : &track_envelopes.vol_track[bpm_vol_index]), sizeof(bpm_vol_editing));

    for (i = 0; i < NUM_BPM_ICONS; i++) {
        if (i == 3) {
            bpm_vol_icon_id[i] = BF_IconPrint(column ? bpm_icon_info[i].icon : bpm_icon_info[i].icon - 1,
                    bpm_icon_info[i].x, bpm_icon_info[i].y, 2900, 0x80FFDF28, 0);
        } else {
            bpm_vol_icon_id[i] = BF_IconPrint(bpm_icon_info[i].icon, bpm_icon_info[i].x, bpm_icon_info[i].y, 2900,
                    0x80FFDF28, 0);
        }
    }
    for (i = 0; i < 3; i++) {
        int width;
        int height;

        BF_IconGetSize(bpm_icon_info[i].icon, &width, &height);

        bpm_vol_button[i] = Create_Button(bpm_icon_info[i].x, bpm_icon_info[i].y, width, height, click_fx_dummy, NULL,
                set_cursor_over, reset_cursor_over, 1, NULL, bpm_icon_info[i].tool_tip);

        bpm_vol_button[i]->data_store = &bpm_vol_cursor_over[i];
        bpm_vol_cursor_over[i] = 0;
    }

    if (column) {
        bpm_vol_slider[0] = create_slider(bpm_vol_slider_info[0][0].x, bpm_vol_slider_info[0][0].y,
                bpm_vol_slider_info[0][1].x, bpm_vol_slider_info[0][1].y, 2900, 0, bpm_vol_min, bpm_vol_max,
                bpm_vol_editing.from, bpm_from_slider_callback, bpm_vol_slider_info[0][0].icon,
                bpm_vol_slider_info[0][0].tool_tip, bpm_vol_slider_info[0][1].icon, bpm_vol_slider_info[0][1].tool_tip,
                bpm_vol_slider_info[0][2].icon, bpm_vol_slider_info[0][2].tool_tip, 1);

        bpm_vol_slider[1] = create_slider(bpm_vol_slider_info[1][0].x, bpm_vol_slider_info[1][0].y,
                bpm_vol_slider_info[1][1].x, bpm_vol_slider_info[1][1].y, 2900, 0, bpm_vol_min, bpm_vol_max,
                bpm_vol_editing.to, bpm_to_slider_callback, bpm_vol_slider_info[1][0].icon,
                bpm_vol_slider_info[1][0].tool_tip, bpm_vol_slider_info[1][1].icon, bpm_vol_slider_info[1][1].tool_tip,
                bpm_vol_slider_info[1][2].icon, bpm_vol_slider_info[1][2].tool_tip, 1);
    } else {
        bpm_vol_slider[0] = create_slider(bpm_vol_slider_info[0][0].x, bpm_vol_slider_info[0][0].y,
                bpm_vol_slider_info[0][1].x, bpm_vol_slider_info[0][1].y, 2900, 0, bpm_vol_min, bpm_vol_max,
                bpm_vol_editing.from / 327, vol_from_slider_callback, bpm_vol_slider_info[0][0].icon,
                bpm_vol_slider_info[0][0].tool_tip, bpm_vol_slider_info[0][1].icon, bpm_vol_slider_info[0][1].tool_tip,
                bpm_vol_slider_info[0][2].icon, bpm_vol_slider_info[0][2].tool_tip, 3);

        bpm_vol_slider[1] = create_slider(bpm_vol_slider_info[1][0].x, bpm_vol_slider_info[1][0].y,
                bpm_vol_slider_info[1][1].x, bpm_vol_slider_info[1][1].y, 2900, 0, bpm_vol_min, bpm_vol_max,
                bpm_vol_editing.to / 327, vol_to_slider_callback, bpm_vol_slider_info[1][0].icon,
                bpm_vol_slider_info[1][0].tool_tip, bpm_vol_slider_info[1][1].icon, bpm_vol_slider_info[1][1].tool_tip,
                bpm_vol_slider_info[1][2].icon, bpm_vol_slider_info[1][2].tool_tip, 3);
    }

    trackedit_mode = column ? 1 : 3;
    {
        int width;
        int height;

        BF_IconGetSize(bpm_icon_info[0].icon, &width, &height);
        pointer_auto_move_set(bpm_icon_info[0].x + (width >> 1), bpm_icon_info[0].y + (height >> 1));
    }

    bpm_vol_changed = 0;
    comms_play_vag(4);
}

/*
================
bpm_vol_parameters_destroy_icons
================
*/
void bpm_vol_parameters_destroy_icons(void)
{
    int i;

    reactivate_all_icons_but_savesess();
    for (i = 0; i < NUM_BPM_ICONS; i++) {
        BF_IconUnPrint(&bpm_vol_icon_id[i]);
    }
    for (i = 0; i < 3; i++) {
        Destroy_Button(bpm_vol_button[i]);
        bpm_vol_button[i] = NULL;
    }

    spectrum_modes = saved_spectrum_modes;
    Reenstate_icon(1, 0);
    Reenstate_icon(2, 0);
    Reenstate_icon(0, 0);

    trackedit_mode = 0;

    for (i = 0; i < 2; i++) {
        destroy_slider(&bpm_vol_slider[i]);
    }
}

/*
================
bpm_vol_parameters_destroy
================
*/
void bpm_vol_parameters_destroy(void)
{
    bpm_vol_parameters_destroy_icons();

    if (bpm_vol_changed) {
        reset_undo_buffer();
    }
    pointer_auto_move_back();
    comms_play_vag(3);
}

/*
================
bpm_vol_msg_apply_changes_yes
================
*/
void bpm_vol_msg_apply_changes_yes(void)
{
    if (bpm_vol_editing.from <= bpm_vol_editing.to) {
        if (bpm_vol_editing.ramp_id % 2 == 0) {
            bpm_vol_editing.ramp_id--;
        }
    } else if (bpm_vol_editing.ramp_id % 2 == 1) {
        bpm_vol_editing.ramp_id++;
    }
    delete_bpm_vol_track_env(bpm_vol_index, trackedit_mode == 1, 1, 0);

    new_bpm_vol_track_env(bpm_vol_index, bpm_vol_editing.length, bpm_vol_editing.from, bpm_vol_editing.to,
            bpm_vol_editing.ramp_id, trackedit_mode == 1);

    update_grid(fx_grid);

    bpm_vol_parameters_destroy();
}

/*
================
bpm_vol_parameters_render
================
*/
void bpm_vol_parameters_render(int x, int y, int z, int alpha)
{
    int i;

    for (i = 0; i < NUM_BPM_ICONS; i++) {
        BF_IconEditXYZ(bpm_vol_icon_id[i], bpm_icon_info[i].x + x, bpm_icon_info[i].y + y, z, 0);
        BF_IconEditRGBA(bpm_vol_icon_id[i], (alpha << 24) | 0xFFDF28);
    }

    for (i = 0; i < 3; i++) {
        BF_IconEditIcon(bpm_vol_icon_id[i], (bpm_vol_editing.ramp_id - 1) / 2 == i ? ramp_icons[i + 3] : ramp_icons[i]);
    }
}

/*
================
bpm_vol_parameters_loop
================
*/
void bpm_vol_parameters_loop(void)
{
    int i;

    bpm_vol_parameters_render(trackedit_bottom_window_x, trackedit_bottom_window_y, trackedit_bottom_window_z,
            trackedit_bottom_window_alpha);

    if (message_active == 0) {
        for (i = 0; i < 3; i++) {
            Process_Button(bpm_vol_button[i]);
        }
        if (*controller1.OFFaction_btn) {
            for (i = 0; i < 3; i++) {
                if (bpm_vol_cursor_over[i]) {
                    callback_ramp(i + 1);

                    reset_undo_buffer();
                    undoredo_add_item(2, bpm_vol_editing.ramp_id, 0, 0, 0, 0, 0, undo_redo_bpm_vol_ramp,
                            NULL, NULL, NULL);

                    bpm_vol_changed = 1;
                    bpm_vol_editing.ramp_id = (i + 1) * 2;
                }
            }
        }
        if (*controller1.OFFcancel_btn) {
            callback_endeditbpm();

            if (bpm_vol_changed) {
                Create_Message2(1, APPLY_CHANGES, 1, 1, 1, bpm_vol_msg_apply_changes_yes, bpm_vol_parameters_destroy);
                *controller1.OFFcancel_btn = 0;
            } else {
                bpm_vol_parameters_destroy();
            }
        }
    }
}

ICON_INFO fx_parameters_icon_info[NUM_FX_PARAMETER_ICONS] = {
    { 333, 429, ICON_HUM_FX1OFF, TOOL_TIP_0172 },
    { 377, 429, ICON_HUM_FX1OFF, TOOL_TIP_0173 },
    { 421, 429, ICON_HUM_FX1OFF, TOOL_TIP_0174 },
    { 465, 429, ICON_HUM_FX1OFF, TOOL_TIP_0175 },
    { 222, 412, ICON_FX_MODE_NEW, NO_MESSAGE }
};

ICON_INFO fx_slider_info[2][3] = {
    {
        { 512, 423, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0177 },
        { 603, 423, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0179 },
        { 521, 423, ICON_HUM_SCROLLBAR, TOOL_TIP_0181 }
    },
    {
        { 512, 444, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0176 },
        { 603, 444, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0178 },
        { 521, 444, ICON_HUM_SCROLLBAR, TOOL_TIP_0180 }
    }
};

int fx_slider[2] = { -1, -1 };

int fx_parameters_changed = 0;

/*
================
global_fx
================
*/
BUTTON *global_fx(int whichone)
{
    switch (whichone) {
    case 0:
        return fx_parameters_button[0];
        break;
    case 1:
        return fx_parameters_button[1];
        break;
    case 2:
        return fx_parameters_button[2];
        break;
    case 3:
        return fx_parameters_button[3];
        break;
    }
    return NULL;
}

/*
================
get_fx_slider
================
*/
int get_fx_slider(int whichone)
{
    return fx_slider[whichone];
}

/*
================
undo_redo_fx_slider
================
*/
int undo_redo_fx_slider(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, fx_parameters[b].slider_value[c], b, c, 0, 0, 0, undo_redo_fx_slider, NULL, NULL, NULL);

    fx_parameters[b].slider_value[c] = a;
    set_slider_value(fx_slider[c], fx_parameters[b].slider_value[c]);

    return 0;
}

/*
================
fx_from_slider_callback
================
*/
void fx_from_slider_callback(int value)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
    }
    if (logit) {
        reset_undo_buffer();
        undoredo_add_item(2, fx_parameters[current_fx].slider_value[0], current_fx, 0, 0, 0, 0, undo_redo_fx_slider,
                NULL, NULL, NULL);

        fx_parameters_changed = 1;
    }
    fx_parameters[current_fx].slider_value[0] = value;
}

/*
================
fx_to_slider_callback
================
*/
void fx_to_slider_callback(int value)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
    }
    if (logit) {
        reset_undo_buffer();
        undoredo_add_item(2, fx_parameters[current_fx].slider_value[1], current_fx, 1, 0, 0, 0, undo_redo_fx_slider,
                NULL, NULL, NULL);

        fx_parameters_changed = 1;
    }
    fx_parameters[current_fx].slider_value[1] = value;
}

/*
================
fx_parameters_update

Turns the sliders' percents into the parameters of the four effects: 0 delay, 1 low-pass filter, 2 chorus, 3 reverb
================
*/
void fx_parameters_update(void)
{
    int i;
    int j;

    soundfx[0].output_level = (int) (fx_parameters[0].slider_value[0] * 32767.0f / 100.0f);

    soundfx[0].param[0] = fx_parameters[0].slider_value[1] * 6000.0f / 100.0f;
    soundfx[0].param[1] = fx_parameters[0].slider_value[1] * 6000.0f / 100.0f;

    delayWritePosL = (int) (soundfx[0].param[0] * 24000.0f / 1000.0f);
    delayWritePosR = (int) (soundfx[0].param[1] * 24000.0f / 1000.0f);
    soundfx[0].param[6] = soundfx[0].param[0];
    soundfx[0].param[7] = soundfx[0].param[1];
    delayReadPosL = 0;
    delayReadPosR = 0;

    soundfx[1].param[0] = fx_parameters[1].slider_value[1] * 5000.0f / 100.0f;
    soundfx[1].param[1] = DEG2RAD(360.0f) / (fx_parameters[1].slider_value[0] * 500.0f / 100.0f);
    soundfx[1].param[2] = soundfx[1].param[0] - soundfx[1].param[3];

    soundfx[2].param[1] = soundfx[2].param[0] = 0.0f;
    soundfx[2].param[3] = soundfx[2].param[2] = DEG2RAD(360.0f)
            / ((100 - fx_parameters[2].slider_value[0]) * 24000.0f / 100.0f);
    soundfx[2].param[5] = soundfx[2].param[4] = fx_parameters[2].slider_value[1] * 400.0f / 100.0f;

    soundfx[3].param[17] = fx_parameters[3].slider_value[1] / 100.0f;

    soundfx[3].param[12] = soundfx[3].param[4] = fx_parameters[3].slider_value[0] * 5298.0f / 100.0f;
    soundfx[3].param[13] = soundfx[3].param[5] = fx_parameters[3].slider_value[0] * 9712.0f / 100.0f;
    soundfx[3].param[14] = soundfx[3].param[6] = fx_parameters[3].slider_value[0] * 12244.0f / 100.0f;
    soundfx[3].param[15] = soundfx[3].param[7] = fx_parameters[3].slider_value[0] * 8148.0f / 100.0f;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 20; j++) {
            soundfx[i].fixparam[j] = float2fix(soundfx[i].param[j]);
        }
    }
    soundfx[3].fixparam[4] >>= 8;
    soundfx[3].fixparam[5] >>= 8;
    soundfx[3].fixparam[6] >>= 8;
    soundfx[3].fixparam[7] >>= 8;
    soundfx[3].fixparam[12] >>= 8;
    soundfx[3].fixparam[13] >>= 8;
    soundfx[3].fixparam[14] >>= 8;
    soundfx[3].fixparam[15] >>= 8;
}

/*
================
fx_parameters_set_values
================
*/
void fx_parameters_set_values(void)
{
    fx_parameters[0].slider_value[0] = 100;
    fx_parameters[0].slider_value[1] = 1;

    fx_parameters[1].slider_value[0] = 40;
    fx_parameters[1].slider_value[1] = 20;

    fx_parameters[2].slider_value[0] = 0;
    fx_parameters[2].slider_value[1] = 20;

    fx_parameters[3].slider_value[0] = 12;
    fx_parameters[3].slider_value[1] = 50;
    fx_parameters_update();
}

/*
================
fx_parameters_editor_init
================
*/
void fx_parameters_editor_init(void)
{
    int i;

    memcpy(temp_fx_parameters, fx_parameters, sizeof(temp_fx_parameters));
    fx_parameters_changed = 0;

    deactivate_all_icons_but_savesess();

    saved_spectrum_modes = spectrum_modes;
    spectrum_modes = 0;
    Remove_icon(1, 0);
    Remove_icon(2, 0);
    Remove_icon(0, 0);

    for (i = 0; i < NUM_FX_PARAMETER_ICONS; i++) {
        fx_parameters_icon_id[i] = BF_IconPrint(fx_parameters_icon_info[i].icon, fx_parameters_icon_info[i].x,
                fx_parameters_icon_info[i].y, 2900, 0x80FFDF28, 0);
    }

    for (i = 0; i < 4; i++) {
        int width;
        int height;

        BF_IconGetSize(fx_parameters_icon_info[i].icon, &width, &height);

        fx_parameters_button[i] = Create_Button(fx_parameters_icon_info[i].x, fx_parameters_icon_info[i].y, width,
                height, click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL,
                fx_parameters_icon_info[i].tool_tip);

        fx_parameters_button[i]->data_store = &fx_parameters_cursor_over[i];
        fx_parameters_cursor_over[i] = 0;
    }

    fx_slider[0] = create_slider(fx_slider_info[0][0].x, fx_slider_info[0][0].y, fx_slider_info[0][1].x,
            fx_slider_info[0][0].y, 2900, 0, 0, 100, fx_parameters[current_fx].slider_value[0], fx_from_slider_callback,
            fx_slider_info[0][0].icon, fx_slider_info[0][0].tool_tip, fx_slider_info[0][1].icon,
            fx_slider_info[0][1].tool_tip, fx_slider_info[0][2].icon, fx_slider_info[0][2].tool_tip, 3);

    fx_slider[1] = create_slider(fx_slider_info[1][0].x, fx_slider_info[1][0].y, fx_slider_info[1][1].x,
            fx_slider_info[1][0].y, 2900, 0, 0, 100, fx_parameters[current_fx].slider_value[1], fx_to_slider_callback,
            fx_slider_info[1][0].icon, fx_slider_info[1][0].tool_tip, fx_slider_info[1][1].icon,
            fx_slider_info[1][1].tool_tip, fx_slider_info[1][2].icon, fx_slider_info[1][2].tool_tip, 3);

    trackedit_mode = 2;
    {
        int width;
        int height;

        BF_IconGetSize(fx_parameters_icon_info[FX_1_OFF_ICON].icon, &width, &height);
        pointer_auto_move_set(fx_parameters_icon_info[FX_1_OFF_ICON].x + (width >> 1),
                fx_parameters_icon_info[FX_1_OFF_ICON].y + (height >> 1));
    }
    reset_undo_buffer();
    comms_play_vag(4);
}

/*
================
fx_parameters_editor_destroy
================
*/
void fx_parameters_editor_destroy(void)
{
    int i;

    reactivate_all_icons_but_savesess();

    for (i = 0; i < NUM_FX_PARAMETER_ICONS; i++) {
        BF_IconUnPrint(&fx_parameters_icon_id[i]);
    }
    for (i = 0; i < 4; i++) {
        Destroy_Button(fx_parameters_button[i]);
        fx_parameters_button[i] = NULL;
    }

    spectrum_modes = saved_spectrum_modes;
    Reenstate_icon(1, 0);
    Reenstate_icon(2, 0);
    Reenstate_icon(0, 0);

    trackedit_mode = 0;
    parameters_mode = 0;

    ToolTip_SetMode(2, 0);

    pointer_auto_move_back();

    for (i = 0; i < 2; i++) {
        destroy_slider(&fx_slider[i]);
    }
    fx_parameters_update();
    reset_undo_buffer();
    comms_play_vag(3);
}

/*
================
fx_parameters_msg_apply_changes_no
================
*/
void fx_parameters_msg_apply_changes_no(void)
{
    memcpy(fx_parameters, temp_fx_parameters, sizeof(fx_parameters));
    fx_parameters_editor_destroy();
}

/*
================
fx_parameters_editor_render
================
*/
void fx_parameters_editor_render(int x, int y, int z, int alpha)
{
    int i;

    for (i = 0; i < NUM_FX_PARAMETER_ICONS; i++) {
        BF_IconEditXYZ(fx_parameters_icon_id[i], fx_parameters_icon_info[i].x + x,
                fx_parameters_icon_info[i].y + y, z, 0);
        BF_IconEditRGBA(fx_parameters_icon_id[i], (alpha << 24) | 0xFFDF28);
    }

    for (i = 0; i < 4; i++) {
        BF_IconEditIcon(fx_parameters_icon_id[i], i + (current_fx == i ? ICON_HUM_FX1ON : ICON_HUM_FX1OFF));
    }
}

/*
================
fx_parameters_editor_loop
================
*/
void fx_parameters_editor_loop(void)
{
    int i;

    fx_parameters_editor_render(trackedit_bottom_window_x, trackedit_bottom_window_y, trackedit_bottom_window_z,
            trackedit_bottom_window_alpha);

    if (message_active == 0) {
        for (i = 0; i < 4; i++) {
            Process_Button(fx_parameters_button[i]);
        }
        if (*controller1.OFFaction_btn) {
            for (i = 0; i < 4; i++) {
                if (fx_parameters_cursor_over[i]) {
                    current_fx = i;
                    set_slider_value(fx_slider[0], fx_parameters[current_fx].slider_value[0]);
                    if (current_fx == 1) {
                        set_slider_min_max_value(fx_slider[1], 1, 100, fx_parameters[current_fx].slider_value[1]);
                    } else {
                        set_slider_min_max_value(fx_slider[1], 0, 100, fx_parameters[current_fx].slider_value[1]);
                    }
                }
            }
            switch (current_fx) {
            case 0:
                ToolTip_SetMode(1, 0);
                break;
            case 1:
                ToolTip_SetMode(1, 1);
                break;
            case 2:
                ToolTip_SetMode(1, 2);
                break;
            case 3:
                ToolTip_SetMode(1, 3);
                break;
            }
        }

        if (*controller1.OFFcancel_btn) {
            callback_exit();

            if (fx_parameters_changed) {
                Create_Message2(1, APPLY_CHANGES, 1, 1, 1, fx_parameters_editor_destroy,
                        fx_parameters_msg_apply_changes_no);
                *controller1.OFFcancel_btn = 0;
            } else {
                fx_parameters_editor_destroy();
            }
        }
    }
}
