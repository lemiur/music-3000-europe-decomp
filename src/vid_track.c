// vid_track.c -- the video part of a song: five tracks with video riffs, and saving and loading them A video riff has
// one of three types: 0 is a piece of a film, 1 an effect, 2 a text. Tracks 0 to 3 take films and texts, track 4 takes
// effects. An entry of a track is the riff's number and its place in the riff: 0x8000 the first bar, 0x4000 in the
// middle, 0xC000 the last, 0 a riff of one bar.

#include "common.h"

char curr_id[4] = { 'V', 'I', 'D', '1' };
int video_paste_riff = 0;
int VR_colours = 0;
VIDEO_DATA video_data;
VIDEO_RIFF *vid_riff_ptr[1024];
MOVIE_LOAD movie_loader[1000];
int new_riff_nrs[1000];
int new_movie_nrs[1000];
int orig_riffs[1024];

/*
================
save_video_to_mem

Writes the riffs, then where they stand in the tracks, to a new block of memory. With get_size_only it only counts the
bytes. The films themselves aren't saved, only their file names
================
*/
char *save_video_to_mem(int *size, int get_size_only)
{
    VID_SAVE_HEADER save_header;
    VID_SAVE_DATA vid_riff_save;
    SAVE_VID_TRACK save_track;
    VIDTEXT_SAVE_DATA text_save;
    EFFECT_SAVE_DATA vidfx_save;
    int i;
    int y;
    int save_size = 0;
    int save_pos = 0;
    char *buffer;

    strcpy(save_header.id, curr_id);    // BUG: curr_id has no 0 at its end; the global behind it happens to be 0
    save_header.nr_video_riffs = 0;
    save_header.nr_effects_riffs = 0;
    save_header.nr_text_riffs = 0;
    save_header.nr_pastes = 0;
    save_size += 16;

    for (i = 0; i < 1023; i++) {
        if (vid_riff_ptr[i]) {
            if (vid_riff_ptr[i]->type == 0) {
                save_header.nr_video_riffs++;
                save_size += 204;
            } else if (vid_riff_ptr[i]->type == 1) {
                save_header.nr_effects_riffs++;
                save_size += 2688;
            } else if (vid_riff_ptr[i]->type == 2) {
                save_header.nr_text_riffs++;
                save_size += 232;
            }
        }
    }
    if (save_header.nr_effects_riffs + save_header.nr_video_riffs + save_header.nr_text_riffs == 0) {
        *size = 0;
        return NULL;
    }

    for (i = 0; i < 5; i++) {
        for (y = 0; y < 999; y++) {
            if (video_data.Video_tracks[i].video_riff[y]) {
                y += vid_riff_ptr[video_data.Video_tracks[i].video_riff[y] & ~0xC000]->length - 1;
                save_size += 12;
                save_header.nr_pastes++;
            }
        }
    }

    if (get_size_only) {
        *size = save_size;
        return NULL;
    }

    buffer = memalign(64, save_size);
    if (!buffer) {
        *size = save_size;
        return NULL;
    }
    *size = save_size;

    memcpy(buffer, &save_header, sizeof(VID_SAVE_HEADER));
    save_pos += 16;

    for (i = 0; i < 1023; i++) {
        if (vid_riff_ptr[i]) {
            if (vid_riff_ptr[i]->type == 0) {
                vid_riff_save.track_id = vid_riff_ptr[i]->track_id;

                vid_riff_save.type = vid_riff_ptr[i]->type;
                vid_riff_save.colour_index = vid_riff_ptr[i]->colour_index;
                vid_riff_save.length = vid_riff_ptr[i]->length;
                strcpy(vid_riff_save.riff_name, vid_riff_ptr[i]->riff_name);
                strcpy(vid_riff_save.filename, vid_riff_ptr[i]->filename);

                vid_riff_save.orig_start_frame = vid_riff_ptr[i]->orig_start_frame;
                vid_riff_save.alpha_mapped = vid_riff_ptr[i]->alpha_mapped;
                vid_riff_save.start_frame = vid_riff_ptr[i]->start_frame;
                vid_riff_save.finish_frame = vid_riff_ptr[i]->finish_frame;
                vid_riff_save.frame_kick = vid_riff_ptr[i]->frame_kick;
                vid_riff_save.play_style = vid_riff_ptr[i]->play_style;
                vid_riff_save.curr_play_method = vid_riff_ptr[i]->curr_play_method;
                vid_riff_save.nr_frames = vid_riff_ptr[i]->nr_frames;
                vid_riff_save.cur_frame = (int) vid_riff_ptr[i]->cur_frame;
                vid_riff_save.play_kick = vid_riff_ptr[i]->play_kick;
                vid_riff_save.play_mode = vid_riff_ptr[i]->play_mode;

                memcpy(buffer + save_pos, &vid_riff_save, sizeof(VID_SAVE_DATA));
                save_pos += 204;
            } else if (vid_riff_ptr[i]->type == 1) {
                vidfx_save.track_id = vid_riff_ptr[i]->track_id;

                vidfx_save.type = vid_riff_ptr[i]->type;
                vidfx_save.colour_index = vid_riff_ptr[i]->colour_index;
                vidfx_save.length = vid_riff_ptr[i]->length;
                strcpy(vidfx_save.riff_name, vid_riff_ptr[i]->riff_name);
                strcpy(vidfx_save.filename, vid_riff_ptr[i]->filename);

                memcpy(&vidfx_save.effects, effects_ptr[vid_riff_ptr[i]->effects_nr], sizeof(vidfx_save.effects));

                memcpy(buffer + save_pos, &vidfx_save, sizeof(EFFECT_SAVE_DATA));
                save_pos += 2688;
            } else if (vid_riff_ptr[i]->type == 2) {
                text_save.track_id = vid_riff_ptr[i]->track_id;
                text_save.type = vid_riff_ptr[i]->type;
                text_save.colour_index = vid_riff_ptr[i]->colour_index;
                text_save.length = vid_riff_ptr[i]->length;
                strcpy(text_save.riff_name, vid_riff_ptr[i]->riff_name);
                strcpy(text_save.filename, vid_riff_ptr[i]->filename);

                strcpy(text_save.textline1, vid_text_ptr[vid_riff_ptr[i]->video_text]->textline1);
                strcpy(text_save.textline2, vid_text_ptr[vid_riff_ptr[i]->video_text]->textline2);
                text_save.height = vid_text_ptr[vid_riff_ptr[i]->video_text]->height;

                memcpy(buffer + save_pos, &text_save, sizeof(VIDTEXT_SAVE_DATA));
                save_pos += 232;
            }
        }
    }
    for (i = 0; i < 5; i++) {
        for (y = 0; y < 999; y++) {
            if (video_data.Video_tracks[i].video_riff[y]) {
                save_track.offset = y;
                save_track.track = i;
                save_track.track_id = vid_riff_ptr[video_data.Video_tracks[i].video_riff[y] & ~0xC000]->track_id;

                y += vid_riff_ptr[video_data.Video_tracks[i].video_riff[y] & ~0xC000]->length - 1;

                memcpy(buffer + save_pos, &save_track, sizeof(SAVE_VID_TRACK));
                save_pos += 12;
            }
        }
    }

    return buffer;
}

