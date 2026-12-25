// scaler.c -- positions and cell sizes of the grids of the riff and the track editor, and the slider that changes them
// (mode 7)

#include "common.h"

int scaler_slider = -1;
int dotrackedit;
static int g_nBase;

/*
================
riff_grids_setpos

Places the keyboard, the notes and the counts of bars and octaves, for time running across or down
================
*/
void riff_grids_setpos(void)
{
    if (riff_grid) {
        keyboard_grid->changed = riff_grid->changed = bar_count_grid->changed = octave_count_grid->changed = 1;

        if (options.riff_scroll_v_h) {
            keyboard_grid->w = 38;
            riff_grid->w = 356;
            octave_count_grid->w = 14;
            bar_count_grid->w = riff_grid->w;

            keyboard_grid->h = 283;
            riff_grid->h = 294;
            octave_count_grid->h = 294;
            bar_count_grid->h = 12;

            octave_count_grid->x = 212;
            keyboard_grid->x = 226;
            riff_grid->x = 264;
            bar_count_grid->x = riff_grid->x;

            keyboard_grid->y = 94;
            riff_grid->y = 94;
            octave_count_grid->y = 94;
            bar_count_grid->y = 82;
        } else {
            keyboard_grid->w = 370;
            riff_grid->w = 390;
            octave_count_grid->w = keyboard_grid->w;
            bar_count_grid->w = 14;

            keyboard_grid->h = 38;
            riff_grid->h = 245;
            octave_count_grid->h = 12;
            bar_count_grid->h = riff_grid->h;

            keyboard_grid->x = 228;
            riff_grid->x = keyboard_grid->x;
            octave_count_grid->x = keyboard_grid->x;
            bar_count_grid->x = 212;

            octave_count_grid->y = 82;
            keyboard_grid->y = 94;
            riff_grid->y = 143;
            bar_count_grid->y = riff_grid->y;
        }
    }
}

/*
================
track_grids_setpos

Places the grids for video, numbers, effects and song with their mute buttons side by side, or one below the other
================
*/
void track_grids_setpos(void)
{
    video_mute_grid->changed = video_grid->changed = number_mute_grid->changed = number_grid->changed = 1;
    fx_mute_grid->changed = fx_grid->changed = song_mute_grid->changed = song_grid->changed = 1;

    if (options.track_scroll_v_h == 0) {
        video_mute_grid->x = 212;
        video_mute_grid->y = 82;
        video_mute_grid->w = TRACK_VIDEO_WIDTH;
        video_mute_grid->h = DEFAULT_RIFF_HEIGHT;

        video_grid->x = 212;
        video_grid->y = DEFAULT_RIFF_HEIGHT + 82;
        video_grid->w = TRACK_VIDEO_WIDTH;
        video_grid->h = 306 - DEFAULT_RIFF_HEIGHT;

        number_mute_grid->x = TRACK_VIDEO_WIDTH + 212;
        number_mute_grid->y = 82;
        number_mute_grid->w = TRACK_NUMBER_WIDTH;
        number_mute_grid->h = DEFAULT_RIFF_HEIGHT;

        number_grid->x = TRACK_VIDEO_WIDTH + 212;
        number_grid->y = DEFAULT_RIFF_HEIGHT + 82;
        number_grid->w = TRACK_NUMBER_WIDTH;
        number_grid->h = 306 - DEFAULT_RIFF_HEIGHT;

        fx_mute_grid->x = TRACK_VIDEO_WIDTH + 212 + TRACK_NUMBER_WIDTH;
        fx_mute_grid->y = 82;
        fx_mute_grid->w = TRACK_FX_WIDTH;
        fx_mute_grid->h = DEFAULT_RIFF_HEIGHT;

        fx_grid->x = TRACK_VIDEO_WIDTH + 212 + TRACK_NUMBER_WIDTH;
        fx_grid->y = DEFAULT_RIFF_HEIGHT + 82;
        fx_grid->w = TRACK_FX_WIDTH;
        fx_grid->h = 306 - DEFAULT_RIFF_HEIGHT;

        song_mute_grid->x = TRACK_VIDEO_WIDTH + 212 + TRACK_NUMBER_WIDTH + TRACK_FX_WIDTH;
        song_mute_grid->y = 82;
        song_mute_grid->w = 406 - (TRACK_VIDEO_WIDTH + TRACK_NUMBER_WIDTH + TRACK_FX_WIDTH);
        song_mute_grid->h = DEFAULT_RIFF_HEIGHT;

        song_grid->x = TRACK_VIDEO_WIDTH + 212 + TRACK_NUMBER_WIDTH + TRACK_FX_WIDTH;
        song_grid->y = DEFAULT_RIFF_HEIGHT + 82;
        song_grid->w = 406 - (TRACK_VIDEO_WIDTH + TRACK_NUMBER_WIDTH + TRACK_FX_WIDTH);
        song_grid->h = 306 - DEFAULT_RIFF_HEIGHT;
    } else {
        video_mute_grid->x = 212;
        video_mute_grid->y = 82;
        video_mute_grid->w = DEFAULT_RIFF_HEIGHT;
        video_mute_grid->h = TRACK_VIDEO_WIDTH;

        video_grid->x = DEFAULT_RIFF_HEIGHT + 212;
        video_grid->y = 82;
        video_grid->w = 406 - DEFAULT_RIFF_HEIGHT;
        video_grid->h = TRACK_VIDEO_WIDTH;

        number_mute_grid->x = 212;
        number_mute_grid->y = TRACK_VIDEO_WIDTH + 82;
        number_mute_grid->w = DEFAULT_RIFF_HEIGHT;
        number_mute_grid->h = DEFAULT_RIFF_HEIGHT;

        number_grid->x = DEFAULT_RIFF_HEIGHT + 212;
        number_grid->y = TRACK_VIDEO_WIDTH + 82;
        number_grid->w = 406 - DEFAULT_RIFF_HEIGHT;
        number_grid->h = DEFAULT_RIFF_HEIGHT;

        fx_mute_grid->x = 212;
        fx_mute_grid->y = TRACK_VIDEO_WIDTH + 82 + DEFAULT_RIFF_HEIGHT;
        fx_mute_grid->w = DEFAULT_RIFF_HEIGHT;
        fx_mute_grid->h = TRACK_FX_WIDTH;

        fx_grid->x = DEFAULT_RIFF_HEIGHT + 212;
        fx_grid->y = TRACK_VIDEO_WIDTH + 82 + DEFAULT_RIFF_HEIGHT;
        fx_grid->w = 406 - DEFAULT_RIFF_HEIGHT;
        fx_grid->h = TRACK_FX_WIDTH;

        song_mute_grid->x = 212;
        song_mute_grid->y = TRACK_VIDEO_WIDTH + 82 + DEFAULT_RIFF_HEIGHT + TRACK_FX_WIDTH;
        song_mute_grid->w = DEFAULT_RIFF_HEIGHT;
        song_mute_grid->h = 306 - (TRACK_VIDEO_WIDTH + DEFAULT_RIFF_HEIGHT + TRACK_FX_WIDTH);

        song_grid->x = DEFAULT_RIFF_HEIGHT + 212;
        song_grid->y = TRACK_VIDEO_WIDTH + 82 + DEFAULT_RIFF_HEIGHT + TRACK_FX_WIDTH;
        song_grid->w = 406 - DEFAULT_RIFF_HEIGHT;
        song_grid->h = 306 - (TRACK_VIDEO_WIDTH + DEFAULT_RIFF_HEIGHT + TRACK_FX_WIDTH);
    }
}

