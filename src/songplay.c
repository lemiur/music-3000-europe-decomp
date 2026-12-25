// songplay.c -- plays the song and the video in the editors, and the video on the full screen (mode 9)

#include "common.h"

int change = 0;
int playing_song = 0;
int frame_cunt = 0;

/*
================
init_song_play

Plays the song from a position: the playline runs through the grids, which don't snap to rows meanwhile
================
*/
void init_song_play(int pos)
{
    frame_cunt = 0;
    set_gamemode(song_play_loop);

    playing_song = 1;

    song_grid->playline.max_sub_position = PS_notes_per_beat * PS_beats_per_bar * 32;
    song_grid->playline.on = 1;
    song_grid->playline.r = g_pCurIconCol->r;
    song_grid->playline.g = g_pCurIconCol->g;
    song_grid->playline.b = g_pCurIconCol->b;
    song_grid->playline.a = 64;
    song_grid->changed = 1;
    song_grid->snap_y_on = 0;

    fx_grid->snap_y_on = 0;
    number_grid->snap_y_on = 0;
    video_grid->snap_y_on = 0;

    update_grid_playlines();

    init_video_play(-1);
    init_video_play(pos);

    PS_start_song(pos);
}

/*
================
stop_song_play

Stops it, on request the sound as well
================
*/
void stop_song_play(int stop_sound_driver)
{
    change = 0;
    playing_song = 0;

    song_grid->playline.on = 0;
    song_grid->changed = 1;
    song_grid->snap_y_on = 1;

    fx_grid->snap_y_on = 1;
    number_grid->snap_y_on = 1;
    video_grid->snap_y_on = 1;

    update_grid_playlines();

    if (stop_sound_driver) {
        stop_all_channels();
        PS_stop_song();
    }
}

/*
================
song_play_loop

Start stops the song, or plays it from the beginning
================
*/
void song_play_loop(void)
{
    if (controller1.OFFStart) {
        if (playing_song) {
            stop_song_play(1);
        } else if (playing_song == 0) {
            init_song_play(0);
        }
    }
}

char video_update = 0;

/*
================
Go_full_screen

Changes to the full screen
================
*/
void Go_full_screen(void)
{
    if (!modecontrol_change_mode(9)) {
        return;
    }
    remove_pointer();
    video_update = 1;
    g_bShowFSIcon = 1;
}

/*
================
fullscr_mode_init
================
*/
int fullscr_mode_init(void)
{
    return 1;
}

/*
================
fullscr_mode_loop

One frame of the full screen: draws the video. Cancel leaves it, start stops or plays the song
================
*/
int fullscr_mode_loop(void)
{
    if (video_update == 1 && playing_song) {
        VS_Play_Routine(PS_song_position, 0, 0, 640, 480, 0, -1, 0, 0, 0, 0, 0, 0);
    }
    if (*controller1.OFFcancel_btn) {
        modecontrol_change_mode(1);
    }
    if (controller1.OFFStart) {
        if (playing_song) {
            stop_song_play(1);
        } else if (playing_song == 0) {
            int cell_height;
            int row;
            int start_pos;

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
    if (playing_song && PS_get_song_mode() != 2) {
        song_grid->playline.on = 0;
        stop_song_play(0);
        song_grid->changed = 1;
        song_grid->snap_y_on = 1;
    }

    return 1;
}

/*
================
fullscr_mode_close
================
*/
int fullscr_mode_close(void)
{
    reenstate_pointer();
    g_bShowFSIcon = 0;
    return 1;
}

/*
================
fullscr_mode_can_close
================
*/
int fullscr_mode_can_close(void)
{
    video_update = 0;

    return 1;
}