int riff_count = 0;

int movie_count = 0;

/*
================
Clean_up_failed_load

Takes back everything that a failed load has added
================
*/
void Clean_up_failed_load(void)
{
    int i;
    int row;
    int column;
    int riff_nr;

    for (i = 0; i < riff_count; i++) {
        if (vid_riff_ptr[new_riff_nrs[i]]) {
            for (column = 0; column < 5; column++) {
                for (row = 0; row < 999; row++) {
                    riff_nr = video_data.Video_tracks[column].video_riff[row] & ~0xC000;
                    if (riff_nr == new_riff_nrs[i]) {
                        delete_video_riff_from_track(row, column);
                    }
                }
            }

            if (vid_riff_ptr[new_riff_nrs[i]]->type == 1) {
                vfx_proc_index_free(vid_riff_ptr[new_riff_nrs[i]]->effects_nr);
            }

            if (vid_riff_ptr[new_riff_nrs[i]]->type == 2) {
                VT_Delete_text(vid_riff_ptr[new_riff_nrs[i]]->video_text);
            }

            remove_data_from_palette(Video_riff_palette, (void *) new_riff_nrs[i]);
            delete_video_riff(new_riff_nrs[i], 0);
            vid_riff_ptr[new_riff_nrs[i]] = NULL;
        }
    }

    for (i = 0; i < movie_count; i++) {
        remove_data_from_palette(video_palette, (void *) new_movie_nrs[i]);
        delete_video(new_movie_nrs[i], 0);
        movies[new_movie_nrs[i]] = NULL;
    }
    vid_riff_ptr[edit_riff]->nr_frames = 0;
    vid_riff_ptr[edit_riff]->start_frame = 0;
    vid_riff_ptr[edit_riff]->finish_frame = 0;
    vid_riff_ptr[edit_riff]->video_index = -1;
}