/*
================
resize_grid

Gives all rows, columns and sprites of a grid the same size
================
*/
void resize_grid(GRID *grid, int default_cell_width, int default_cell_height)
{
    int i;
    int x;
    int y;
    int xpos;
    int ypos;

    for (i = 0; i < grid->nr_rows; i++) {
        grid->rows[i].w = default_cell_width;
        grid->rows[i].h = default_cell_height;
        grid->rows[i].spacing = 2;
    }

    for (i = 0; i < grid->nr_columns; i++) {
        grid->columns[i].w = default_cell_width;
        grid->columns[i].h = default_cell_height;
        grid->columns[i].spacing = 2;
    }

    i = 0;
    xpos = grid->x;
    for (x = 0; x < grid->max_visible_cols; x++) {
        ypos = grid->y;
        for (y = 0; y < grid->max_visible_rows; y++, i++) {
            grid->sprite->sprite_set->sprite_list[i].xyz1.x = (xpos << 4) + 27648;
            grid->sprite->sprite_set->sprite_list[i].xyz1.y = (ypos << 4) + 28672;
            grid->sprite->sprite_set->sprite_list[i].xyz2.x = ((xpos + default_cell_width) << 4) + 27648;
            grid->sprite->sprite_set->sprite_list[i].xyz2.y = ((ypos + default_cell_height) << 4) + 28672;
            ypos += default_cell_height + 2;
        }
        xpos += default_cell_width + 2;
    }

    grid->changed = 1;
    check_grid_bounds(grid);
}

/*
================
riff_grids_resize
================
*/
void riff_grids_resize(void)
{
    if (current_mode != 19) {
        if (work_riff) {
            create_fast_index();
        }
    }
    if (riff_grid) {
        resize_grid(riff_grid, DEFAULT_NOTE_WIDTH, DEFAULT_NOTE_HEIGHT);
    }
    if (bar_count_grid) {
        resize_grid(bar_count_grid, 14, (DEFAULT_NOTE_HEIGHT + 2) * PS_get_notes_per_bar()
                * (32 / get_riff_zoom_multiplier(riff_edit_zoom)) - 2);
    }

    if (octave_count_grid) {
        resize_grid(octave_count_grid, (DEFAULT_NOTE_WIDTH + 2) * 12 - 2, 12);
    }

    if (keyboard_grid) {
        resize_grid(keyboard_grid, DEFAULT_NOTE_WIDTH, 38);
    }
}

