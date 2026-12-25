// djsound.c -- the sound of the DJ mixer: six decks play parts of one song, each a range of its tracks

#include "common.h"

DECK_INFO deck_info[6];
SONG_INFO song_info[64];
int nr_song_info = 0;

/*
================
dj_set_song_info
================
*/
void dj_set_song_info(int song_nr, int start_track, int end_track, char *song_name)
{
    song_info[song_nr].start_track = start_track;
    song_info[song_nr].end_track = end_track;
    strncpy(song_info[song_nr].name, song_name, 32);
}

/*
================
dj_initialise_sound

Loads the song with all the mixer's tunes and starts it with every track silent
================
*/
void dj_initialise_sound(char *song_name)
{
    int i;

    memcardtext_load_wait();
    create_progress_bar(memcardtext);
    wipe_entire_song();
    load_song_from_device(3, song_name, 0, 1);
    destroy_progress_bar();

    PS_set_loop(1);

    for (i = 0; i < 64; i++) {
        song_data.track_header[i].track_mute = 255;
        song_data.track_header[i].mute = 0;
        song_data.track_header[i].effect_levels[0] = 0;
        song_data.track_header[i].effect_levels[1] = 0;
        song_data.track_header[i].effect_levels[2] = 0x7FFF;
        song_data.track_header[i].use_track_effect = -1;
        song_data.track_header[i].use_dj_volume = 1;
    }

    initialise_dj_mixer_fx();
    set_channel_process_fn(process_channels_dj_mixer);
    set_fx_chain_process_fn(process_fx_chain_dj_mixer);

    PS_start_song(0);

    for (i = 0; i < 6; i++) {
        deck_info[i].song_nr = -1;
        deck_info[i].mute_on = 0;
    }
}

/*
================
dj_close_sound

Goes back to the mixer of the song editor
================
*/
void dj_close_sound(void)
{
    int i;

    stop_all_channels();
    PS_stop_song();
    PS_set_loop(0);

    for (i = 0; i < 64; i++) {
        song_data.track_header[i].track_mute = 0;
        song_data.track_header[i].mute = 0;
        song_data.track_header[i].effect_levels[0] = 0;
        song_data.track_header[i].effect_levels[1] = 0;
        song_data.track_header[i].effect_levels[2] = 0;
        song_data.track_header[i].current_layer_nr = 0;
        song_data.track_header[i].use_track_effect = 0;
        song_data.track_header[i].use_dj_volume = 0;
    }

    initialise_normal_mixer_fx();
    set_channel_process_fn(process_channels);
    set_fx_chain_process_fn(process_fx_chain);

    wipe_entire_song();
}

/*
================
dj_set_deck_song

Puts a tune on a deck, and lets the tracks of all decks sound. BUG: a deck without a tune has the number -1, which reads
in front of song_info
================
*/
void dj_set_deck_song(int deck_nr, int song_nr)
{
    int i;
    int u;
    int start_track;    // our name
    int end_track;

    deck_info[deck_nr].song_nr = song_nr;

    for (i = 0; i < 64; i++) {
        song_data.track_header[i].track_mute = 255;
    }

    for (u = 0; u < 6; u++) {
        start_track = song_info[deck_info[u].song_nr].start_track;
        end_track = song_info[deck_info[u].song_nr].end_track;
        for (i = start_track; i < end_track; i++) {
            song_data.track_header[i].track_mute = 0;
        }
    }
}

/*
================
dj_set_deck_mute
================
*/
void dj_set_deck_mute(int deck_nr, int mute)
{
    int i;
    int u;
    int start_track;    // our name
    int end_track;

    deck_info[deck_nr].mute_on = mute;

    for (i = 0; i < 64; i++) {
        song_data.track_header[i].track_mute = 255;
    }

    for (u = 0; u < 6; u++) {
        if (deck_info[u].mute_on == 0) {
            start_track = song_info[deck_info[u].song_nr].start_track;
            end_track = song_info[deck_info[u].song_nr].end_track;
            for (i = start_track; i < end_track; i++) {
                song_data.track_header[i].track_mute = 0;
            }
        }
    }
}