/*
================
load_video_from_mem

Loads the video part of a song. pos is the bar where it begins, if it is added to the present one. Each film is loaded
once, and only the part that its riffs show. Returns 0, -1 if the memory is too small, -2 without data
================
*/
int load_video_from_mem(int size, char *data, int pos)
{
    VID_SAVE_HEADER save_header;
    VID_SAVE_DATA vid_riff_save;
    SAVE_VID_TRACK save_track;
    VIDTEXT_SAVE_DATA text_save;
    EFFECT_SAVE_DATA vidfx_save;
    VID_LOAD_SORT vid_loader;
    int i;
    int y;
    int new_riff_nr;
    int riff_nr;
    int save_pos;
    int movie_load_nr;
    int movie_load_count;
    char *namepos;
    int loop_to;

    new_riff_nr = 0;
    save_pos = 0;
    movie_load_nr = 0;

    if (!data) {
        return -2;
    }

    for (i = 0; i < 1000; i++) {
        new_riff_nrs[i] = 0;
        new_movie_nrs[i] = 0;
    }

    for (i = 0; i < 1024; i++) {
        orig_riffs[i] = 0;
    }

    if (pos > 0) {
        for (i = 0; i < 1023; i++) {
            if (vid_riff_ptr[i]) {
                orig_riffs[i] = i;
            }
        }
    }

    riff_count = 0;
    movie_count = 0;
    for (i = 0; i < 1000; i++) {
        memset(movie_loader[i].filename, 0, sizeof(movie_loader[i].filename));
        movie_loader[i].lowest_start = 0x7FFF;
        movie_loader[i].highest_end = 0;
        movie_loader[i].index = 0;
    }

    memcpy(&save_header, data, sizeof(save_header));
    save_pos += 16;

    update_progress_bar_range(0.0f, save_header.nr_text_riffs + save_header.nr_video_riffs
            + save_header.nr_effects_riffs + save_header.nr_pastes);
    update_progress_bar_value(0.0f);
    movie_load_count = 0;

    while ((unsigned int) (save_header.nr_video_riffs * 204 + 16 + save_header.nr_text_riffs * 232
            + save_header.nr_effects_riffs * 2688) > save_pos) {
        memcpy(&vid_loader, data + save_pos, sizeof(vid_loader));
        if (vid_loader.type == 0) {
            riff_nr = New_video_Riff(0);
            memcpy(&vid_riff_save, data + save_pos, sizeof(vid_riff_save));

            vid_riff_ptr[riff_nr]->track_id = vid_riff_save.track_id;
            vid_riff_ptr[riff_nr]->type = vid_riff_save.type;
            vid_riff_ptr[riff_nr]->colour_index = vid_riff_save.colour_index;
            vid_riff_ptr[riff_nr]->length = vid_riff_save.length;

            vid_riff_ptr[riff_nr]->orig_start_frame = vid_riff_save.orig_start_frame;

            strcpy(vid_riff_ptr[riff_nr]->riff_name, vid_riff_save.riff_name);
            strcpy(vid_riff_ptr[riff_nr]->filename, vid_riff_save.filename);

            vid_riff_ptr[riff_nr]->alpha_mapped = vid_riff_save.alpha_mapped;
            vid_riff_ptr[riff_nr]->start_frame = vid_riff_save.start_frame;
            vid_riff_ptr[riff_nr]->finish_frame = vid_riff_save.finish_frame;
            vid_riff_ptr[riff_nr]->frame_kick = vid_riff_save.frame_kick;
            vid_riff_ptr[riff_nr]->play_style = vid_riff_save.play_style;
            vid_riff_ptr[riff_nr]->curr_play_method = vid_riff_save.curr_play_method;
            vid_riff_ptr[riff_nr]->nr_frames = vid_riff_save.nr_frames;
            vid_riff_ptr[riff_nr]->cur_frame = vid_riff_save.cur_frame;
            vid_riff_ptr[riff_nr]->play_kick = vid_riff_save.play_kick;
            vid_riff_ptr[riff_nr]->play_mode = vid_riff_save.play_mode;

            vid_riff_ptr[riff_nr]->palette_id = add_item_to_palette(Video_riff_palette,
                    vid_riff_ptr[riff_nr]->riff_name, (void *) riff_nr);

            for (i = 0; i < 1000; i++) {
                if (!strcmp(vid_riff_ptr[riff_nr]->filename, movie_loader[i].filename)) {
                    movie_loader[i].highest_end = MAX(vid_riff_ptr[riff_nr]->finish_frame, movie_loader[i].highest_end);
                    movie_loader[i].lowest_start = MIN(vid_riff_ptr[riff_nr]->orig_start_frame,
                            movie_loader[i].lowest_start);
                    break;
                } else if (movie_loader[i].filename[0] == '\0') {
                    strcpy(movie_loader[i].filename, vid_riff_ptr[riff_nr]->filename);
                    movie_loader[i].highest_end = MAX(vid_riff_ptr[riff_nr]->finish_frame, movie_loader[i].highest_end);
                    movie_loader[i].lowest_start = MIN(vid_riff_ptr[riff_nr]->orig_start_frame,
                            movie_loader[i].lowest_start);
                    movie_load_nr++;
                    break;
                }
            }
            save_pos += 204;

            movie_load_count++;
            update_progress_bar_value(movie_load_count);
        } else if (vid_loader.type == 1) {
            memcpy(&vidfx_save, data + save_pos, sizeof(vidfx_save));

            riff_nr = New_video_Riff(1);

            vid_riff_ptr[riff_nr]->effects_nr = vfx_new_proc_effect();
            vid_riff_ptr[riff_nr]->track_id = vidfx_save.track_id;
            vid_riff_ptr[riff_nr]->type = vidfx_save.type;
            vid_riff_ptr[riff_nr]->colour_index = vidfx_save.colour_index;
            vid_riff_ptr[riff_nr]->length = vidfx_save.length;
            strcpy(vid_riff_ptr[riff_nr]->riff_name, vidfx_save.riff_name);
            strcpy(vid_riff_ptr[riff_nr]->filename, vidfx_save.filename);

            memcpy(effects_ptr[vid_riff_ptr[riff_nr]->effects_nr], &vidfx_save.effects,
                    sizeof(*effects_ptr[vid_riff_ptr[riff_nr]->effects_nr]));

            vid_riff_ptr[riff_nr]->palette_id = add_item_to_palette(Video_riff_palette,
                    vid_riff_ptr[riff_nr]->riff_name, (void *) riff_nr);

            save_pos += 2688;

            movie_load_count++;
            update_progress_bar_value(movie_load_count);
        } else if (vid_loader.type == 2) {
            memcpy(&text_save, data + save_pos, sizeof(text_save));
            riff_nr = New_video_Riff(2);

            New_Text_data(riff_nr);

            vid_riff_ptr[riff_nr]->track_id = text_save.track_id;
            vid_riff_ptr[riff_nr]->type = text_save.type;
            vid_riff_ptr[riff_nr]->colour_index = text_save.colour_index;
            vid_riff_ptr[riff_nr]->length = text_save.length;
            strcpy(vid_riff_ptr[riff_nr]->riff_name, text_save.riff_name);
            strcpy(vid_riff_ptr[riff_nr]->filename, text_save.filename);
            strcpy(vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->textline1, text_save.textline1);
            strcpy(vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->textline2, text_save.textline2);
            vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->height = text_save.height;

            vid_riff_ptr[riff_nr]->palette_id = add_item_to_palette(Video_riff_palette,
                    vid_riff_ptr[riff_nr]->riff_name, (void *) riff_nr);

            save_pos += 232;

            movie_load_count++;
            update_progress_bar_value(movie_load_count);
        } else {
            ASSERT(0);
        }
        new_riff_nrs[riff_count] = riff_nr;
        riff_count++;
    }

    for (i = 0; i < save_header.nr_pastes; i++) {
        memcpy(&save_track, data + save_pos, sizeof(save_track));
        save_pos += 12;

        movie_load_count++;
        update_progress_bar_value(movie_load_count);

        if (pos > 0) {
            loop_to = 1023;
        } else {
            loop_to = save_header.nr_text_riffs + save_header.nr_video_riffs + save_header.nr_effects_riffs + 1;
        }

        for (y = 1; y < loop_to; y++) {
            if (orig_riffs[y] != y || pos <= 0) {
                if (vid_riff_ptr[y]->track_id == save_track.track_id) {
                    new_riff_nr = y;
                    paste_video_riff_in_track(new_riff_nr, save_track.offset + pos, save_track.track);
                    break;
                }
            }
        }
    }

    memcard_pass++;

    update_progress_bar_range(0.0f, movie_load_nr);
    update_progress_bar_value(0.0f);
    movie_load_count = 0;

    video_paste_riff = 0;

    for (i = 0; i < 1000; i++) {
        if (movie_loader[i].filename[0] == '\0') {
            continue;
        }

        vid_riff_ptr[edit_riff]->video_index = New_Video_data(edit_riff);
        new_movie_nrs[movie_count] = vid_riff_ptr[edit_riff]->video_index;
        movie_count++;

        if (Load_Video_to_mem(vid_riff_ptr[edit_riff], &movies[vid_riff_ptr[edit_riff]->video_index]->video, 0,
                movie_loader[i].filename) == -1) {
            Clean_up_failed_load();
            return -1;
        }
        if (Load_Video_to_mem(vid_riff_ptr[edit_riff], &movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video, 1,
                movie_loader[i].filename) == -1) {
            Clean_up_failed_load();
            return -1;
        }

        namepos = strrchr(movie_loader[i].filename, '/');
        strcpy(vid_riff_ptr[edit_riff]->name, namepos + 1);
        add_item_to_palette(video_palette, vid_riff_ptr[edit_riff]->name,
                (void *) vid_riff_ptr[edit_riff]->video_index);

        for (y = 0; y < 1023; y++) {
            if (vid_riff_ptr[y]) {
                if (!strcmp(vid_riff_ptr[y]->filename, movie_loader[i].filename)) {
                    vid_riff_ptr[y]->video_index = vid_riff_ptr[edit_riff]->video_index;
                    vid_riff_ptr[y]->start_frame += movie_loader[i].lowest_start;
                    vid_riff_ptr[y]->finish_frame += movie_loader[i].lowest_start;
                    vid_riff_ptr[y]->nr_frames = vid_riff_ptr[edit_riff]->nr_frames;
                    riff_nr = y;
                }
            }
        }

        for (y = 0; y < 1023; y++) {
            if (vid_riff_ptr[y]) {
                vid_riff_ptr[y]->track_id = y;
            }
        }

        if (vid_riff_ptr[riff_nr]->orig_start_frame > vid_riff_ptr[riff_nr]->finish_frame) {
            vid_riff_ptr[riff_nr]->orig_start_frame = 0;
        }

        VS_trim_video(riff_nr, 0);

        movie_load_count++;
        update_progress_bar_value(movie_load_count);
    }

    vid_riff_ptr[edit_riff]->nr_frames = 0;
    vid_riff_ptr[edit_riff]->start_frame = 0;
    vid_riff_ptr[edit_riff]->finish_frame = 0;
    vid_riff_ptr[edit_riff]->video_index = -1;

    return 0;
}