/*
================
track_grids_resize
================
*/
void track_grids_resize(void)
{
    int nNumberWidth = options.track_scroll_v_h ? DEFAULT_RIFF_WIDTH - DEFAULT_RIFF_SPACING
            : TRACK_NUMBER_WIDTH - DEFAULT_RIFF_SPACING;

    TRACK_VIDEO_WIDTH = options.video_mode ? (DEFAULT_RIFF_WIDTH + DEFAULT_RIFF_SPACING) * 5 : 0;
    TRACK_NUMBER_WIDTH = 42;

    TRACK_FX_WIDTH = (DEFAULT_RIFF_WIDTH + DEFAULT_RIFF_SPACING) * 2;

    resize_grid(video_mute_grid, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT);
    resize_grid(video_grid, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT);

    resize_grid(number_mute_grid, nNumberWidth, DEFAULT_RIFF_HEIGHT);
    resize_grid(number_grid, nNumberWidth, DEFAULT_RIFF_HEIGHT);

    resize_grid(fx_mute_grid, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT);
    resize_grid(fx_grid, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT);

    resize_grid(song_mute_grid, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT);
    resize_grid(song_grid, DEFAULT_RIFF_WIDTH, DEFAULT_RIFF_HEIGHT);
}

/*
================
adjust_riff_grids
================
*/
void adjust_riff_grids(void)
{
    riff_grids_setpos();
    riff_grids_resize();
}

/*
================
adjust_track_grids
================
*/
void adjust_track_grids(void)
{
    track_grids_setpos();
    track_grids_resize();
}

/*
================
adjustgrids
================
*/
void adjustgrids(void)
{
    adjust_riff_grids();
    adjust_track_grids();
}

/*
================
scaler_loop

One frame: the editor goes on underneath and follows the slider. Cancel goes back to it
================
*/
int scaler_loop(void)
{
    int jj;

    if (*controller1.OFFcancel_btn) {
        *controller1.OFFcancel_btn = 0;
        if (dotrackedit) {
            modecontrol_change_mode(1);
        } else {
            modecontrol_change_mode(2);
        }
        callback_exit();
        return 1;
    }

    if (dotrackedit) {
        jj = get_slider_value(scaler_slider) + g_nBase;
        if (jj != DEFAULT_RIFF_WIDTH) {
            DEFAULT_RIFF_WIDTH = jj;
            DEFAULT_RIFF_HEIGHT = jj;

            track_grids_resize();
            track_grids_setpos();
        }
    } else {
        jj = get_slider_value(scaler_slider) + g_nBase;
        if (jj != DEFAULT_NOTE_WIDTH) {
            DEFAULT_NOTE_WIDTH = jj;
            DEFAULT_NOTE_HEIGHT = jj;

            riff_grids_resize();
            riff_grids_setpos();
        }
    }

    if (dotrackedit) {
        trackedit_loop();
    } else {
        riffedit_loop();
    }
    return 1;
}

/*
================
scaler_close
================
*/
int scaler_close(void)
{
    destroy_slider(&scaler_slider);
    return 1;
}

/*
================
scaler_can_close
================
*/
int scaler_can_close(void)
{
    return 1;
}

/*
================
scaler_xyzaoffset
================
*/
int scaler_xyzaoffset(int x, int y, int z, unsigned char alpha)
{
    set_slider_pos(scaler_slider, x + 234, y + 194, x + 234, y + 269);
    return 0;
}

/*
================
scaler_init

Opens the slider over the editor that is active
================
*/
void scaler_init(BUTTON *btn)
{
    int defaultvalue;

    if (!modecontrol_change_mode(7)) {
        return;
    }
    if (current_mode == 1) {
        g_nBase = 3;
        dotrackedit = 1;
        defaultvalue = DEFAULT_RIFF_WIDTH;
    } else {
        g_nBase = 6;
        dotrackedit = 0;
        defaultvalue = DEFAULT_NOTE_WIDTH;
    }

    scaler_slider = create_slider(234, 194, 234, 269, 1700, 1, 1, 24 - g_nBase, defaultvalue - g_nBase, NULL,
            ICON_RIFFSCALEARROW_UP, TOOL_TIP_0475, ICON_RIFFSCALEARROW_DOWN, TOOL_TIP_0477, ICON_RIFFSCALE_BLOB,
            TOOL_TIP_0476, 1);
}