/*
================
dj_get_nr_song_names
================
*/
int dj_get_nr_song_names(void)
{
    return nr_song_info;
}

/*
================
dj_set_nr_song_names
================
*/
void dj_set_nr_song_names(int nr_songs)
{
    nr_song_info = nr_songs;
}

/*
================
dj_get_song_name
================
*/
char *dj_get_song_name(int song_nr)
{
    return song_info[song_nr].name;
}

/*
================
dj_set_deck_levels

Does nothing in the release
================
*/
void dj_set_deck_levels(int deck_nr, int vol_level, int lopass_level, int chorus_level)
{
}

/*
================
dj_set_deck_level

Sets the volume (1) or one of the two effects (2, 3) of a deck, and works out the levels of all tracks again
================
*/
void dj_set_deck_level(int level_nr, int deck_nr, int level)
{
    int i;

    switch (level_nr) {
    case 1: {
            int start_track;
            int end_track;

            deck_info[deck_nr].volume = level;
            if (deck_info[deck_nr].song_nr != -1) {
                for (i = 0; i < 6; i++) {
                    int u;

                    start_track = song_info[deck_info[i].song_nr].start_track;
                    end_track = song_info[deck_info[i].song_nr].end_track;

                    for (u = start_track; u <= end_track; u++) {
                        if (deck_info[i].volume == -1) {
                            song_data.track_header[u].effect_levels[0] = 0;
                            song_data.track_header[u].effect_levels[1] = 0;
                            song_data.track_header[u].effect_levels[2] = 0;
                        }
                        song_data.track_header[u].effect_levels[2] = 0;
                    }
                }
                for (i = 0; i < 6; i++) {
                    int u;

                    start_track = song_info[deck_info[i].song_nr].start_track;
                    end_track = song_info[deck_info[i].song_nr].end_track;

                    for (u = start_track; u <= end_track; u++) {
                        int max = 0x7FFF;    // our name
                        int d = deck_info[i].volume - (deck_info[i].effect_2 + deck_info[i].effect_1
                                < deck_info[i].volume ? deck_info[i].effect_2 + deck_info[i].effect_1
                                : deck_info[i].volume);
                        int c = (deck_info[i].effect_2 - (deck_info[i].effect_1 < deck_info[i].effect_2    // our name
                                ? deck_info[i].effect_1 : deck_info[i].effect_2)) * deck_info[i].volume / max;
                        int l = deck_info[i].effect_1 * deck_info[i].volume / max;    // our name

                        song_data.track_header[u].effect_levels[0] += l;
                        song_data.track_header[u].effect_levels[0] = song_data.track_header[u].effect_levels[0] > max
                                ? max : song_data.track_header[u].effect_levels[0];
                        song_data.track_header[u].effect_levels[1] += c;
                        song_data.track_header[u].effect_levels[1] = song_data.track_header[u].effect_levels[1] > max
                                ? max : song_data.track_header[u].effect_levels[1];
                        song_data.track_header[u].effect_levels[2] += d;
                        song_data.track_header[u].effect_levels[2] = song_data.track_header[u].effect_levels[2] > max
                                ? max : song_data.track_header[u].effect_levels[2];
                    }
                }
            } else {
                scePrintf("ERROR : there is no song selected in this deck (DECK NR [%d])\n", deck_nr);
                for (i = 0; i < 0x20000000; i++) {
                }
            }
            break;
        }
    case 2: {
            int start_track;
            int end_track;

            deck_info[deck_nr].effect_1 = level;
            if (deck_info[deck_nr].song_nr != -1) {
                for (i = 0; i < 6; i++) {
                    int u;

                    start_track = song_info[deck_info[i].song_nr].start_track;
                    end_track = song_info[deck_info[i].song_nr].end_track;

                    for (u = start_track; u <= end_track; u++) {
                        song_data.track_header[u].effect_levels[0] = 0;
                    }
                }
                for (i = 0; i < 6; i++) {
                    int u;

                    start_track = song_info[deck_info[i].song_nr].start_track;
                    end_track = song_info[deck_info[i].song_nr].end_track;

                    for (u = start_track; u <= end_track; u++) {
                        int max = 0x7FFF;    // our name
                        int d = deck_info[i].volume - (deck_info[i].effect_2 + deck_info[i].effect_1
                                < deck_info[i].volume ? deck_info[i].effect_2 + deck_info[i].effect_1
                                : deck_info[i].volume);
                        int c = (deck_info[i].effect_2 - (deck_info[i].effect_1 < deck_info[i].effect_2    // our name
                                ? deck_info[i].effect_1 : deck_info[i].effect_2)) * deck_info[i].volume / max;
                        int l = deck_info[i].effect_1 * deck_info[i].volume / max;    // our name

                        song_data.track_header[u].effect_levels[0] += l;
                        song_data.track_header[u].effect_levels[0] = song_data.track_header[u].effect_levels[0] > max
                                ? max : song_data.track_header[u].effect_levels[0];
                        song_data.track_header[u].effect_levels[1] += c;
                        song_data.track_header[u].effect_levels[1] = song_data.track_header[u].effect_levels[1] > max
                                ? max : song_data.track_header[u].effect_levels[1];
                        song_data.track_header[u].effect_levels[2] += d;
                        song_data.track_header[u].effect_levels[2] = song_data.track_header[u].effect_levels[2] > max
                                ? max : song_data.track_header[u].effect_levels[2];
                    }
                }
            } else {
                scePrintf("ERROR : there is no song selected in this deck (DECK NR [%d])\n", deck_nr);
                for (i = 0; i < 0x20000000; i++) {
                }
            }
            break;
        }
    case 3: {
            int start_track;
            int end_track;

            deck_info[deck_nr].effect_2 = level;
            if (deck_info[deck_nr].song_nr != -1) {
                for (i = 0; i < 6; i++) {
                    int u;

                    start_track = song_info[deck_info[i].song_nr].start_track;
                    end_track = song_info[deck_info[i].song_nr].end_track;

                    for (u = start_track; u <= end_track; u++) {
                        song_data.track_header[u].effect_levels[1] = 0;
                    }
                }
                for (i = 0; i < 6; i++) {
                    int u;

                    start_track = song_info[deck_info[i].song_nr].start_track;
                    end_track = song_info[deck_info[i].song_nr].end_track;

                    for (u = start_track; u <= end_track; u++) {
                        int max = 0x7FFF;    // our name
                        int d = deck_info[i].volume - (deck_info[i].effect_2 + deck_info[i].effect_1
                                < deck_info[i].volume ? deck_info[i].effect_2 + deck_info[i].effect_1
                                : deck_info[i].volume);
                        int c = (deck_info[i].effect_2 - (deck_info[i].effect_1 < deck_info[i].effect_2    // our name
                                ? deck_info[i].effect_1 : deck_info[i].effect_2)) * deck_info[i].volume / max;
                        int l = deck_info[i].effect_1 * deck_info[i].volume / max;    // our name

                        song_data.track_header[u].effect_levels[0] += l;
                        song_data.track_header[u].effect_levels[0] = song_data.track_header[u].effect_levels[0] > max
                                ? max : song_data.track_header[u].effect_levels[0];
                        song_data.track_header[u].effect_levels[1] += c;
                        song_data.track_header[u].effect_levels[1] = song_data.track_header[u].effect_levels[1] > max
                                ? max : song_data.track_header[u].effect_levels[1];
                        song_data.track_header[u].effect_levels[2] += d;
                        song_data.track_header[u].effect_levels[2] = song_data.track_header[u].effect_levels[2] > max
                                ? max : song_data.track_header[u].effect_levels[2];
                    }
                }
            } else {
                scePrintf("ERROR : there is no song selected in this deck (DECK NR [%d])\n", deck_nr);
                for (i = 0; i < 0x20000000; i++) {
                }
            }
            break;
        }
    }
}