/*
================
video_track_replace_riff
================
*/
void video_track_replace_riff(VID_TRACK *track, int old_riff_nr, int new_riff_nr)
{
    int i;

    for (i = 0; i < 999; i++) {
        if (track->video_riff[i] == old_riff_nr) {
            track->video_riff[i] = new_riff_nr;
        }
    }
}

/*
================
get_video_riff_category
================
*/
int get_video_riff_category(int riff_nr)
{
    return vid_riff_ptr[riff_nr]->type;
}

/*
================
get_video_riff_nr_bars
================
*/
int get_video_riff_nr_bars(int riff_nr)
{
    return vid_riff_ptr[riff_nr]->length;
}

/*
================
get_free_video_riff_nr
================
*/
int get_free_video_riff_nr(void)
{
    int i;

    for (i = 1; i < 2048; i++) {    // BUG: there are only 1024 video riffs
        if (!vid_riff_ptr[i]) {
            return i;
        }
    }
    return -1;
}

/*
================
delete_video
================
*/
void delete_video(int video_nr, int flag)
{
    if (movies[video_nr]->video.ezData) {
        NMF_free(movies[video_nr]->video.ezData);
    }
    if (movies[video_nr]->video.frame_offsets) {
        NMF_free(movies[video_nr]->video.frame_offsets);
    }
    if (movies[video_nr]->Alpha_video.ezData) {
        NMF_free(movies[video_nr]->Alpha_video.ezData);
    }
    if (movies[video_nr]->Alpha_video.frame_offsets) {
        NMF_free(movies[video_nr]->Alpha_video.frame_offsets);
    }
    NMF_free(movies[video_nr]);
    movies[video_nr] = NULL;
}

/*
================
delete_video_riff
================
*/
void delete_video_riff(int riff_nr, int flag)
{
    switch (vid_riff_ptr[riff_nr]->type) {
    case 0:
        if (vid_riff_ptr[riff_nr]) {
            NMF_free(vid_riff_ptr[riff_nr]);
            vid_riff_ptr[riff_nr] = NULL;
        }
        break;
    case 1:
        if (vid_riff_ptr[riff_nr]) {
            if (!vfx_proc_index_used(vid_riff_ptr[riff_nr]->effects_nr)) {
                vfx_proc_index_free(vid_riff_ptr[riff_nr]->effects_nr);
            }

            NMF_free(vid_riff_ptr[riff_nr]);
            vid_riff_ptr[riff_nr] = NULL;
        }
        break;
    case 2:
        if (vid_riff_ptr[riff_nr]) {
            VT_Delete_text(vid_riff_ptr[riff_nr]->video_text);
            NMF_free(vid_riff_ptr[riff_nr]);
            vid_riff_ptr[riff_nr] = NULL;
        }
        break;
    }
}

/*
================
alloc_video_riff
================
*/
VIDEO_RIFF *alloc_video_riff(void)
{
    static VIDEO_RIFF *riff;
    int alloc_size;

    alloc_size = 244;

    riff = NMF_alloc(alloc_size, 2, &riff);
    memset(riff, 0, alloc_size);

    return riff;
}

/*
================
video_set_to_default
================
*/
void video_set_to_default(VIDEO_RIFF *vid_riff)
{
    vid_riff->length = 16;
    vid_riff->alpha_mapped = 0;
    vid_riff->play_style = 5;
    vid_riff->play_mode = 2;
    vid_riff->play_kick = 100;
    vid_riff->start_frame = 0;
    vid_riff->finish_frame = 0;
    vid_riff->orig_start_frame = 0;
    vid_riff->frame_kick = 6;
    vid_riff->alpha_mapped = 0;
}

/*
================
get_free_movie_slot
================
*/
int get_free_movie_slot(void)
{
    int i;

    for (i = 1; i < 1000; i++) {
        if (!movies[i]) {
            return i;
        }
    }

    return -1;
}

/*
================
New_Video_data
================
*/
int New_Video_data(int riff_nr)
{
    int new_mov = 0;

    new_mov = get_free_movie_slot();
    if (new_mov == -1) {
        return -1;
    }

    movies[new_mov] = NMF_alloc(sizeof(MOVIES), 2, &movies[new_mov]);

    if (!movies[new_mov]) {
        return -1;
    }

    memset(movies[new_mov], 0, sizeof(*movies[new_mov]));

    return new_mov;
}

/*
================
New_Effect_data
================
*/
int New_Effect_data(int riff_nr)
{
    vid_riff_ptr[riff_nr]->effects_nr = vfx_new_proc_effect();

    if (vid_riff_ptr[riff_nr]->effects_nr == -1) {
        return -1;
    }

    FX_initialise_video_riff(effects_ptr[vid_riff_ptr[riff_nr]->effects_nr]);

    return 1;
}

/*
================
New_video_Riff
================
*/
int New_video_Riff(int type)
{
    int riff_nr;
    int fail;
    static VIDEO_RIFF *riff;

    riff_nr = get_free_video_riff_nr();
    if (riff_nr == -1) {
        return -1;
    }
    riff = alloc_video_riff();
    if (!riff) {
        return -1;
    }
    vid_riff_ptr[riff_nr] = riff;
    NMF_update_ptr(vid_riff_ptr[riff_nr], &vid_riff_ptr[riff_nr]);

    vid_riff_ptr[riff_nr]->orig_start_frame = 0;

    vid_riff_ptr[riff_nr]->colour_index = VR_colours++;
    VR_colours &= 7;
    vid_riff_ptr[riff_nr]->type = type;
    vid_riff_ptr[riff_nr]->track_id = riff_nr;
    switch (type) {
    case 1:
        fail = New_Effect_data(riff_nr);
        break;
    case 2:
        fail = New_Text_data(riff_nr);
        break;
    default:
        fail = 0;
        break;
    }
    if (fail == -1) {
        delete_video_riff(riff_nr, 0);
        return -1;
    }

    return riff_nr;
}

/*
================
change_riff_colour
================
*/
void change_riff_colour(int riff_nr)
{
    vid_riff_ptr[riff_nr]->colour_index = VR_colours++;
    VR_colours &= 7;
}

/*
================
clone_video_riff
================
*/
int clone_video_riff(int riff_nr)
{
    int new_riff_nr;
    int fail;
    static VIDEO_RIFF *riff;

    new_riff_nr = get_free_video_riff_nr();
    if (new_riff_nr == -1) {
        return -1;
    }
    riff = alloc_video_riff();
    if (!riff) {
        return -1;
    }
    vid_riff_ptr[new_riff_nr] = riff;
    NMF_update_ptr(vid_riff_ptr[new_riff_nr], &vid_riff_ptr[new_riff_nr]);

    vid_riff_ptr[new_riff_nr]->colour_index = rand() % 8;
    vid_riff_ptr[new_riff_nr]->type = vid_riff_ptr[riff_nr]->type;
    vid_riff_ptr[new_riff_nr]->track_id = new_riff_nr;
    switch (vid_riff_ptr[new_riff_nr]->type) {
    case 0:
        fail = vid_riff_ptr[new_riff_nr]->video_index = vid_riff_ptr[riff_nr]->video_index;
        vid_riff_ptr[new_riff_nr]->alpha_mapped = vid_riff_ptr[riff_nr]->alpha_mapped;
        vid_riff_ptr[new_riff_nr]->decoded = 0;
        vid_riff_ptr[new_riff_nr]->finish_frame = vid_riff_ptr[riff_nr]->finish_frame;
        vid_riff_ptr[new_riff_nr]->frame_kick = vid_riff_ptr[riff_nr]->frame_kick;
        vid_riff_ptr[new_riff_nr]->length = vid_riff_ptr[riff_nr]->length;
        vid_riff_ptr[new_riff_nr]->nr_frames = vid_riff_ptr[riff_nr]->nr_frames;
        vid_riff_ptr[new_riff_nr]->play_kick = vid_riff_ptr[riff_nr]->play_kick;
        vid_riff_ptr[new_riff_nr]->play_mode = vid_riff_ptr[riff_nr]->play_mode;
        vid_riff_ptr[new_riff_nr]->play_style = vid_riff_ptr[riff_nr]->play_style;
        vid_riff_ptr[new_riff_nr]->start_frame = vid_riff_ptr[riff_nr]->start_frame;

        vid_riff_ptr[new_riff_nr]->type = vid_riff_ptr[riff_nr]->type;

        strcpy(vid_riff_ptr[new_riff_nr]->filename, vid_riff_ptr[riff_nr]->filename);
        strcpy(vid_riff_ptr[new_riff_nr]->name, vid_riff_ptr[riff_nr]->name);
        strcpy(vid_riff_ptr[new_riff_nr]->riff_name, vid_riff_ptr[riff_nr]->riff_name);
        sprintf(vid_riff_ptr[new_riff_nr]->riff_name, "Video %03d", video_user_riff_nr++);

        vid_riff_ptr[new_riff_nr]->palette_id = add_item_to_palette(Video_riff_palette,
                vid_riff_ptr[new_riff_nr]->riff_name, (void *) new_riff_nr);
        break;
    case 1:
        vid_riff_ptr[new_riff_nr]->effects_nr = vfx_new_proc_effect();
        vid_riff_ptr[new_riff_nr]->length = vid_riff_ptr[riff_nr]->length;
        strcpy(vid_riff_ptr[new_riff_nr]->riff_name, vid_riff_ptr[riff_nr]->riff_name);
        strcpy(vid_riff_ptr[new_riff_nr]->filename, vid_riff_ptr[riff_nr]->filename);
        memcpy(effects_ptr[vid_riff_ptr[new_riff_nr]->effects_nr], effects_ptr[vid_riff_ptr[riff_nr]->effects_nr],
                sizeof(*effects_ptr[vid_riff_ptr[new_riff_nr]->effects_nr]));
        sprintf(vid_riff_ptr[new_riff_nr]->riff_name, "Effect %03d", user_clip_count++);
        vid_riff_ptr[new_riff_nr]->palette_id = add_item_to_palette(Video_riff_palette,
                vid_riff_ptr[new_riff_nr]->riff_name, (void *) new_riff_nr);
        break;
    case 2:
        fail = New_Text_data(new_riff_nr);
        if (fail == -1) {
            break;
        }
        vid_riff_ptr[new_riff_nr]->type = vid_riff_ptr[riff_nr]->type;
        vid_riff_ptr[new_riff_nr]->length = vid_riff_ptr[riff_nr]->length;

        strcpy(vid_text_ptr[vid_riff_ptr[new_riff_nr]->video_text]->textline1,
                vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->textline1);
        strcpy(vid_text_ptr[vid_riff_ptr[new_riff_nr]->video_text]->textline2,
                vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->textline2);

        vid_text_ptr[vid_riff_ptr[new_riff_nr]->video_text]->height =
                vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->height;

        sprintf(vid_riff_ptr[new_riff_nr]->riff_name, "Video %03d", video_user_riff_nr++);
        vid_riff_ptr[new_riff_nr]->palette_id = add_item_to_palette(Video_riff_palette,
                vid_riff_ptr[new_riff_nr]->riff_name, (void *) new_riff_nr);
        break;
    }

    if (fail == -1) {
        delete_video_riff(new_riff_nr, 0);
        return -1;
    }

    return new_riff_nr;
}

/*
================
get_video_riff_colour_index
================
*/
int get_video_riff_colour_index(int riff_nr)
{
    return vid_riff_ptr[riff_nr]->colour_index;
}

/*
================
init_video_track
================
*/
void init_video_track(VID_TRACK *track)
{
    int i;

    for (i = 0; i < 999; i++) {
        track->video_riff[i] = 0;
        track->type = 0;
        track->mute = 0;
    }
}

/*
================
init_video
================
*/
void init_video(void)
{
    int i;

    scePrintf("------| INITIALISE VIDEO SYSTEM |-------\n");

    for (i = 0; i < 5; i++) {
        init_video_track(&video_data.Video_tracks[i]);
    }

    video_data.Video_tracks[0].type = 0;
    video_data.Video_tracks[1].type = 0;
    video_data.Video_tracks[2].type = 0;
    video_data.Video_tracks[3].type = 0;
    video_data.Video_tracks[4].type = 1;
}

/*
================
paste_video_riff_in_track

Returns the riff's number, or -1 if there is no room or the track is for another type
================
*/
int paste_video_riff_in_track(int riff_nr, int offset, int track_nr)
{
    int length;
    int i;
    int found = 0;

    length = get_video_riff_nr_bars(riff_nr);

    for (i = offset; i < offset + length; i++) {
        if (video_data.Video_tracks[track_nr].video_riff[i]) {
            found = 1;
            break;
        }
    }

    if (found) {
        if (trackedit_mode != 4 && current_mode != 17 && current_mode != 16 && (song_selection_mode & 0xF) != 6) {
            comms_play_vag(0);
        }
        return -1;
    }

    if (video_data.Video_tracks[track_nr].type == 0) {
        if (vid_riff_ptr[riff_nr]->type == 2 || vid_riff_ptr[riff_nr]->type == 0) {
            // nothing under this test in the release
        } else {
            if (trackedit_mode != 4 && current_mode != 17 && current_mode != 16 && (song_selection_mode & 0xF) != 6) {
                comms_play_vag(0);
            }
            return -1;
        }
    } else if (video_data.Video_tracks[track_nr].type != vid_riff_ptr[riff_nr]->type) {
        if (trackedit_mode != 4 && current_mode != 17 && current_mode != 16 && (song_selection_mode & 0xF) != 6) {
            comms_play_vag(0);
        }
        return -1;
    }

    if (length >= 2) {
        video_data.Video_tracks[track_nr].video_riff[offset] = riff_nr | 0x8000;
        for (i = offset + 1; i < offset + length - 1; i++) {
            video_data.Video_tracks[track_nr].video_riff[i] = riff_nr | 0x4000;
        }
        video_data.Video_tracks[track_nr].video_riff[offset + length - 1] = riff_nr | 0xC000;
    } else {
        video_data.Video_tracks[track_nr].video_riff[offset] = riff_nr;
    }

    changes_made_video_flag = 1;

    return riff_nr;
}

/*
================
delete_video_riff_from_track
================
*/
int delete_video_riff_from_track(int offset, int track_nr)
{
    int riff_nr;
    int riff_flag;
    int start_offset;

    riff_nr = video_data.Video_tracks[track_nr].video_riff[offset] & ~0xC000;
    riff_flag = video_data.Video_tracks[track_nr].video_riff[offset] & 0xC000;
    start_offset = offset;

    if (riff_nr == 0) {
        scePrintf("No Riff to Delete at location offset %d track %d\n", offset, track_nr);
        comms_play_vag(0);
        return -1;
    } else {
        switch (riff_flag) {
        case 0:
            video_data.Video_tracks[track_nr].video_riff[offset] = 0;
            break;
        case 0x4000:
        case 0xC000:
            {
                int i;

                for (i = offset; i >= 0; i--) {
                    if (video_data.Video_tracks[track_nr].video_riff[i] == (riff_nr | 0x8000)) {
                        start_offset = i;
                        break;
                    }
                }
            }
            // fall through
        case 0x8000:
            {
                int i;
                int riff_length;

                riff_length = get_video_riff_nr_bars(riff_nr);

                for (i = start_offset; i < start_offset + riff_length; i++) {
                    video_data.Video_tracks[track_nr].video_riff[i] = 0;
                }
            }
            break;
        }
    }

    changes_made_video_flag = 1;

    update_grid(song_grid);
    update_grid(video_grid);

    return 0;
}

/*
================
get_video_info
================
*/
int get_video_info(int offset, int track_nr)
{
    return video_data.Video_tracks[track_nr].video_riff[offset];
}

/*
================
get_video_riff_length

How long the riff at this place can become, up to 16 bars, without touching its neighbours anywhere. In an empty place:
the room there
================
*/
int get_video_riff_length(int row, int column)
{
    int track_nr;
    int offset;
    int x;
    int i;
    int scan_size;
    int max_size;
    int riff_nr;

    max_size = 16;
    riff_nr = get_video_info(row, column);

    riff_nr &= 0x3FFF;

    if (riff_nr) {
        for (track_nr = 0; track_nr < 5; track_nr++) {
            for (offset = 0; offset < 999; offset++) {
                if (video_data.Video_tracks[track_nr].video_riff[offset] == riff_nr) {
                    int nr_bars;
                    int size;

                    nr_bars = get_video_riff_nr_bars(riff_nr);

                    x = offset + nr_bars;
                    scan_size = 16 - nr_bars;

                    size = nr_bars;
                    for (i = x; i < x + scan_size; i++) {
                        if (video_data.Video_tracks[track_nr].video_riff[i] == 0) {
                            size++;
                        } else {
                            break;
                        }
                    }

                    if (size < max_size) {
                        max_size = size;
                    }
                }
            }
        }
    } else {
        track_nr = column;

        max_size = 0;
        for (i = 0, offset = row; offset < 999 && i < 16; offset++, i++) {
            if (video_data.Video_tracks[track_nr].video_riff[offset] == 0) {
                max_size++;
            } else {
                break;
            }
        }
    }
    return max_size;
}

/*
================
assign_video_riff_in_track
================
*/
void assign_video_riff_in_track(VID_TRACK *track, int offset, int riff_nr)
{
    int i;
    int length;

    length = get_riff_nr_bars(riff_nr);    // BUG: this is the length of the music riff with that number

    if (length == 1) {
        track->video_riff[offset] = riff_nr;
    } else {
        track->video_riff[offset] = riff_nr | 0x8000;
        for (i = offset + 1; i < offset + length - 1; i++) {
            track->video_riff[i] = riff_nr | 0x4000;
        }
        track->video_riff[offset + length - 1] = riff_nr | 0xC000;
    }
}

/*
================
unassign_video_riff_in_track
================
*/
void unassign_video_riff_in_track(VID_TRACK *track, int offset, int riff_nr)
{
    int i;

    for (i = offset; (track->video_riff[i] & ~0xC000) == riff_nr; i++) {
        track->video_riff[i] = 0;
    }
}

/*
================
Clear_Video_Track_Data
================
*/
void Clear_Video_Track_Data(void)
{
    int x;
    int y;

    for (x = 0; x < 5; x++) {
        for (y = 0; y < 999; y++) {
            video_data.Video_tracks[x].video_riff[y] = 0;

            delete_video_riff_from_track(y, x);
        }
    }
}

/*
================
video_track_update_data

After a riff's length has changed: writes its bars anew
================
*/
void video_track_update_data(VID_TRACK *track, int riff_nr)
{
    int i;

    for (i = 0; i < 999; i++) {
        if (track->video_riff[i] != riff_nr && track->video_riff[i] != (riff_nr | 0x8000)) {
            continue;
        }

        unassign_video_riff_in_track(track, i, riff_nr);
        assign_video_riff_in_track(track, i, riff_nr);
    }
}

/*
================
video_replace_riff_nr
================
*/
void video_replace_riff_nr(int old_riff_nr, int new_riff_nr)
{
    int i;

    for (i = 0; i < 5; i++) {
        video_track_replace_riff(&video_data.Video_tracks[i], old_riff_nr, new_riff_nr);
    }
}

/*
================
update_video_data
================
*/
void update_video_data(int riff_nr)
{
    int i;

    for (i = 0; i < 5; i++) {
        video_track_update_data(&video_data.Video_tracks[i], riff_nr);
    }
}

/*
================
Get_curr_riff_frames
================
*/
int Get_curr_riff_frames(int pos, int riff_nr)
{
    return 50;
}

int dvp_previous_row = -1;

/*
================
Draw_video_preview

Shows the video of a bar. pos -1 is the bar under the pointer, while the song doesn't play
================
*/
void Draw_video_preview(int pos, int ed_column, int x, int y, int w, int h, int z, char play)
{
    int row;
    int column;

    if (library_previewing) {
        return;
    }

    if (pos == -1) {
        switch (playing_song) {
        case 0:
            if ((over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)
                    || over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)
                    || over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)
                    || over_grid(number_grid, pointer.x >> 4, pointer.y >> 4)) && playing_song == 0) {
                if (grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)
                        == 1) {
                    pos = row;
                } else if (grid_get_row_column_at_cursor(number_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL) == 1) {
                    pos = row;
                } else if (grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL) == 1) {
                    pos = row;
                } else if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL) == 1) {
                    pos = row;
                } else {
                    return;
                }
                break;
            }

            return;
        }
        init_video_play(pos);
    }

    if (dvp_previous_row != pos) {
        if (PS_get_song_mode() == 2) {
            // nothing under this test in the release
        } else {
            FX_reset_fx(pos, 1);
        }
        dvp_previous_row = pos;
    }

    VS_Play_Routine(pos, x, y, w, h, z, -1, 0, 0, 0, 0, 0, 0);
}

/*
================
video_mute_track
================
*/
void video_mute_track(int track_nr)
{
    video_data.Video_tracks[track_nr].mute = ~video_data.Video_tracks[track_nr].mute;
}

/*
================
init_video_play

Works out which picture each film must show when the song starts in the middle of a riff. With -1 all films start from
the beginning
================
*/
void init_video_play(int song_pos)
{
    int x;
    int i;
    int riff_pos;
    int video_riff_nr;
    float beats_per_bar;
    float bar_time;
    float fps;
    int played_frames;
    int frames_to_play;

    if (song_pos != -1) {
        FX_reset_fx(song_pos, 0);

        beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;

        for (i = 0; i < 5; i++) {
            video_riff_nr = video_data.Video_tracks[i].video_riff[song_pos];

            if (vid_riff_ptr[video_riff_nr & ~0xC000]) {
                if (vid_riff_ptr[video_riff_nr & ~0xC000]->type == 0
                        && vid_riff_ptr[video_riff_nr & ~0xC000]->nr_frames >= 2) {
                    if (video_riff_nr & 0x4000) {
                        int scan_back_pos = MAX(0, song_pos - 16);

                        for (x = song_pos; x >= scan_back_pos; x--) {
                            if ((video_data.Video_tracks[i].video_riff[x] & 0xC000) == 0x8000) {
                                riff_pos = song_pos - x;
                                break;
                            }
                        }
                    } else {
                        riff_pos = 0;
                    }

                    switch (vid_riff_ptr[video_riff_nr & ~0xC000]->frame_kick) {
                    case 1:
                        fps = 0.0f;
                        break;
                    case 2:
                        fps = 1.5625f;
                        break;
                    case 3:
                        fps = 3.125f;
                        break;
                    case 4:
                        fps = 6.25f;
                        break;
                    case 5:
                        fps = 12.5f;
                        break;
                    case 6:
                        fps = 25.0f;
                        break;
                    case 7:
                        fps = 50.0f;
                        break;
                    case 8:
                        fps = 100.0f;
                        break;
                    case 9:
                        fps = 200.0f;
                        break;
                    }

                    bar_time = beats_per_bar / (PS_get_current_bpm() / 60.0f) * fps;
                    played_frames = (int) (riff_pos * bar_time);
                    frames_to_play = vid_riff_ptr[video_riff_nr & ~0xC000]->finish_frame
                            - vid_riff_ptr[video_riff_nr & ~0xC000]->start_frame;

                    switch (vid_riff_ptr[video_riff_nr & ~0xC000]->play_style) {
                    case 3:
                        if (played_frames > frames_to_play) {
                            vid_riff_ptr[video_riff_nr & ~0xC000]->curr_play_method = 2;
                        } else {
                            if (vid_riff_ptr[video_riff_nr & ~0xC000]->play_mode == 1) {
                                vid_riff_ptr[video_riff_nr & ~0xC000]->curr_play_method = 1;
                            }
                            if (vid_riff_ptr[video_riff_nr & ~0xC000]->play_mode == 2) {
                                vid_riff_ptr[video_riff_nr & ~0xC000]->curr_play_method = 0;
                            }

                            vid_riff_ptr[video_riff_nr & ~0xC000]->cur_frame = vid_riff_ptr[video_riff_nr
                                    & ~0xC000]->start_frame + MAX(1, played_frames);
                        }
                        break;
                    case 5:
                        vid_riff_ptr[video_riff_nr & ~0xC000]->cur_frame = vid_riff_ptr[video_riff_nr
                                & ~0xC000]->start_frame + played_frames % frames_to_play;
                        break;
                    case 4:
                        vid_riff_ptr[video_riff_nr & ~0xC000]->cur_frame = MAX(1,
                                vid_riff_ptr[video_riff_nr & ~0xC000]->start_frame
                                + (played_frames % frames_to_play - (played_frames / frames_to_play + 1)));
                        if (vid_riff_ptr[video_riff_nr & ~0xC000]->cur_frame
                                > vid_riff_ptr[video_riff_nr & ~0xC000]->finish_frame) {
                            vid_riff_ptr[video_riff_nr & ~0xC000]->cur_frame = vid_riff_ptr[video_riff_nr
                                    & ~0xC000]->finish_frame;
                        }
                        break;
                    }
                }
            }
        }
        return;
    }

    for (i = 0; i < 1024; i++) {
        if (vid_riff_ptr[i]) {
            if (vid_riff_ptr[i]->type == 0) {
                if (vid_riff_ptr[i]->play_mode == 1) {
                    vid_riff_ptr[i]->cur_frame = vid_riff_ptr[i]->finish_frame;
                    vid_riff_ptr[i]->curr_play_method = 1;
                } else if (vid_riff_ptr[i]->play_mode == 2) {
                    vid_riff_ptr[i]->curr_play_method = 0;
                    vid_riff_ptr[i]->cur_frame = vid_riff_ptr[i]->start_frame;
                }
            }
        }
    }
}

/*
================
VideoUsed
================
*/
int VideoUsed(int video_nr, int riff_nr)
{
    int i;

    for (i = 0; i < 1023; i++) {
        if (vid_riff_ptr[i] && i != riff_nr) {
            if (vid_riff_ptr[i]->video_index == video_nr) {
                return 1;
                break;
            }
        }
    }
    return 0;
}

/*
================
VideoRiffUsed
================
*/
int VideoRiffUsed(int riff_nr)
{
    int x;
    int y;

    for (x = 0; x < 5; x++) {
        for (y = 0; y < 999; y++) {
            if (riff_nr == (video_data.Video_tracks[x].video_riff[y] & ~0xC000)) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
Video_Auto_Generate
================
*/
void Video_Auto_Generate(void)
{
    if (track_edit_mode == 1) {
        ToolTip_SetMode(2, 7);
        if (trackedit_mode == 0) {
            fx_parameters_editor_init();
        }
        return;
    }

    if (trackedit_mode == 0) {
        if (Init_AutoGen_Params()) {
            trackedit_mode = 4;
        }
    }
}

/*
================
Clear_all_video
================
*/
void Clear_all_video(void)
{
    int i;

    for (i = 1; i < 1023; i++) {
        if (vid_riff_ptr[i]) {
            if (vid_riff_ptr[i]->type == 0) {
                if (!VideoUsed(vid_riff_ptr[i]->video_index, i)) {
                    delete_video(vid_riff_ptr[i]->video_index, 0);
                }
            }

            delete_video_riff(i, 0);
            vid_riff_ptr[i] = NULL;
        }
    }

    for (i = 0; i < 999; i++) {
        if (effects_ptr[i]) {
            vfx_proc_index_free(i);
        }
    }

    for (i = 0; i < 999; i++) {
        if (vid_text_ptr[i]) {
            if (vid_riff_ptr[edit_riff]->video_text == i) {
                continue;
            }
            VT_Delete_text(i);
        }
    }

    for (i = 0; i < 1000; i++) {
        if (movies[i]) {
            delete_video(i, 0);
            movies[i] = NULL;
        }
    }

    init_video();

    video_paste_riff = 0;

    update_grid(song_grid);
    update_grid(video_grid);
    update_grid(fx_grid);

    clear_palette(Video_riff_palette);
    clear_palette(video_palette);

    changes_made_video_flag = 0;
}

/*
================
undo_redo_VIDEO_use_action
================
*/
int undo_redo_VIDEO_use_action(int a, int b, int c, int d, int e, int f)
{
    return 0;
}

/*
================
undo_redo_VIDEO_unuse_action
================
*/
int undo_redo_VIDEO_unuse_action(int a, int b, int c, int d, int e, int f)
{
    return 0;
}

/*
================
undo_redo_video_paste_riff_in_track
================
*/
int undo_redo_video_paste_riff_in_track(int a, int b, int c, int d, int e, int f)
{
    paste_video_riff_in_track(c, b, a);
    undoredo_add_item(1, a, b, c, 0, 0, 0, undo_redo_video_paste_riff_in_track, undo_redo_video_delete_riff_from_track,
            undo_redo_VIDEO_use_action, undo_redo_VIDEO_unuse_action);
    update_grid(song_grid);
    update_grid(video_grid);
    return 0;
}

/*
================
undo_redo_video_delete_riff_from_track
================
*/
int undo_redo_video_delete_riff_from_track(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, a, b, c, 0, 0, 0, undo_redo_video_paste_riff_in_track, undo_redo_video_delete_riff_from_track,
            undo_redo_VIDEO_use_action, undo_redo_VIDEO_unuse_action);
    delete_video_riff_from_track(b, a);
    update_grid(song_grid);
    update_grid(video_grid);

    return 0;
}
