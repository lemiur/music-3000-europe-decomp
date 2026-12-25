// video_ed.c -- the video editor: chooses a film, a still or a text for a video riff, which part of a film is shown,
// how fast and in which direction The editor works on a riff of its own (edit_riff), and copies it into the song when
// it is closed. video_edit_mode: 999 films, 333 stills, 666 texts, 696 the preview on the full screen, 111 closed.
// frame_kick, the speed: 1 stands still, 6 is normal (25 pictures a second), each step doubles it. play_style: 3 once,
// 4 forwards and backwards, 5 again and again. play_mode: 1 backwards, 2 forwards.

#include "common.h"

int edit_riff = 1023;
int vid_edit_riff = 0;
int vid_edit_row = 0;
int vid_edit_column = 0;
int VIDEO_OFFX = 0;
int VIDEO_OFFY = 0;
int VIDEO_OFFZ = 0;
int VIDEO_ALPHA = 0;
int icon_pause = -1;
int icon_sixteenth = -1;
int icon_eighth = -1;
int icon_quarter = -1;
int icon_half = -1;
int icon_norm = -1;
int icon_twice = -1;
int icon_four_times = -1;
int icon_eight_times = -1;
int icon_layer_toggle_1 = -1;
int icon_layer_toggle_2 = -1;
int icon_layer_toggle_3 = -1;
int icon_layer_toggle_4 = -1;
int icon_layer_toggle_e = -1;
int icon_wire_solid_corner_TL = -1;
int icon_wire_solid_corner_TR = -1;
int icon_wire_solid_corner_BL = -1;
int icon_wire_solid_corner_BR = -1;
int icon_wire_corner_TL = -1;
int icon_wire_corner_TR = -1;
int icon_wire_corner_BL = -1;
int icon_wire_corner_BR = -1;
int icon_backward = -1;
int icon_forward = -1;
int icon_once = -1;
int icon_ping_pong = -1;
int icon_loop = -1;
int icon_alpha_on = -1;
int icon_alpha = -1;
int icon_no_alpha = -1;
int icon_no_alpha_on = -1;
int icon_s_border_top_L = -1;
int icon_s_border_top_R = -1;
int icon_s_border_bottom_L = -1;
int icon_s_border_bottom_R = -1;
int icon_e_border_top_L = -1;
int icon_e_border_top_R = -1;
int icon_e_border_bottom_L = -1;
int icon_e_border_bottom_R = -1;
int icon_back_play_speed = -1;
int icon_riffgauge_left = -1;
int icon_riffgauge_right = -1;
int VIDEO_ED_PREVIEW_X = 247;
int VIDEO_ED_PREVIEW_Y = 340;
int VIDEO_ED_PREVIEW_W = 160;
int VIDEO_ED_PREVIEW_H = 120;
int x_off_bottom = 0;
int y_off_bottom = 0;
int z_off_bottom = 0;
int x_off_top = 0;
int y_off_top = 0;
int z_off_top = 0;
int current_riff_pos = 0;
PALETTE *video_palette = NULL;
int slider_mode = 0;
int memoryusage = 0;
int video_start_frame_x = 237;
int video_start_frame_y = 150;
int video_end_frame_x = 485;
int video_end_frame_y = 150;
int video_width = 100;
int video_height = 75;
int video_user_riff_nr = 1;
char cancel = 0;
int video_message = -1;
int video_edit_mode = 999;
int last_video_edit_mode = 0;
int video_start_frame_text_x = 240;
int video_start_frame_text_y = 225;
int video_end_frame_text_x = 490;
int video_end_frame_text_y = 225;
int vid_riff_max_length = 0;
int memory_fail_reason = -1;
int first_load = 0;
int preview_video = -1;
int preview_riff_nr = -1;
char changes_made = 0;
BUTTON *stills_ed_btn;
BUTTON *text_ed_btn;
BUTTON *video_ed_btn;
BUTTON *fullscrn_preview_btn;
BUTTON *alpha;
BUTTON *no_alpha;
BUTTON *riff_block_blank[16];
BUTTON *layer_toggle_1;
BUTTON *layer_toggle_2;
BUTTON *layer_toggle_3;
BUTTON *layer_toggle_4;
BUTTON *layer_toggle_e;
VIDEO_ED_PARAMS edit_param;
VIDEO_UNDO video_undo;
BUTTON *stills_btn;
BUTTON *slide_marker[2];
BUTTON *pause;
BUTTON *sixteenth;
BUTTON *eighth;
BUTTON *quarter;
BUTTON *half;
BUTTON *norm;
BUTTON *twice;
BUTTON *four_times;
BUTTON *eight_times;
BUTTON *backward;
BUTTON *forward;
BUTTON *once;
BUTTON *ping_pong;
BUTTON *loop;
int video_ptr;
int alpha_ptr;
SPRITE_LIST *edit_sprites;
int icon_riff_block_blank[16];
int icon_slide_marker[2];
int icon_riff_block_filled[16];
int icon_riffgauge_middle[15];
char new_riff;
struct {
    int x;                                          // 0x0
    int y;                                          // 0x4
    int x1;                                         // 0x8
    int width;                                      // 0xC
    float step;                                     // 0x10
} slider;
PACKET_SPRITE_TEX *wank_font_system;
SPRITE_LIST *fullscrn_blank;
LINE_LIST *fourth_markers;
int old_index;
int muted[5];
static float icon_flasher;

/*
================
grab_slider

A click takes the marker for the film's start or end along with the pointer, the next one lets it go
================
*/
void grab_slider(BUTTON *btn)
{
    changes_made = 1;

    if (vid_riff_ptr[edit_riff]->nr_frames <= 0) {
        return;
    }
    if (btn == slide_marker[0] && slider_mode == 0) {
        video_undo.start_frame = vid_riff_ptr[edit_riff]->start_frame;
        video_add_undo_redo(2);
        slider_mode = 1;
    } else if (btn == slide_marker[1] && slider_mode == 0) {
        video_undo.end_frame = vid_riff_ptr[edit_riff]->finish_frame;
        video_add_undo_redo(3);
        slider_mode = 2;
    } else {
        if (slider_mode != 1 && slider_mode != 2) {
            return;
        }
        slider_mode = 0;
    }
}

/*
================
Sort_out_srart_end_slider

Moves the markers. The end can't come before the start
================
*/
void Sort_out_srart_end_slider(void)
{
    int width;
    int height;
    int x;

    BF_IconGetSize(ICON_SLIDE_MARKER, &width, &height);

    if (slider_mode) {
        if (pointer.x >> 4 > width / 2 + slider.x1) {
            pointer.x = (width / 2 + slider.x1) << 4;
        }
        if (pointer.x >> 4 < width / 2 + slider.x) {
            pointer.x = (width / 2 + slider.x) << 4;
        }
        slide_marker[0]->is_gravity = 0;
        slide_marker[1]->is_gravity = 0;
    } else {
        slide_marker[0]->is_gravity = 1;
        slide_marker[1]->is_gravity = 1;
    }

    if (vid_riff_ptr[edit_riff]->nr_frames) {
        slider.step = (float) vid_riff_ptr[edit_riff]->nr_frames / slider.width;
    } else {
        return;
    }
    if (slider_mode == 1) {
        slide_marker[0]->x = pointer.x - ((width / 2) << 4);

        x = (slide_marker[0]->x >> 4) - slider.x;
        x = (int) (x * slider.step);

        vid_riff_ptr[edit_riff]->start_frame = x;
    } else if (slider_mode == 2) {
        slide_marker[1]->x = pointer.x - ((width / 2) << 4);

        x = slider.x1 - (slide_marker[1]->x >> 4);
        x = (int) (x * slider.step);

        vid_riff_ptr[edit_riff]->finish_frame = vid_riff_ptr[edit_riff]->nr_frames - 1 - x;
    }

    x = (int) (slider.x + vid_riff_ptr[edit_riff]->start_frame / slider.step);
    if ((x + width) << 4 > slide_marker[1]->x && slider_mode == 1) {
        x = (slide_marker[1]->x >> 4) - width;
        pointer.x = (width / 2 + x) << 4;
    }

    slide_marker[0]->x = x << 4;
    BF_IconEditXYZ(icon_slide_marker[0], x, slider.y + y_off_top, 1800, 0);

    x = (int) (slider.x1 - MAX(1, vid_riff_ptr[edit_riff]->nr_frames - vid_riff_ptr[edit_riff]->finish_frame - 1)
            / slider.step);

    if (x << 4 < slide_marker[0]->x + (width << 4) && slider_mode == 2) {
        x = (slide_marker[0]->x + (width << 4)) >> 4;
        pointer.x = (width / 2 + x) << 4;
    }

    slide_marker[1]->x = x << 4;
    BF_IconEditXYZ(icon_slide_marker[1], x, slider.y + y_off_top, 1800, 2);

    edit_sprites->sprite_set->sprite_list[1].xyz1.x = slide_marker[0]->x + slide_marker[0]->width + 27648;
    edit_sprites->sprite_set->sprite_list[1].xyz2.x = slide_marker[1]->x + 27648;

    if (vid_riff_ptr[edit_riff]->nr_frames == 0) {
        vid_riff_ptr[edit_riff]->start_frame = 0;
        vid_riff_ptr[edit_riff]->finish_frame = 0;
    } else {
        if (slider_mode == 1) {
            pointer.y = (height / 2 + slider.y) << 4;
            if (vid_riff_ptr[edit_riff]->start_frame < 0) {
                vid_riff_ptr[edit_riff]->start_frame = 0;
            }
            if (vid_riff_ptr[edit_riff]->start_frame >= vid_riff_ptr[edit_riff]->finish_frame) {
                vid_riff_ptr[edit_riff]->start_frame = vid_riff_ptr[edit_riff]->finish_frame - 1;
            }
            return;
        }
        if (slider_mode == 2) {
            pointer.y = (height / 2 + slider.y) << 4;
            if (vid_riff_ptr[edit_riff]->finish_frame > vid_riff_ptr[edit_riff]->nr_frames - 1) {
                vid_riff_ptr[edit_riff]->finish_frame = vid_riff_ptr[edit_riff]->nr_frames - 1;
            }

            if (vid_riff_ptr[edit_riff]->finish_frame <= vid_riff_ptr[edit_riff]->start_frame) {
                vid_riff_ptr[edit_riff]->finish_frame = vid_riff_ptr[edit_riff]->start_frame + 1;
            }
        }
    }
}

/*
================
Get_alloc_percentage

How much of the memory for videos this film takes
================
*/
int Get_alloc_percentage(void)
{
    float this_size;
    float wholesize;
    float percent;

    if (!movies[vid_riff_ptr[edit_riff]->video_index]) {
        return 0;
    }

    this_size = NM_get_alloc_size(movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData);
    this_size += NM_get_alloc_size(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData);

    if (this_size == 0.0f) {
        return 0;
    }
    wholesize = NM_get_alloc_type_size(2);
    percent = this_size / wholesize * 100.0f + 1.0f;
    return (int) percent;
}

/*
================
out_of_video_memory_editor
================
*/
void out_of_video_memory_editor(void)
{
    switch (memory_fail_reason) {
    case 0:
        NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData);
        NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets);
        break;
    case 1:
        NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData);
        NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets);
        NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData);
        NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets);
        break;
    }
}

/*
================
set_play_speed_icon
================
*/
void set_play_speed_icon(int frame_kick)
{
    BF_IconEditRGBA(icon_pause, 0x938718);
    BF_IconEditRGBA(icon_sixteenth, 0x938718);
    BF_IconEditRGBA(icon_eighth, 0x938718);
    BF_IconEditRGBA(icon_quarter, 0x938718);
    BF_IconEditRGBA(icon_half, 0x938718);
    BF_IconEditRGBA(icon_norm, 0x938718);
    BF_IconEditRGBA(icon_twice, 0x938718);
    BF_IconEditRGBA(icon_four_times, 0x938718);
    BF_IconEditRGBA(icon_eight_times, 0x938718);

    if (frame_kick == 1) {
        edit_param.current_play_icon = icon_pause;
    }
    if (frame_kick == 2) {
        edit_param.current_play_icon = icon_sixteenth;
    }
    if (frame_kick == 3) {
        edit_param.current_play_icon = icon_eighth;
    }
    if (frame_kick == 4) {
        edit_param.current_play_icon = icon_quarter;
    }
    if (frame_kick == 5) {
        edit_param.current_play_icon = icon_half;
    }
    if (frame_kick == 6) {
        edit_param.current_play_icon = icon_norm;
    }
    if (frame_kick == 7) {
        edit_param.current_play_icon = icon_twice;
    }
    if (frame_kick == 8) {
        edit_param.current_play_icon = icon_four_times;
    }
    if (frame_kick == 9) {
        edit_param.current_play_icon = icon_eight_times;
    }

    BF_IconEditRGBA(edit_param.current_play_icon, 0x80938718);
}

/*
================
undo_redo_video_load_video

Undoes or repeats the last change: 1 the film, 2 its start, 3 its end, 4 the speed, 5 the text, 6 the text's height. The
old state goes into video_undo
================
*/
int undo_redo_video_load_video(int a, int b, int c, int d, int e, int f)
{
    VIDEO_UNDO prev;

    memcpy(&prev, &video_undo, sizeof(prev));

    video_add_undo_redo(a);

    switch (a) {
    case 1:
        scePrintf("filename\n");
        strcpy(video_undo.filename, vid_riff_ptr[edit_riff]->filename);
        strcpy(vid_riff_ptr[edit_riff]->filename, prev.filename);

        edit_param.cur_start_frame = 1;
        edit_param.cur_end_frame = 1;

        if (!VideoUsed(vid_riff_ptr[edit_riff]->video_index, -1)) {
            if (movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData) {
                NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData);
            }
            if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData) {
                NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData);
            }
            if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets) {
                NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets);
            }
            if (movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets) {
                NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets);
            }
        }
        vid_riff_ptr[edit_riff]->nr_frames = 0;
        if (!strlen(vid_riff_ptr[edit_riff]->filename)) {
            return 0;
        }

        processing_riff = edit_riff;

        current_riff_pos = 0;

        init_video_play(-1);
        if (Load_Video_to_mem(vid_riff_ptr[edit_riff], &movies[vid_riff_ptr[edit_riff]->video_index]->video, 0,
                vid_riff_ptr[edit_riff]->filename) == -1) {
            Create_Message2(0, NOT_ENOUGH_MEMORY_TO_LOAD_VIDEO, 1, 1, 0, out_of_video_memory_editor, NULL);
            memory_fail_reason = 0;
            return 0;
        }
        if (Load_Video_to_mem(vid_riff_ptr[edit_riff], &movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video, 1,
                vid_riff_ptr[edit_riff]->filename) == -1) {
            Create_Message2(0, NOT_ENOUGH_MEMORY_TO_LOAD_VIDEO, 1, 1, 0, out_of_video_memory_editor, NULL);
            memory_fail_reason = 1;
            return 0;
        }

        break;
    case 2:
        video_undo.start_frame = vid_riff_ptr[edit_riff]->start_frame;
        vid_riff_ptr[edit_riff]->start_frame = prev.start_frame;
        scePrintf("start frame\n");
        break;
    case 3:
        video_undo.end_frame = vid_riff_ptr[edit_riff]->finish_frame;
        vid_riff_ptr[edit_riff]->finish_frame = prev.end_frame;
        scePrintf("end frame\n");
        break;
    case 4:
        video_undo.play_speed = vid_riff_ptr[edit_riff]->frame_kick;
        vid_riff_ptr[edit_riff]->frame_kick = prev.play_speed;
        set_play_speed_icon(vid_riff_ptr[edit_riff]->frame_kick);

        scePrintf("play speed\n");
        break;
    case 5:
        strcpy(video_undo.textline1, vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1);
        strcpy(video_undo.textline2, vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2);
        strcpy(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1, prev.textline1);
        strcpy(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2, prev.textline2);
        scePrintf("text entry\n");
        break;
    case 6:
        video_undo.text_height = vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->height;
        vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->height = prev.text_height;
        scePrintf("text height\n");
        break;
    }

    return 0;
}

/*
================
video_add_undo_redo
================
*/
void video_add_undo_redo(int undo_type)
{
    reset_undo_buffer();
    undoredo_add_item(2, undo_type, 1, 2, 0, 0, 0, undo_redo_video_load_video, NULL, NULL, NULL);
}

/*
================
change_play_type
================
*/
void change_play_type(BUTTON *btn)
{
    changes_made = 1;

    BF_IconEditRGBA(edit_param.current_play_icon, 0x938718);

    video_undo.play_speed = vid_riff_ptr[edit_riff]->frame_kick;
    video_add_undo_redo(4);

    if (btn == pause) {
        edit_param.current_play_icon = icon_pause;
        vid_riff_ptr[edit_riff]->frame_kick = 1;
    }
    if (btn == sixteenth) {
        edit_param.current_play_icon = icon_sixteenth;
        vid_riff_ptr[edit_riff]->frame_kick = 2;
    }
    if (btn == eighth) {
        edit_param.current_play_icon = icon_eighth;
        vid_riff_ptr[edit_riff]->frame_kick = 3;
    }
    if (btn == quarter) {
        edit_param.current_play_icon = icon_quarter;
        vid_riff_ptr[edit_riff]->frame_kick = 4;
    }
    if (btn == half) {
        edit_param.current_play_icon = icon_half;
        vid_riff_ptr[edit_riff]->frame_kick = 5;
    }
    if (btn == norm) {
        edit_param.current_play_icon = icon_norm;
        vid_riff_ptr[edit_riff]->frame_kick = 6;
    }
    if (btn == twice) {
        edit_param.current_play_icon = icon_twice;
        vid_riff_ptr[edit_riff]->frame_kick = 7;
    }
    if (btn == four_times) {
        edit_param.current_play_icon = icon_four_times;
        vid_riff_ptr[edit_riff]->frame_kick = 8;
    }
    if (btn == eight_times) {
        edit_param.current_play_icon = icon_eight_times;
        vid_riff_ptr[edit_riff]->frame_kick = 9;
    }

    BF_IconEditRGBA(edit_param.current_play_icon, 0x80938718);
    init_video_play(-1);
}

/*
================
video_edit_full_screen_preview
================
*/
void video_edit_full_screen_preview(void)
{
    render_sprite_list(fullscrn_blank);

    if (*controller1.OFFcancel_btn) {
        video_edit_mode = last_video_edit_mode;
        reenstate_pointer();
        remove_full_screen_icon();
    }

    workout_riff_pos();

    if (preview_video == -1) {
        VS_Play_Routine(vid_edit_row + current_riff_pos, 0, 0, 640, 480, 20000, vid_edit_column, 0, 0, 0, 0, 0, 0);
    }
}

/*
================
remove_full_screen_icon
================
*/
void remove_full_screen_icon(void)
{
    g_bShowFSIcon = 0;
}

/*
================
display_full_screen_icon
================
*/
void display_full_screen_icon(void)
{
    g_bShowFSIcon = 1;
}

/*
================
full_screen_preview
================
*/
void full_screen_preview(BUTTON *btn)
{
    changes_made = 1;

    fullscrn_blank->sprite_set->sprite_list[0].xyz1.x = 27648;
    fullscrn_blank->sprite_set->sprite_list[0].xyz1.y = 28672;
    fullscrn_blank->sprite_set->sprite_list[0].xyz2.x = (640 << 4) + 27648;
    fullscrn_blank->sprite_set->sprite_list[0].xyz2.y = (480 << 4) + 28672;
    fullscrn_blank->sprite_set->sprite_list[0].xyz1.z = 20000;
    fullscrn_blank->sprite_set->sprite_list[0].xyz2.z = 20000;

    fullscrn_blank->sprite_set->sprite_list[0].rgb.r = 0;
    fullscrn_blank->sprite_set->sprite_list[0].rgb.g = 0;
    fullscrn_blank->sprite_set->sprite_list[0].rgb.b = 0;
    fullscrn_blank->sprite_set->sprite_list[0].rgb.a = 128;

    last_video_edit_mode = video_edit_mode;
    video_edit_mode = 696;
    remove_pointer();

    display_full_screen_icon();

    init_video_play(-1);
}

/*
================
Check_the_lengths

After a riff's length has changed: writes its bars in the tracks anew
================
*/
void Check_the_lengths(void)
{
    int x;
    int y;
    int i;
    int length;

    for (x = 0; x < 5; x++) {
        for (y = 0; y < 999; y++) {
            int riff_nr;

            riff_nr = video_data.Video_tracks[x].video_riff[y] & ~0xC000;

            if ((video_data.Video_tracks[x].video_riff[y] & 0xC000) == 0x8000
                    || (video_data.Video_tracks[x].video_riff[y] & 0xC000) == 0) {
                if (video_data.Video_tracks[x].video_riff[y]) {
                    length = 0;
                    for (i = y; i < y + 16; i++) {
                        if (!(video_data.Video_tracks[x].video_riff[i] & 0xC000)) {
                            length++;
                            break;
                        }

                        if ((video_data.Video_tracks[x].video_riff[i] & 0xC000) == 0xC000) {
                            length++;
                            break;
                        }

                        if ((video_data.Video_tracks[x].video_riff[i] & ~0xC000) == riff_nr) {
                            length++;
                        }
                    }
                    if (length != vid_riff_ptr[riff_nr]->length) {
                        for (i = y; i < y + length; i++) {
                            video_data.Video_tracks[x].video_riff[i] = 0;
                        }

                        if (vid_riff_ptr[riff_nr]->length == 1) {
                            video_data.Video_tracks[x].video_riff[y] = riff_nr;
                        } else {
                            video_data.Video_tracks[x].video_riff[y] = riff_nr | 0x8000;
                            for (i = y + 1; i < y + vid_riff_ptr[riff_nr]->length - 1; i++) {
                                video_data.Video_tracks[x].video_riff[i] = riff_nr | 0x4000;
                            }
                            video_data.Video_tracks[x].video_riff[y + vid_riff_ptr[riff_nr]->length - 1] = riff_nr
                                    | 0xC000;
                        }
                    }
                }
            }
        }
    }
}

/*
================
video_library_click_action

Loads the film or still that was clicked
================
*/
void video_library_click_action(char *fullpath, char *name, int index)
{
    char s[128];

    scePrintf("LIBRARY CLICK full path = %s  name = %s index = %d \n", fullpath, name, index);

    sprintf(s, "%s/%s", fullpath, name);
    changes_made = 1;

    if (library_video_mode == 4) {
        Change_Text_Size(name);
    } else {
        strcpy(video_undo.filename, vid_riff_ptr[edit_riff]->filename);
        video_add_undo_redo(1);

        sprintf(vid_riff_ptr[edit_riff]->filename, "%s/%s", fullpath, name);

        edit_param.cur_start_frame = 1;
        edit_param.cur_end_frame = 1;

        if (new_riff || first_load == 0) {
            if (vid_riff_ptr[edit_riff]->video_index > 0) {
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets);
                }
            }
        } else if (first_load == 1) {
            first_load = 0;
            old_index = vid_riff_ptr[edit_riff]->video_index;
            vid_riff_ptr[edit_riff]->video_index = New_Video_data(edit_riff);
        }
        processing_riff = edit_riff;
        current_riff_pos = 0;
        init_video_play(-1);

        memset(vid_riff_ptr[edit_riff]->name, 0, sizeof(vid_riff_ptr[edit_riff]->name));
        strcpy(vid_riff_ptr[edit_riff]->name, name);

        if (Load_Video_to_mem(vid_riff_ptr[edit_riff], &movies[vid_riff_ptr[edit_riff]->video_index]->video, 0, s)
                == -1) {
            vid_riff_ptr[edit_riff]->nr_frames = 0;
            Create_Message2(0, NOT_ENOUGH_MEMORY_TO_LOAD_VIDEO, 1, 1, 0, out_of_video_memory_editor, NULL);
            memory_fail_reason = 0;
            return;
        }

        if (Load_Video_to_mem(vid_riff_ptr[edit_riff], &movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video, 1, s)
                == -1) {
            vid_riff_ptr[edit_riff]->nr_frames = 0;
            Create_Message2(0, NOT_ENOUGH_MEMORY_TO_LOAD_VIDEO, 1, 1, 0, out_of_video_memory_editor, NULL);
            memory_fail_reason = 1;
            return;
        }

        strncpy(vid_riff_ptr[edit_riff]->riff_name, name, 15);

        memoryusage = Get_alloc_percentage();
    }
    init_video_play(-1);
}

/*
================
Go_to_stills_ed
================
*/
void Go_to_stills_ed(BUTTON *btn)
{
    scePrintf("Go_to_stills_ed():Entry\n");

    if (video_edit_mode == 999 && LIB_VARS[current_library].library_mode != 1) {
        edit_param.cur_start_frame = 1;
        edit_param.cur_end_frame = 1;

        vid_riff_ptr[edit_riff]->start_frame = 0;
        vid_riff_ptr[edit_riff]->finish_frame = 0;

        vid_riff_ptr[edit_riff]->nr_frames = 0;
        if (new_riff || first_load == 0) {
            if (vid_riff_ptr[edit_riff]->video_index > 0) {
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets);
                }
            }
        }
        current_riff_pos = 0;
    }

    processing_riff = edit_riff;

    change_play_type(pause);

    wank_font_system = BF_IconGetSprite(icon_back_play_speed);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_pause);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_sixteenth);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_sixteenth);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_eighth);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_quarter);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_half);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_norm);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_twice);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_four_times);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_eight_times);
    wank_font_system->rgb.a = 0;

    wank_font_system = BF_IconGetSprite(icon_slide_marker[0]);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_slide_marker[1]);
    wank_font_system->rgb.a = 64;

    wank_font_system = BF_IconGetSprite(icon_backward);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_forward);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_once);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_ping_pong);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_loop);
    wank_font_system->rgb.a = 64;

    if (vid_riff_ptr[edit_riff]->alpha_mapped == 1) {
        BF_IconEditRGBA(icon_alpha_on, 0x80FFDF28);
        BF_IconEditRGBA(icon_alpha, 0x938718);
        BF_IconEditRGBA(icon_no_alpha, 0x80938718);
        BF_IconEditRGBA(icon_no_alpha_on, 0xFFDF28);
    } else {
        BF_IconEditRGBA(icon_alpha_on, 0xFFDF28);
        BF_IconEditRGBA(icon_alpha, 0x80938718);
        BF_IconEditRGBA(icon_no_alpha, 0x938718);
        BF_IconEditRGBA(icon_no_alpha_on, 0x80FFDF28);
    }

    if (keyboard_button_1) {
        Destroy_Button(keyboard_button_1);
    }
    if (keyboard_button_2) {
        Destroy_Button(keyboard_button_2);
    }
    keyboard_button_1 = NULL;
    keyboard_button_2 = NULL;

    vid_riff_ptr[edit_riff]->type = 0;
    video_edit_mode = 333;

    current_library = 4;

    if (LIB_VARS[current_library].library_mode != 1) {
        bass_button_click(NULL);
    }

    reset_undo_buffer();
    changes_made = 0;
}

/*
================
Go_to_video_ed
================
*/
void Go_to_video_ed(BUTTON *btn)
{
    scePrintf("Go_to_video_ed():Entry\n");

    if (video_edit_mode == 333 && LIB_VARS[current_library].library_mode != 1) {
        edit_param.cur_start_frame = 1;
        edit_param.cur_end_frame = 1;

        vid_riff_ptr[edit_riff]->start_frame = 0;
        vid_riff_ptr[edit_riff]->finish_frame = 0;

        vid_riff_ptr[edit_riff]->nr_frames = 0;
        if (new_riff || first_load == 0) {
            if (vid_riff_ptr[edit_riff]->video_index > 0) {
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets);
                }
            }
        }
        current_riff_pos = 0;
    }

    processing_riff = edit_riff;

    wank_font_system = BF_IconGetSprite(icon_back_play_speed);
    wank_font_system->rgb.a = 128;

    video_edit_mode = 999;
    if (keyboard_button_1) {
        Destroy_Button(keyboard_button_1);
    }
    if (keyboard_button_2) {
        Destroy_Button(keyboard_button_2);
    }
    keyboard_button_1 = NULL;
    keyboard_button_2 = NULL;

    current_library = 4;

    vid_riff_ptr[edit_riff]->type = 0;

    if (LIB_VARS[current_library].library_mode != 1) {
        rhythm_button_click(NULL);
    }
    change_play_type(norm);
    reset_undo_buffer();
    changes_made = 0;
}

/*
================
Go_to_text_ed
================
*/
void Go_to_text_ed(BUTTON *btn)
{
    scePrintf("Go_to_text_ed():Entry\n");

    if ((video_edit_mode == 999 || video_edit_mode == 333) && LIB_VARS[current_library].library_mode != 1) {
        edit_param.cur_start_frame = 1;
        edit_param.cur_end_frame = 1;

        vid_riff_ptr[edit_riff]->start_frame = 0;
        vid_riff_ptr[edit_riff]->finish_frame = 0;

        vid_riff_ptr[edit_riff]->nr_frames = 0;
        if (new_riff || first_load == 0) {
            if (vid_riff_ptr[edit_riff]->video_index > 0) {
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets);
                }
            }
        }
        current_riff_pos = 0;
    }

    processing_riff = edit_riff;

    video_edit_mode = 666;
    vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->height = 10;

    wank_font_system = BF_IconGetSprite(icon_back_play_speed);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_pause);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_sixteenth);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_sixteenth);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_eighth);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_quarter);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_half);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_norm);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_twice);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_four_times);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_eight_times);
    wank_font_system->rgb.a = 0;

    wank_font_system = BF_IconGetSprite(icon_slide_marker[0]);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_slide_marker[1]);
    wank_font_system->rgb.a = 64;

    wank_font_system = BF_IconGetSprite(icon_backward);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_forward);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_once);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_ping_pong);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_loop);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_alpha_on);
    wank_font_system->rgb.a = 0;
    wank_font_system = BF_IconGetSprite(icon_alpha);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_no_alpha);
    wank_font_system->rgb.a = 64;
    wank_font_system = BF_IconGetSprite(icon_no_alpha_on);
    wank_font_system->rgb.a = 64;

    vid_riff_ptr[edit_riff]->type = 2;

    keyboard_button_1 = Create_Button(x_off_top + 237, y_off_top + 157, video_width, video_height,
            bring_out_the_keyboard_for_text_editing, NULL, NULL, NULL, 1, bring_out_the_keyboard_for_text_editing,
            TOOL_TIP_0239);
    keyboard_button_2 = Create_Button(x_off_top + 485, y_off_top + 157, video_width, video_height,
            bring_out_the_keyboard_for_text_editing, NULL, NULL, NULL, 1, bring_out_the_keyboard_for_text_editing,
            TOOL_TIP_0240);

    current_library = 4;
    if (LIB_VARS[current_library].library_mode != 1) {
        vocals_button_click(NULL);
    }
    reset_undo_buffer();
    changes_made = 0;
}

/*
================
Save_riff_to_track

Copies the editor's riff to the one in the song, or to a new one
================
*/
void Save_riff_to_track(void)
{
    int new_riff_nr = -1;
    int type;
    int palette_index;

    if (new_riff) {
        if (text_riff) {
            type = 2;
            if (!strlen(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1)
                    && !strlen(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2)) {
                return;
            }
        } else {
            type = 0;
        }
        new_riff_nr = New_video_Riff(type);

        vid_riff_ptr[new_riff_nr]->length = vid_riff_ptr[edit_riff]->length;

        strcpy(vid_riff_ptr[new_riff_nr]->riff_name, vid_riff_ptr[edit_riff]->riff_name);
        strcpy(vid_riff_ptr[new_riff_nr]->filename, vid_riff_ptr[edit_riff]->filename);
        vid_riff_ptr[new_riff_nr]->effects_nr = 0;

        vid_edit_riff = new_riff_nr;
    } else if (new_riff == 0) {
        vid_riff_ptr[vid_edit_riff]->length = vid_riff_ptr[edit_riff]->length;
        strcpy(vid_riff_ptr[vid_edit_riff]->riff_name, vid_riff_ptr[edit_riff]->riff_name);
        strcpy(vid_riff_ptr[vid_edit_riff]->filename, vid_riff_ptr[edit_riff]->filename);
        vid_riff_ptr[vid_edit_riff]->effects_nr = 0;
    }
    if (text_riff == 0) {
        if (vid_riff_ptr[edit_riff]->nr_frames == 0) {
            video_user_riff_nr--;
            delete_video(vid_riff_ptr[edit_riff]->video_index, 0);

            video_set_to_default(vid_riff_ptr[edit_riff]);
            vid_riff_ptr[edit_riff]->nr_frames = 0;
            vid_riff_ptr[edit_riff]->start_frame = 0;
            vid_riff_ptr[edit_riff]->finish_frame = 0;
            init_video_play(-1);
            return;
        }

        if (vid_riff_ptr[vid_edit_riff]->video_text) {
            VT_Delete_text(vid_riff_ptr[vid_edit_riff]->video_text);
        }
        if (vid_riff_ptr[vid_edit_riff]->video_index == -1) {
            // nothing under this test in the release
        }

        vid_riff_ptr[vid_edit_riff]->alpha_mapped = vid_riff_ptr[edit_riff]->alpha_mapped;
        vid_riff_ptr[vid_edit_riff]->finish_frame = vid_riff_ptr[edit_riff]->finish_frame;
        vid_riff_ptr[vid_edit_riff]->start_frame = vid_riff_ptr[edit_riff]->start_frame;
        vid_riff_ptr[vid_edit_riff]->frame_kick = vid_riff_ptr[edit_riff]->frame_kick;
        strcpy(vid_riff_ptr[vid_edit_riff]->name, vid_riff_ptr[edit_riff]->name);
        vid_riff_ptr[vid_edit_riff]->nr_frames = vid_riff_ptr[edit_riff]->nr_frames;
        vid_riff_ptr[vid_edit_riff]->palette_id = vid_riff_ptr[edit_riff]->palette_id;
        vid_riff_ptr[vid_edit_riff]->play_kick = vid_riff_ptr[edit_riff]->play_kick;
        vid_riff_ptr[vid_edit_riff]->play_mode = vid_riff_ptr[edit_riff]->play_mode;
        vid_riff_ptr[vid_edit_riff]->play_style = vid_riff_ptr[edit_riff]->play_style;
        vid_riff_ptr[vid_edit_riff]->video_index = vid_riff_ptr[edit_riff]->video_index;
    } else if (text_riff) {
        if (!strlen(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1)
                && !strlen(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2)) {
            memset(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1, 0,
                    sizeof(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1));
            memset(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2, 0,
                    sizeof(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2));
            return;
        }

        vid_riff_ptr[vid_edit_riff]->video_index = -1;

        if (vid_riff_ptr[vid_edit_riff]->video_text == -1) {
            New_Text_data(vid_edit_riff);
        }

        memset(vid_text_ptr[vid_riff_ptr[vid_edit_riff]->video_text]->textline1, 0,
                sizeof(vid_text_ptr[vid_riff_ptr[vid_edit_riff]->video_text]->textline1));
        memset(vid_text_ptr[vid_riff_ptr[vid_edit_riff]->video_text]->textline2, 0,
                sizeof(vid_text_ptr[vid_riff_ptr[vid_edit_riff]->video_text]->textline2));

        vid_text_ptr[vid_riff_ptr[vid_edit_riff]->video_text]->height =
                vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->height;

        strcpy(vid_text_ptr[vid_riff_ptr[vid_edit_riff]->video_text]->textline1,
                vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1);
        strcpy(vid_text_ptr[vid_riff_ptr[vid_edit_riff]->video_text]->textline2,
                vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2);
        memset(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1, 0,
                sizeof(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1));
        memset(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2, 0,
                sizeof(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2));
    }

    add_item_to_palette(video_palette, vid_riff_ptr[edit_riff]->name,
            (void *) vid_riff_ptr[vid_edit_riff]->video_index);

    if (new_riff) {
        paste_video_riff_in_track(vid_edit_riff, vid_edit_row, vid_edit_column);
    }

    update_grid(song_grid);
    update_grid(video_grid);

    palette_index = find_palette_item(Video_riff_palette, (void *) vid_edit_riff);

    if (palette_index != -1) {
        strcpy(Video_riff_palette->items[palette_index].name, vid_riff_ptr[edit_riff]->riff_name);
    }

    add_item_to_palette(Video_riff_palette, vid_riff_ptr[vid_edit_riff]->riff_name, (void *) vid_edit_riff);

    if (vid_riff_ptr[vid_edit_riff]->start_frame >= 2
            || vid_riff_ptr[vid_edit_riff]->finish_frame != vid_riff_ptr[vid_edit_riff]->nr_frames) {
        VS_trim_video(vid_edit_riff, 1);
    }

    video_set_to_default(vid_riff_ptr[edit_riff]);

    vid_riff_ptr[edit_riff]->nr_frames = 0;
    vid_riff_ptr[edit_riff]->start_frame = 0;
    vid_riff_ptr[edit_riff]->finish_frame = 0;

    video_paste_riff = vid_edit_riff;
    init_video_play(-1);
    video_edit_mode = 111;
}

/*
================
Setup_edit_riff

Copies a riff to the editor's riff. With riff_nr 0 it starts a new one
================
*/
void Setup_edit_riff(int riff_nr, int row, int column)
{
    if (riff_nr == 0) {
        new_riff = 1;

        vid_riff_ptr[edit_riff]->track_id = 0;
        vid_riff_ptr[edit_riff]->type = 0;
        vid_riff_ptr[edit_riff]->colour_index = 0;

        memset(vid_riff_ptr[edit_riff]->riff_name, 0, sizeof(vid_riff_ptr[edit_riff]->riff_name));
        memset(vid_riff_ptr[edit_riff]->filename, 0, sizeof(vid_riff_ptr[edit_riff]->filename));

        vid_riff_ptr[edit_riff]->effects_nr = 0;

        sprintf(vid_riff_ptr[edit_riff]->riff_name, "Video %03d", video_user_riff_nr++);

        video_set_to_default(vid_riff_ptr[edit_riff]);
        scePrintf("column = %d \n", column);
        Go_to_video_ed(NULL);
        vid_riff_ptr[edit_riff]->video_index = New_Video_data(edit_riff);
        vid_riff_ptr[edit_riff]->alpha_mapped = 1;
        vid_riff_ptr[edit_riff]->length = 1;
        if (column == 0) {
            vid_riff_ptr[edit_riff]->alpha_mapped = 0;
        }

        first_load = 1;
        memoryusage = 0;
        text_riff = 0;
    } else {
        video_paste_riff = riff_nr;
        new_riff = 0;
        vid_riff_ptr[edit_riff]->track_id = vid_riff_ptr[riff_nr]->track_id;
        vid_riff_ptr[edit_riff]->type = vid_riff_ptr[riff_nr]->type;
        vid_riff_ptr[edit_riff]->colour_index = vid_riff_ptr[riff_nr]->colour_index;
        vid_riff_ptr[edit_riff]->length = vid_riff_ptr[riff_nr]->length;

        memset(vid_riff_ptr[edit_riff]->riff_name, 0, sizeof(vid_riff_ptr[edit_riff]->riff_name));
        memset(vid_riff_ptr[edit_riff]->filename, 0, sizeof(vid_riff_ptr[edit_riff]->filename));

        strcpy(vid_riff_ptr[edit_riff]->riff_name, vid_riff_ptr[riff_nr]->riff_name);
        strcpy(vid_riff_ptr[edit_riff]->filename, vid_riff_ptr[riff_nr]->filename);

        vid_riff_ptr[edit_riff]->effects_nr = 0;

        if (vid_riff_ptr[riff_nr]->video_index > 0) {
            vid_riff_ptr[edit_riff]->alpha_mapped = vid_riff_ptr[riff_nr]->alpha_mapped;
            vid_riff_ptr[edit_riff]->finish_frame = vid_riff_ptr[riff_nr]->finish_frame;
            vid_riff_ptr[edit_riff]->start_frame = vid_riff_ptr[riff_nr]->start_frame;
            vid_riff_ptr[edit_riff]->frame_kick = vid_riff_ptr[riff_nr]->frame_kick;
            strcpy(vid_riff_ptr[edit_riff]->name, vid_riff_ptr[riff_nr]->name);
            vid_riff_ptr[edit_riff]->nr_frames = vid_riff_ptr[riff_nr]->nr_frames;
            vid_riff_ptr[edit_riff]->palette_id = vid_riff_ptr[riff_nr]->palette_id;
            vid_riff_ptr[edit_riff]->play_kick = vid_riff_ptr[riff_nr]->play_kick;
            vid_riff_ptr[edit_riff]->play_mode = vid_riff_ptr[riff_nr]->play_mode;
            vid_riff_ptr[edit_riff]->play_style = vid_riff_ptr[riff_nr]->play_style;
            vid_riff_ptr[edit_riff]->video_index = vid_riff_ptr[riff_nr]->video_index;
            first_load = 1;
            text_riff = 0;

            if (vid_riff_ptr[riff_nr]->nr_frames == 1) {
                Go_to_stills_ed(NULL);
            } else {
                Go_to_video_ed(NULL);
            }
            vid_riff_ptr[edit_riff]->play_kick = vid_riff_ptr[riff_nr]->play_kick;
            vid_riff_ptr[edit_riff]->play_mode = vid_riff_ptr[riff_nr]->play_mode;
            vid_riff_ptr[edit_riff]->play_style = vid_riff_ptr[riff_nr]->play_style;
            vid_riff_ptr[edit_riff]->frame_kick = vid_riff_ptr[riff_nr]->frame_kick;

            switch (vid_riff_ptr[edit_riff]->frame_kick) {
            case 1:
                change_play_type(pause);
                break;
            case 2:
                change_play_type(sixteenth);
                break;
            case 3:
                change_play_type(eighth);
                break;
            case 4:
                change_play_type(quarter);
                break;
            case 5:
                change_play_type(half);
                break;
            case 6:
                change_play_type(norm);
                break;
            case 7:
                change_play_type(twice);
                break;
            case 8:
                change_play_type(four_times);
                break;
            case 9:
                change_play_type(eight_times);
                break;
            }
        } else if (vid_riff_ptr[riff_nr]->video_text > -1) {
            Go_to_text_ed(NULL);
            vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->height =
                    vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->height;

            memset(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1, 0,
                    sizeof(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1));
            memset(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2, 0,
                    sizeof(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2));

            strcpy(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1,
                    vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->textline1);
            strcpy(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2,
                    vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->textline2);
        }
        memoryusage = Get_alloc_percentage();
    }

    vid_edit_riff = riff_nr;
    vid_edit_row = row;
    find_video_riff_head(&vid_edit_row, column);
    vid_edit_column = column;

    set_scroll_name(vid_riff_ptr[edit_riff]->riff_name);

    init_video_play(-1);

    changes_made = 0;
}

/*
================
setup_sprite

Here w is the right edge, not the width
================
*/
void setup_sprite(int index, int x, int y, int z, int w, int h, int r, int g, int b)
{
    edit_sprites->sprite_set->sprite_list[index].xyz1.x = (x << 4) + 27648;
    edit_sprites->sprite_set->sprite_list[index].xyz2.x = (w << 4) + 27648;
    edit_sprites->sprite_set->sprite_list[index].xyz1.y = (y << 4) + 28672;
    edit_sprites->sprite_set->sprite_list[index].xyz2.y = ((y + h) << 4) + 28672;
    edit_sprites->sprite_set->sprite_list[index].xyz1.z = z;
    edit_sprites->sprite_set->sprite_list[index].xyz2.z = z;

    edit_sprites->sprite_set->sprite_list[index].rgb.r = r;
    edit_sprites->sprite_set->sprite_list[index].rgb.g = g;
    edit_sprites->sprite_set->sprite_list[index].rgb.b = b;
    edit_sprites->sprite_set->sprite_list[index].rgb.a = 128;
}

/*
================
setup_line_markers
================
*/
void setup_line_markers(int index, int x, int y, int z, int w, int h, int r, int g, int b)
{
    fourth_markers->line_set->line_list[index].xyz1.x = (x << 4) + 27648;
    fourth_markers->line_set->line_list[index].xyz2.x = ((x + w) << 4) + 27648;
    fourth_markers->line_set->line_list[index].xyz1.y = (y << 4) + 28672;
    fourth_markers->line_set->line_list[index].xyz2.y = ((y + h) << 4) + 28672;
    fourth_markers->line_set->line_list[index].xyz1.z = z;
    fourth_markers->line_set->line_list[index].xyz2.z = z;

    fourth_markers->line_set->line_list[index].rgb.r = r;
    fourth_markers->line_set->line_list[index].rgb.g = g;
    fourth_markers->line_set->line_list[index].rgb.b = b;
    fourth_markers->line_set->line_list[index].rgb.a = 128;
}

int last_pos = -1;

/*
================
workout_riff_pos

Goes on by one bar when the time has come, and lets the block of this bar shine
================
*/
void workout_riff_pos(void)
{
    int i;
    float icon_flash;
    int r;
    int g;
    int b;

    icon_flasher += DEG2RAD(360.0f) / 25.0f;
    icon_flash = sinf(icon_flasher) * 64.0f + 255.0f;

    if (last_pos != counters[9]) {
        last_pos = counters[9];
        current_riff_pos++;

        if (current_riff_pos >= vid_riff_ptr[edit_riff]->length) {
            current_riff_pos = 0;
            init_video_play(-1);
        }
    }

    r = 24;
    g = 135;
    b = 147;

    for (i = 0; i < 16; i++) {
        if (i == current_riff_pos) {
            BF_IconEditRGBA(icon_riff_block_filled[i], (int) icon_flash | 0x80000000);
        } else if (i < vid_riff_ptr[edit_riff]->length) {
            BF_IconEditRGBA(icon_riff_block_filled[i], 0x80FFDF28);
        }
    }
}

/*
================
work_out_gauge_length

Shows as a bar how long the film plays, beside the 16 blocks for the riff's length
================
*/
void work_out_gauge_length(int x, int y)
{
    int gauge_length = 0;
    float beats_per_bar = 0.0f;
    int frames_per_second;
    float time_beat;
    float time_per_pixel;
    int nr_frames;

    beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;

    time_beat = beats_per_bar / (PS_get_current_bpm() / 60.0f);

    if (vid_riff_ptr[edit_riff]->frame_kick == 1) {
        frames_per_second = 0;
    }
    if (vid_riff_ptr[edit_riff]->frame_kick == 2) {
        frames_per_second = 1;
    }
    if (vid_riff_ptr[edit_riff]->frame_kick == 3) {
        frames_per_second = 3;
    }
    if (vid_riff_ptr[edit_riff]->frame_kick == 4) {
        frames_per_second = 6;
    }
    if (vid_riff_ptr[edit_riff]->frame_kick == 5) {
        frames_per_second = 12;
    }
    if (vid_riff_ptr[edit_riff]->frame_kick == 6) {
        frames_per_second = 25;
    }
    if (vid_riff_ptr[edit_riff]->frame_kick == 7) {
        frames_per_second = 50;
    }
    if (vid_riff_ptr[edit_riff]->frame_kick == 8) {
        frames_per_second = 100;
    }
    if (vid_riff_ptr[edit_riff]->frame_kick == 9) {
        frames_per_second = 200;
    }

    nr_frames = vid_riff_ptr[edit_riff]->finish_frame - vid_riff_ptr[edit_riff]->start_frame;
    time_per_pixel = time_beat * 16.0f / 176.0f;

    gauge_length = (int) (nr_frames / (frames_per_second * time_per_pixel));
    gauge_length += 446;

    if (gauge_length < 446) {
        gauge_length = 446;
    }
    if (gauge_length >= 621) {
        gauge_length = 620;
    }
    setup_sprite(2, x + 446, y + 381, 2610, gauge_length, 3, 255, 255, 255);
}

/*
================
riff_name_accept
================
*/
void riff_name_accept(char *the_text)
{
    scePrintf("The text was confirmed as %s\n", the_text);
    strcpy(vid_riff_ptr[edit_riff]->riff_name, the_text);
}

/*
================
rename_video_riff
================
*/
void rename_video_riff(BUTTON *btn)
{
    changes_made = 1;
    qwerty_slide_out();
    qwerty_set_text(vid_riff_ptr[edit_riff]->riff_name);
    qwerty_set_confirm_callback(riff_name_accept);
    qwerty_set_max_chars(16);
}

int video_to_delete = 0;

/*
================
video_palette_delete_cancel
================
*/
void video_palette_delete_cancel(void)
{
    *controller1.OFFcancel_btn = 0;
}

int palette_ind = 0;

/*
================
video_palette_delete_ok

Deletes a film and all riffs that show it
================
*/
void video_palette_delete_ok(void)
{
    int i;
    int column;
    int row;
    int riff_nr;

    riff_nr = -1;

    changes_made = 1;

    edit_param.cur_end_frame = -1;
    edit_param.cur_start_frame = -1;
    edit_param.current_play_icon = -1;
    edit_param.visible_layers[0] = 0;
    edit_param.visible_layers[1] = 0;
    edit_param.visible_layers[2] = 0;
    edit_param.visible_layers[3] = 0;
    edit_param.visible_layers[4] = 0;
    current_riff_pos = -1;
    last_pos = -1;

    for (i = 0; i < 1023; i++) {
        if (vid_riff_ptr[i]) {
            if (vid_riff_ptr[i]->type == 0) {
                if (vid_riff_ptr[i]->video_index == video_to_delete) {
                    for (column = 0; column < 4; column++) {
                        for (row = 0; row < 999; row++) {
                            riff_nr = video_data.Video_tracks[column].video_riff[row] & ~0xC000;
                            if (riff_nr == i) {
                                delete_video_riff_from_track(row, column);
                            }
                        }
                    }
                    remove_item_from_palette(Video_riff_palette, vid_riff_ptr[i]->palette_id);
                    delete_video_riff(i, 0);
                }
            }
        }
    }

    if (vid_riff_ptr[edit_riff]->video_index == video_to_delete) {
        vid_riff_ptr[edit_riff]->nr_frames = 0;
        vid_riff_ptr[edit_riff]->start_frame = 0;
        vid_riff_ptr[edit_riff]->finish_frame = 0;
    }
    delete_video(video_to_delete, 0);

    remove_item_from_palette(video_palette, palette_ind);

    *controller1.OFFaccept_btn = 0;
    init_video_play(-1);
    reset_undo_buffer();
}

/*
================
video_palette_delete
================
*/
void video_palette_delete(char *name, PALETTE *palette, int palette_index)
{
    video_to_delete = (int) palette->items[palette_index].data;
    palette_ind = palette_index;

    video_message = Create_Message2(0, DELETE_VIDEO_ARE_YOU_SURE, 1, 1, 1, video_palette_delete_ok,
            video_palette_delete_cancel);
}

/*
================
video_palette_click_action
================
*/
void video_palette_click_action(char *name, PALETTE *palette, int palette_index)
{
    scePrintf("PALETTE CLICK name = %s index = %d \n", name, palette_index);

    changes_made = 1;

    vid_riff_ptr[edit_riff]->video_index = (int) palette->items[palette_index].data;
    vid_riff_ptr[edit_riff]->nr_frames = movies[vid_riff_ptr[edit_riff]->video_index]->video.nr_frames;

    if (vid_riff_ptr[edit_riff]->nr_frames == 1) {
        Go_to_stills_ed(NULL);
    } else {
        Go_to_video_ed(NULL);
    }
    vid_riff_ptr[edit_riff]->video_index = (int) palette->items[palette_index].data;
    vid_riff_ptr[edit_riff]->nr_frames = movies[vid_riff_ptr[edit_riff]->video_index]->video.nr_frames;
    vid_riff_ptr[edit_riff]->play_kick = 10000;
    vid_riff_ptr[edit_riff]->cur_frame = vid_riff_ptr[edit_riff]->nr_frames;
    vid_riff_ptr[edit_riff]->start_frame = 0;
    vid_riff_ptr[edit_riff]->finish_frame = vid_riff_ptr[edit_riff]->nr_frames;
    strcpy(vid_riff_ptr[edit_riff]->filename, movies[vid_riff_ptr[edit_riff]->video_index]->file_name);

    current_riff_pos = 0;
    init_video_play(-1);
}

/*
================
video_library_click_accept
================
*/
void video_library_click_accept(void)
{
    scePrintf("CROSS CLICK ON LIBRARY\n");
}

/*
================
video_palette_click_accept
================
*/
void video_palette_click_accept(void)
{
    scePrintf("CROSS CLICK ON PALETTE\n");
}

/*
================
Frame_start_end_change_over_picture

Left and right on the first or last picture move the film's start or end, faster and faster
================
*/
void Frame_start_end_change_over_picture(void)
{
    static int laststart;
    static float start_frame;
    static float accel = 0.05f;

    if (IsQwertyActive()) {
        return;
    }

    if (pointer.x >> 4 > x_off_top + 237) {
        if (pointer.x >> 4 < x_off_top + 237 + video_width) {
            if (pointer.y >> 4 > y_off_top + 157 && pointer.y >> 4 < y_off_top + 157 + video_height) {
                if (controller1.ONRight && vid_riff_ptr[edit_riff]->start_frame
                        < vid_riff_ptr[edit_riff]->finish_frame) {
                    vid_riff_ptr[edit_riff]->start_frame++;
                    comms_play_vag(1);
                    laststart = (int) start_frame;
                    start_frame = vid_riff_ptr[edit_riff]->start_frame;
                    accel = 0.05f;
                    changes_made = 1;
                }

                if (controller1.Right && vid_riff_ptr[edit_riff]->start_frame < vid_riff_ptr[edit_riff]->finish_frame) {
                    start_frame = accel > 1.0f ? start_frame + 1.0f : start_frame + accel;
                    vid_riff_ptr[edit_riff]->start_frame = (int) start_frame;

                    if (laststart != vid_riff_ptr[edit_riff]->start_frame) {
                        comms_play_vag(1);
                        laststart = (int) start_frame;
                    }
                    accel += 0.005;
                    changes_made = 1;
                }

                if (controller1.ONLeft) {
                    start_frame = vid_riff_ptr[edit_riff]->start_frame;
                    laststart = (int) start_frame;
                    accel = 0.05f;
                    changes_made = 1;
                }

                if (controller1.Left && vid_riff_ptr[edit_riff]->start_frame > 0) {
                    start_frame = accel > 1.0f ? start_frame - 1.0f : start_frame - accel;
                    vid_riff_ptr[edit_riff]->start_frame = (int) start_frame;

                    if (laststart != vid_riff_ptr[edit_riff]->start_frame) {
                        comms_play_vag(1);
                        laststart = (int) start_frame;
                    }
                    changes_made = 1;
                    accel += 0.005;
                }
            }
        }
    }

    if (pointer.x >> 4 > x_off_top + 485) {
        if (pointer.x >> 4 < x_off_top + 485 + video_width) {
            if (pointer.y >> 4 > y_off_top + 157 && pointer.y >> 4 < y_off_top + 157 + video_height) {
                if (controller1.ONRight && vid_riff_ptr[edit_riff]->finish_frame
                        < vid_riff_ptr[edit_riff]->nr_frames - 1) {
                    vid_riff_ptr[edit_riff]->finish_frame++;
                    comms_play_vag(1);
                    laststart = (int) start_frame;
                    start_frame = vid_riff_ptr[edit_riff]->finish_frame;
                    accel = 0.05f;
                    changes_made = 1;
                }

                if (controller1.Right && vid_riff_ptr[edit_riff]->finish_frame
                        < vid_riff_ptr[edit_riff]->nr_frames - 1) {
                    start_frame = accel > 1.0f ? start_frame + 1.0f : start_frame + accel;
                    vid_riff_ptr[edit_riff]->finish_frame = (int) start_frame;

                    if (laststart != vid_riff_ptr[edit_riff]->finish_frame) {
                        comms_play_vag(1);
                        laststart = (int) start_frame;
                    }
                    accel += 0.005;
                    changes_made = 1;
                }

                if (controller1.ONLeft) {
                    start_frame = vid_riff_ptr[edit_riff]->finish_frame;
                    laststart = (int) start_frame;
                    accel = 0.05f;
                    changes_made = 1;
                }

                if (controller1.Left && vid_riff_ptr[edit_riff]->finish_frame > vid_riff_ptr[edit_riff]->start_frame) {
                    start_frame = accel > 1.0f ? start_frame - 1.0f : start_frame - accel;
                    vid_riff_ptr[edit_riff]->finish_frame = (int) start_frame;

                    if (laststart != vid_riff_ptr[edit_riff]->finish_frame) {
                        comms_play_vag(1);
                        laststart = (int) start_frame;
                    }
                    changes_made = 1;
                    accel += 0.005;
                }
            }
        }
    }
}

int testtime = 1;

/*
================
Draw_Start_and_End_Frames
================
*/
void Draw_Start_and_End_Frames(void)
{
    if (vid_riff_ptr[edit_riff]->nr_frames && vid_riff_ptr[edit_riff]->decoded == 1) {
        processing_riff = edit_riff;
        DecodeMovieToMem(vid_riff_ptr[edit_riff], &movies[vid_riff_ptr[edit_riff]->video_index]->video, 1,
                vid_riff_ptr[edit_riff]->start_frame, 0);
        load_IPU_Image(RGBpath);
        SYNC_PATH("video_ed.c", 1835);
        Video_frame_sprite(0x3100, video_start_frame_x + x_off_top, video_start_frame_y + y_off_top, video_width,
                video_height, 1800);

        DecodeMovieToMem(vid_riff_ptr[edit_riff], &movies[vid_riff_ptr[edit_riff]->video_index]->video, 1,
                vid_riff_ptr[edit_riff]->finish_frame, 0);
        load_IPU_Image(RGBpath);
        SYNC_PATH("video_ed.c", 1841);
        Video_frame_sprite(0x3100, video_end_frame_x + x_off_top, video_end_frame_y + y_off_top, video_width,
                video_height, 1800);
    }
}

/*
================
change_play_mode
================
*/
void change_play_mode(BUTTON *btn)
{
    changes_made = 1;
    if (btn == once) {
        vid_riff_ptr[edit_riff]->play_style = 3;
    }
    if (btn == ping_pong) {
        vid_riff_ptr[edit_riff]->play_style = 4;
    }

    if (btn == loop) {
        vid_riff_ptr[edit_riff]->play_style = 5;
    }

    if (vid_riff_ptr[edit_riff]->play_mode == 1) {
        vid_riff_ptr[edit_riff]->curr_play_method = 1;
    } else if (vid_riff_ptr[edit_riff]->play_mode == 2) {
        vid_riff_ptr[edit_riff]->curr_play_method = 0;
    }
    init_video_play(-1);
}

/*
================
display_video_ed_text
================
*/
void display_video_ed_text(void)
{
    char s[32];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int width;

    sprintf(s, "%s :  ", language[FRAME].string);
    width = BF_FntWidth(s, FONT_SIZE_NORM, 2);

    sprintf(s, "%s :  ", language[FRAME].string);
    BF_FntPrint(s, video_start_frame_text_x, video_start_frame_text_y + y_off_top, 1800, 0x80FFDF28, FONT_SIZE_NORM);

    sprintf(s, "%d", vid_riff_ptr[edit_riff]->start_frame + 1);
    BF_FntPrint(s, video_start_frame_text_x + x_off_top + width, video_start_frame_text_y + y_off_top, 1800, 0x80FFDF28,
            FONT_SIZE_NORM);

    sprintf(s, "%s :  ", language[FRAME].string);
    BF_FntPrint(s, video_end_frame_text_x, video_end_frame_text_y + y_off_top, 1800, 0x80FFDF28, FONT_SIZE_NORM);

    sprintf(s, "%d", vid_riff_ptr[edit_riff]->finish_frame + 1);
    BF_FntPrint(s, video_end_frame_text_x + x_off_top + width, video_end_frame_text_y + y_off_top, 1800, 0x80FFDF28,
            FONT_SIZE_NORM);

    sprintf(s, "%s", language[FRAMES].string);
    BF_FntPrint(s, x_off_bottom + 463, y_off_bottom + 415, 2600, 0x80FFDF28, FONT_SIZE_NORM);
    sprintf(s, "%d", vid_riff_ptr[edit_riff]->finish_frame - vid_riff_ptr[edit_riff]->start_frame + 1);
    BF_FntPrint(s, x_off_bottom + 550, y_off_bottom + 415, 2600, 0x80FFDF28, FONT_SIZE_NORM);

    sprintf(s, "%s", language[DURATION].string);
    BF_FntPrint(s, x_off_bottom + 463, y_off_bottom + 430, 2600, 0x80FFDF28, FONT_SIZE_NORM);
    sprintf(s, "%.2f sec", (vid_riff_ptr[edit_riff]->finish_frame - vid_riff_ptr[edit_riff]->start_frame) / 25.0f);
    BF_FntPrint(s, x_off_bottom + 550, y_off_bottom + 430, 2600, 0x80FFDF28, FONT_SIZE_NORM);

    sprintf(s, "%s", language[MEMORY].string);
    BF_FntPrint(s, x_off_bottom + 463, y_off_bottom + 445, 2600, 0x80FFDF28, FONT_SIZE_NORM);

    sprintf(s, "%d%%", memoryusage);
    BF_FntPrint(s, x_off_bottom + 550, y_off_bottom + 445, 2600, 0x80FFDF28, FONT_SIZE_NORM);
}

/*
================
set_alpha_mode
================
*/
void set_alpha_mode(BUTTON *btn)
{
    changes_made = 1;
    if (btn == alpha) {
        vid_riff_ptr[edit_riff]->alpha_mapped = 1;
        vid_riff_ptr[edit_riff]->play_kick = 10000;
        vid_riff_ptr[edit_riff]->cur_frame = vid_riff_ptr[edit_riff]->nr_frames - 1;

        BF_IconEditRGBA(icon_alpha_on, 0x80FFDF28);
        BF_IconEditRGBA(icon_alpha, 0x938718);
        BF_IconEditRGBA(icon_no_alpha, 0x80938718);
        BF_IconEditRGBA(icon_no_alpha_on, 0xFFDF28);
    } else if (btn == no_alpha) {
        vid_riff_ptr[edit_riff]->alpha_mapped = 0;
        vid_riff_ptr[edit_riff]->play_kick = 10000;
        vid_riff_ptr[edit_riff]->cur_frame = vid_riff_ptr[edit_riff]->nr_frames - 1;

        BF_IconEditRGBA(icon_alpha_on, 0xFFDF28);
        BF_IconEditRGBA(icon_alpha, 0x80938718);
        BF_IconEditRGBA(icon_no_alpha, 0x938718);
        BF_IconEditRGBA(icon_no_alpha_on, 0x80FFDF28);
    }
    init_video_play(-1);
}

/*
================
change_play_direction
================
*/
void change_play_direction(BUTTON *btn)
{
    changes_made = 1;
    if (btn == backward) {
        vid_riff_ptr[edit_riff]->play_mode = 1;
        vid_riff_ptr[edit_riff]->curr_play_method = 1;
    }
    if (btn == forward) {
        vid_riff_ptr[edit_riff]->play_mode = 2;
        vid_riff_ptr[edit_riff]->curr_play_method = 0;
    }
    init_video_play(-1);
}

/*
================
set_riff_length
================
*/
void set_riff_length(BUTTON *btn)
{
    int i;
    int alpha_d = 128;
    char able = 0;

    changes_made = 1;

    current_riff_pos = 0;

    for (i = 0; i < vid_riff_max_length; i++) {
        if (btn == riff_block_blank[i]) {
            vid_riff_ptr[edit_riff]->length = i + 1;
            alpha_d = 0;
            able = 1;
        }
        BF_IconEditRGBA(icon_riff_block_filled[i], (alpha_d << 24) | 0xFFDF28);
    }
    init_video_play(-1);

    if (able == 0) {
        comms_play_vag(0);
    }
}

/*
================
set_visible_layer
================
*/
void set_visible_layer(BUTTON *btn)
{
    changes_made = 1;

    if (btn == layer_toggle_1 && vid_edit_column) {
        edit_param.visible_layers[0] = ~edit_param.visible_layers[0];
        video_data.Video_tracks[0].mute = ~video_data.Video_tracks[0].mute;
    }
    if (btn == layer_toggle_2 && vid_edit_column != 1) {
        edit_param.visible_layers[1] = ~edit_param.visible_layers[1];
        video_data.Video_tracks[1].mute = ~video_data.Video_tracks[1].mute;
    }
    if (btn == layer_toggle_3 && vid_edit_column != 2) {
        edit_param.visible_layers[2] = ~edit_param.visible_layers[2];
        video_data.Video_tracks[2].mute = ~video_data.Video_tracks[2].mute;
    }
    if (btn == layer_toggle_4 && vid_edit_column != 3) {
        edit_param.visible_layers[3] = ~edit_param.visible_layers[3];
        video_data.Video_tracks[3].mute = ~video_data.Video_tracks[3].mute;
    }
    if (btn == layer_toggle_e && vid_edit_column != 4) {
        edit_param.visible_layers[4] = ~edit_param.visible_layers[4];
        video_data.Video_tracks[4].mute = ~video_data.Video_tracks[4].mute;
    }
    init_video_play(-1);
}

/*
================
process_vedit_buttons
================
*/
void process_vedit_buttons(void)
{
    int i;

    if (IsQwertyActive()) {
        return;
    }
    if (LIB_VARS[current_library].library_mode != 1) {
        Process_Button(stills_ed_btn);
        Process_Button(video_ed_btn);
        Process_Button(text_ed_btn);
    }

    Process_Button(pause);
    Process_Button(sixteenth);
    Process_Button(eighth);
    Process_Button(quarter);
    Process_Button(half);
    Process_Button(norm);
    Process_Button(twice);
    Process_Button(four_times);
    Process_Button(eight_times);

    for (i = 0; i < 16; i++) {
        Process_Button(riff_block_blank[i]);
    }
    for (i = 0; i < 2; i++) {
        Process_Button(slide_marker[i]);
    }
    if (vid_edit_column) {
        Process_Button(layer_toggle_1);
    }
    if (vid_edit_column != 1) {
        Process_Button(layer_toggle_2);
    }
    if (vid_edit_column != 2) {
        Process_Button(layer_toggle_3);
    }
    if (vid_edit_column != 3) {
        Process_Button(layer_toggle_4);
    }
    Process_Button(layer_toggle_e);
    Process_Button(backward);
    Process_Button(forward);
    Process_Button(once);
    Process_Button(ping_pong);
    Process_Button(loop);
    Process_Button(alpha);
    Process_Button(no_alpha);
    Process_Button(fullscrn_preview_btn);
}

/*
================
setup_icon

Shows an icon, and makes a button for it if btn isn't NULL
================
*/
int setup_icon(int index, int x, int y, int z, int w, int h, unsigned char r, unsigned char g, unsigned char b,
        int alpha_d, int flip, BUTTON **btn, void (*on_click)(), int tool_tip)
{
    int w1;
    int h1;
    int icon_ind;

    icon_ind = BF_IconPrint(index, x, y, z, r | (g << 8) | (b << 16) | (alpha_d << 24), flip);

    if (btn) {
        BF_IconGetSize(index, &w1, &h1);
        *btn = Create_Button(x, y, w1, h1, on_click, NULL, NULL, NULL, 1, NULL, tool_tip);
    }

    return icon_ind;
}

/*
================
videoedit_can_close
================
*/
int videoedit_can_close(void)
{
    return 1;
}

/*
================
videoedit_close
================
*/
int videoedit_close(void)
{
    int i;

    preview_x = 203;
    preview_y = 402;

    Button_Reset_Last();

    Destroy_Button(fullscrn_preview_btn);
    fullscrn_preview_btn = NULL;
    Destroy_Button(stills_ed_btn);
    stills_ed_btn = NULL;
    Destroy_Button(video_ed_btn);
    video_ed_btn = NULL;
    Destroy_Button(text_ed_btn);
    text_ed_btn = NULL;
    Destroy_Button(pause);
    pause = NULL;
    Destroy_Button(sixteenth);
    sixteenth = NULL;
    Destroy_Button(eighth);
    eighth = NULL;
    Destroy_Button(quarter);
    quarter = NULL;
    Destroy_Button(half);
    half = NULL;
    Destroy_Button(norm);
    norm = NULL;
    Destroy_Button(twice);
    twice = NULL;
    Destroy_Button(four_times);
    four_times = NULL;
    Destroy_Button(eight_times);
    eight_times = NULL;

    for (i = 0; i < 16; i++) {
        Destroy_Button(riff_block_blank[i]);
        riff_block_blank[i] = NULL;
    }
    for (i = 0; i < 2; i++) {
        Destroy_Button(slide_marker[i]);
        slide_marker[i] = NULL;
    }
    Destroy_Button(layer_toggle_1);
    layer_toggle_1 = NULL;
    Destroy_Button(layer_toggle_2);
    layer_toggle_2 = NULL;
    Destroy_Button(layer_toggle_3);
    layer_toggle_3 = NULL;
    Destroy_Button(layer_toggle_4);
    layer_toggle_4 = NULL;
    Destroy_Button(layer_toggle_e);
    layer_toggle_e = NULL;
    Destroy_Button(backward);
    backward = NULL;
    Destroy_Button(forward);
    forward = NULL;
    Destroy_Button(once);
    once = NULL;
    Destroy_Button(ping_pong);
    ping_pong = NULL;
    Destroy_Button(loop);
    loop = NULL;
    Destroy_Button(alpha);
    alpha = NULL;
    Destroy_Button(no_alpha);
    no_alpha = NULL;

    BF_IconUnPrint(&icon_riffgauge_left);
    for (i = 0; i < 15; i++) {
        BF_IconUnPrint(&icon_riffgauge_middle[i]);
    }
    BF_IconUnPrint(&icon_riffgauge_right);

    BF_IconUnPrint(&icon_back_play_speed);

    BF_IconUnPrint(&icon_s_border_top_L);
    BF_IconUnPrint(&icon_s_border_top_R);
    BF_IconUnPrint(&icon_s_border_bottom_L);
    BF_IconUnPrint(&icon_s_border_bottom_R);

    BF_IconUnPrint(&icon_e_border_top_L);
    BF_IconUnPrint(&icon_e_border_top_R);
    BF_IconUnPrint(&icon_e_border_bottom_L);
    BF_IconUnPrint(&icon_e_border_bottom_R);

    BF_IconUnPrint(&icon_pause);
    BF_IconUnPrint(&icon_sixteenth);
    BF_IconUnPrint(&icon_eighth);
    BF_IconUnPrint(&icon_quarter);
    BF_IconUnPrint(&icon_half);
    BF_IconUnPrint(&icon_norm);
    BF_IconUnPrint(&icon_twice);
    BF_IconUnPrint(&icon_four_times);
    BF_IconUnPrint(&icon_eight_times);
    BF_IconUnPrint(&icon_backward);
    BF_IconUnPrint(&icon_forward);
    BF_IconUnPrint(&icon_once);
    BF_IconUnPrint(&icon_ping_pong);
    BF_IconUnPrint(&icon_loop);
    BF_IconUnPrint(&icon_alpha_on);
    BF_IconUnPrint(&icon_alpha);
    BF_IconUnPrint(&icon_no_alpha);
    BF_IconUnPrint(&icon_no_alpha_on);

    for (i = 0; i < 16; i++) {
        BF_IconUnPrint(&icon_riff_block_blank[i]);
    }

    for (i = 0; i < 2; i++) {
        BF_IconUnPrint(&icon_slide_marker[i]);
    }

    BF_IconUnPrint(&icon_layer_toggle_1);
    BF_IconUnPrint(&icon_layer_toggle_2);
    BF_IconUnPrint(&icon_layer_toggle_3);
    BF_IconUnPrint(&icon_layer_toggle_4);
    BF_IconUnPrint(&icon_layer_toggle_e);

    for (i = 0; i < 16; i++) {
        BF_IconUnPrint(&icon_riff_block_filled[i]);
    }

    BF_IconUnPrint(&icon_wire_corner_TL);
    BF_IconUnPrint(&icon_wire_corner_TR);
    BF_IconUnPrint(&icon_wire_corner_BL);
    BF_IconUnPrint(&icon_wire_corner_BR);

    BF_IconUnPrint(&icon_wire_solid_corner_TL);
    BF_IconUnPrint(&icon_wire_solid_corner_TR);
    BF_IconUnPrint(&icon_wire_solid_corner_BL);
    BF_IconUnPrint(&icon_wire_solid_corner_BR);

    set_scroll_name(memcard_save_name);

    if (cancel == 1) {
        video_set_to_default(vid_riff_ptr[edit_riff]);

        vid_riff_ptr[edit_riff]->nr_frames = 0;
        vid_riff_ptr[edit_riff]->start_frame = 0;
        vid_riff_ptr[edit_riff]->finish_frame = 0;

        if (new_riff || first_load == 0) {
            if (vid_riff_ptr[edit_riff]->video_index > 0) {
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData);
                }
                if (movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets) {
                    NMF_free(movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets);
                }
                movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.ezData = NULL;
                movies[vid_riff_ptr[edit_riff]->video_index]->Alpha_video.frame_offsets = NULL;
                movies[vid_riff_ptr[edit_riff]->video_index]->video.ezData = NULL;
                movies[vid_riff_ptr[edit_riff]->video_index]->video.frame_offsets = NULL;
            }
            vid_riff_ptr[edit_riff]->video_index = old_index;
        }

        refresh_palette_list();
        trackedit_show_song_name();

        video_data.Video_tracks[0].mute = muted[0];
        video_data.Video_tracks[1].mute = muted[1];
        video_data.Video_tracks[2].mute = muted[2];
        video_data.Video_tracks[3].mute = muted[3];
        video_data.Video_tracks[4].mute = muted[4];

        update_grid(song_grid);
        update_grid(video_grid);

        free_sprite_list(edit_sprites);
        free_line_list(fourth_markers);

        vid_riff_ptr[edit_riff]->video_index = -1;
        return 1;
    }

    if (vid_riff_ptr[edit_riff]->nr_frames || text_riff) {
        Save_riff_to_track();
    }
    Check_the_lengths();

    video_data.Video_tracks[0].mute = muted[0];
    video_data.Video_tracks[1].mute = muted[1];
    video_data.Video_tracks[2].mute = muted[2];
    video_data.Video_tracks[3].mute = muted[3];
    video_data.Video_tracks[4].mute = muted[4];

    update_grid(song_grid);
    update_grid(video_grid);

    trackedit_show_song_name();

    free_sprite_list(edit_sprites);
    free_line_list(fourth_markers);

    refresh_palette_list();

    vid_riff_ptr[edit_riff]->video_index = -1;

    return 1;
}

int fourth_mark_w = 0;

int fourth_mark_h = 5;

int fourth_mark_y = 358;

int fourth_mark_x1 = 450;

int fourth_mark_x2 = 495;

int fourth_mark_x3 = 539;

int fourth_mark_x4 = 583;

/*
================
videoedit_xyzaoffset_bottom
================
*/
int videoedit_xyzaoffset_bottom(int x, int y, int z, unsigned char alpha_d)
{
    int i;

    x_off_bottom = x;
    y_off_bottom = y;
    z_off_bottom = z;

    setup_sprite(3, VIDEO_ED_PREVIEW_X - 2 + x, VIDEO_ED_PREVIEW_Y - 2 + y, 2600,
            VIDEO_ED_PREVIEW_W + 2 + VIDEO_ED_PREVIEW_X + x, VIDEO_ED_PREVIEW_H + 4 + y, g_pCurIconCol[1].r,
            g_pCurIconCol[1].g, g_pCurIconCol[1].b);

    setup_sprite(4, VIDEO_ED_PREVIEW_X + x, VIDEO_ED_PREVIEW_Y + y, 2600, VIDEO_ED_PREVIEW_X + VIDEO_ED_PREVIEW_W + x,
            VIDEO_ED_PREVIEW_H + y, 0, 0, 0);

    BF_IconEditXYZ(icon_riffgauge_left, x + 445, y + 380, 2600, 0);
    for (i = 0; i < 15; i++) {
        BF_IconEditXYZ(icon_riffgauge_middle[i], i * 11 + 456 + x, y + 380, 2600, 0);
    }
    BF_IconEditXYZ(icon_riffgauge_right, x + 610, y + 380, 2600, 0);

    for (i = 0; i < 16; i++) {
        if (i < vid_riff_max_length) {
            BF_IconEdit(icon_riff_block_blank[i], i * 11 + 445 + x, y + 363, z + 2600, (alpha_d << 24) | 0xFFDF28, 0);
        } else {
            BF_IconEdit(icon_riff_block_blank[i], i * 11 + 445 + x, y + 363, z + 2600, (alpha_d << 24) | 0x938718, 0);
        }
    }

    for (i = 0; i < 16; i++) {
        if (i < vid_riff_ptr[edit_riff]->length) {
            BF_IconEdit(icon_riff_block_filled[i], i * 11 + 445 + x, y + 363, z + 2600, (alpha_d << 24) | 0xFFDF28, 0);
        } else {
            BF_IconEdit(icon_riff_block_filled[i], i * 11 + 445 + x, y + 363, z + 2600, 0xFFDF28, 0);
        }
    }

    work_out_gauge_length(x, y);

    setup_line_markers(0, fourth_mark_x1 + x, fourth_mark_y + y, 2590, fourth_mark_w, fourth_mark_h, g_pCurIconCol->r,
            g_pCurIconCol->g, g_pCurIconCol->b);
    setup_line_markers(1, fourth_mark_x2 + x, fourth_mark_y + y, 2590, fourth_mark_w, fourth_mark_h, g_pCurIconCol->r,
            g_pCurIconCol->g, g_pCurIconCol->b);
    setup_line_markers(2, fourth_mark_x3 + x, fourth_mark_y + y, 2590, fourth_mark_w, fourth_mark_h, g_pCurIconCol->r,
            g_pCurIconCol->g, g_pCurIconCol->b);
    setup_line_markers(3, fourth_mark_x4 + x, fourth_mark_y + y, 2590, fourth_mark_w, fourth_mark_h, g_pCurIconCol->r,
            g_pCurIconCol->g, g_pCurIconCol->b);

    BF_IconEdit(icon_wire_corner_TL, x + 436, y + 347, 2600, (alpha_d << 24) | 0xFFDF28, 0);
    BF_IconEdit(icon_wire_corner_TR, x + 607, y + 347, 2600, (alpha_d << 24) | 0xFFDF28, 2);
    BF_IconEdit(icon_wire_corner_BL, x + 436, y + 375, 2600, (alpha_d << 24) | 0xFFDF28, 1);
    BF_IconEdit(icon_wire_corner_BR, x + 607, y + 375, 2600, (alpha_d << 24) | 0xFFDF28, 3);

    BF_IconEdit(icon_wire_solid_corner_TL, x + 435, y + 415, 2600, (alpha_d << 24) | 0xFFDF28, 0);
    BF_IconEdit(icon_wire_solid_corner_TR, x + 606, y + 415, 2600, (alpha_d << 24) | 0xFFDF28, 2);
    BF_IconEdit(icon_wire_solid_corner_BL, x + 435, y + 443, 2600, (alpha_d << 24) | 0xFFDF28, 1);
    BF_IconEdit(icon_wire_solid_corner_BR, x + 606, y + 443, 2600, (alpha_d << 24) | 0xFFDF28, 3);

    BF_IconEdit(icon_layer_toggle_1, x + 201, y + 336, 2600, (alpha_d << 24) | 0x938718, 0);
    BF_IconEdit(icon_layer_toggle_2, x + 201, y + 356, 2600, (alpha_d << 24) | 0x938718, 0);
    BF_IconEdit(icon_layer_toggle_3, x + 201, y + 376, 2600, (alpha_d << 24) | 0x938718, 0);
    BF_IconEdit(icon_layer_toggle_4, x + 201, y + 396, 2600, (alpha_d << 24) | 0x938718, 0);
    BF_IconEdit(icon_layer_toggle_e, x + 201, y + 416, 2600, (alpha_d << 24) | 0x938718, 0);

    return 1;
}

/*
================
videoedit_xyzaoffset
================
*/
int videoedit_xyzaoffset(int x, int y, int z, unsigned char alpha_d)
{
    int i;
    int width;
    int height;

    x_off_top = x;
    y_off_top = y;
    z_off_top = z;

    VIDEO_OFFX = x;
    VIDEO_OFFY = y;
    VIDEO_OFFZ = z;
    VIDEO_ALPHA = alpha_d;

    for (i = 0; i < 5; i++) {
        edit_sprites->sprite_set->sprite_list[i].rgb.a = alpha_d;
    }

    BF_IconGetSize(ICON_SLIDE_MARKER, &width, &height);

    BF_IconEditXYZ(icon_slide_marker[0], x + slider.x, y + slider.y, 1820, 0);
    BF_IconEditXYZ(icon_slide_marker[1], x + slider.x1, y + slider.y, 1820, 2);

    setup_sprite(0, slider.x + x, slider.y + y, 1800, slider.x1 + width, 13, g_pCurIconCol[1].r, g_pCurIconCol[1].g,
            g_pCurIconCol[1].b);
    setup_sprite(1, slider.x + x + width, slider.y + y + 3, 1810, slider.x1, 7, g_pCurIconCol->r, g_pCurIconCol->g,
            g_pCurIconCol->b);

    BF_IconEditXYZ(icon_back_play_speed, x + 296, y + 266, 1800, 0);

    BF_IconEditXYZ(icon_s_border_top_L, x + 225, y + 155, 1800, 0);
    BF_IconEditXYZ(icon_s_border_top_R, x + 339, y + 155, 1800, 2);
    BF_IconEditXYZ(icon_s_border_bottom_L, x + 225, y + 195, 1800, 0);
    BF_IconEditXYZ(icon_s_border_bottom_R, x + 339, y + 195, 1800, 2);

    BF_IconEditXYZ(icon_e_border_top_L, x + 473, y + 155, 1800, 0);
    BF_IconEditXYZ(icon_e_border_top_R, x + 587, y + 155, 1800, 2);
    BF_IconEditXYZ(icon_e_border_bottom_L, x + 473, y + 195, 1800, 0);
    BF_IconEditXYZ(icon_e_border_bottom_R, x + 587, y + 195, 1800, 2);

    BF_IconEditXYZ(icon_pause, x + 305, y + 266, 1800, 0);
    BF_IconEditXYZ(icon_sixteenth, x + 327, y + 266, 1800, 0);
    BF_IconEditXYZ(icon_eighth, x + 349, y + 266, 1800, 0);
    BF_IconEditXYZ(icon_quarter, x + 369, y + 266, 1800, 0);
    BF_IconEditXYZ(icon_half, x + 389, y + 266, 1800, 0);
    BF_IconEditXYZ(icon_norm, x + 412, y + 266, 1800, 0);
    BF_IconEditXYZ(icon_twice, x + 433, y + 266, 1800, 0);
    BF_IconEditXYZ(icon_four_times, x + 455, y + 266, 1800, 0);
    BF_IconEditXYZ(icon_eight_times, x + 476, y + 266, 1800, 0);

    BF_IconEditXYZ(icon_backward, x + 384, y + 157, 1800, 0);
    BF_IconEditXYZ(icon_forward, x + 412, y + 157, 1800, 0);
    BF_IconEditXYZ(icon_once, x + 371, y + 185, 1800, 0);
    BF_IconEditXYZ(icon_ping_pong, x + 398, y + 185, 1800, 0);
    BF_IconEditXYZ(icon_loop, x + 426, y + 185, 1800, 0);

    BF_IconEditXYZ(icon_alpha, x + 384, y + 213, 1800, 0);
    BF_IconEditXYZ(icon_alpha_on, x + 384, y + 213, 1800, 0);
    BF_IconEditXYZ(icon_no_alpha, x + 412, y + 213, 1800, 0);
    BF_IconEditXYZ(icon_no_alpha_on, x + 412, y + 213, 1800, 0);

    return 1;
}

/*
================
cancel_ok
================
*/
void cancel_ok(void)
{
    video_user_riff_nr--;
    modecontrol_change_mode(1);
    *controller1.OFFcancel_btn = 0;
    cancel = 1;
}

/*
================
confirm_ok
================
*/
void confirm_ok(void)
{
    modecontrol_change_mode(1);
    *controller1.OFFaccept_btn = 0;
    cancel = 0;
}

/*
================
process_pad
================
*/
void process_pad(void)
{
    if (message_active) {
        return;
    }

    if (*controller1.OFFcancel_btn) {
        if (slider_mode) {
            *controller1.OFFcancel_btn = 0;
            slider_mode = 0;
        } else if (changes_made == 1) {
            *controller1.OFFcancel_btn = 0;
            Create_Message2(0, COMMIT_CHANGES_YES_NO, 1, 1, 1, confirm_ok, cancel_ok);
        } else {
            video_user_riff_nr--;
            modecontrol_change_mode(1);
            *controller1.OFFcancel_btn = 0;
            cancel = 1;
        }
    }
}

/*
================
init_Video_Riff_Edit
================
*/
void init_Video_Riff_Edit(int riff_nr, int column, int row)
{
    int i;
    int width;
    int height;

    if (!modecontrol_change_mode(3)) {
        return;
    }
    vfx_fixup_frames();

    PS_reset_timer_counters();

    slider_mode = 0;

    edit_param.cur_end_frame = -1;
    edit_param.cur_start_frame = -1;
    edit_param.current_play_icon = -1;
    edit_param.visible_layers[0] = 0;
    edit_param.visible_layers[1] = 0;
    edit_param.visible_layers[2] = 0;
    edit_param.visible_layers[3] = 0;
    edit_param.visible_layers[4] = 0;
    current_riff_pos = 0;
    last_pos = -1;

    if (riff_nr) {
        vid_riff_max_length = vfx_find_max_length(riff_nr);
    } else {
        vid_riff_max_length = vfx_find_max_length_by_pos(column, row);
    }

    edit_sprites = create_sprite_list(5, 10, 10);
    edit_sprites->nr_sprites = 5;

    fourth_markers = create_line_list(4);
    fourth_markers->nr_lines = 4;

    icon_back_play_speed = setup_icon(ICON_VIDED_BACK, 296, 266, 1800, 23, 19, 40, 223, 255, 128, 0, NULL, NULL,
            TOOL_TIP_0182);

    icon_s_border_top_L = setup_icon(ICON_VIDED_BORDER_TOP, 225, 155, 1800, 23, 19, 40, 223, 255, 128, 0, NULL, NULL,
            TOOL_TIP_0183);
    icon_s_border_top_R = setup_icon(ICON_VIDED_BORDER_TOP, 339, 155, 1800, 23, 19, 40, 223, 255, 128, 2, NULL, NULL,
            TOOL_TIP_0184);
    icon_s_border_bottom_L = setup_icon(ICON_VIDED_BORDER_BOTTOM, 225, 195, 1800, 23, 19, 40, 223, 255, 128, 0, NULL,
            NULL, TOOL_TIP_0185);
    icon_s_border_bottom_R = setup_icon(ICON_VIDED_BORDER_BOTTOM, 339, 195, 1800, 23, 19, 40, 223, 255, 128, 2, NULL,
            NULL, TOOL_TIP_0186);

    icon_e_border_top_L = setup_icon(ICON_VIDED_BORDER_TOP, 473, 155, 1800, 23, 19, 40, 223, 255, 128, 0, NULL, NULL,
            TOOL_TIP_0187);
    icon_e_border_top_R = setup_icon(ICON_VIDED_BORDER_TOP, 587, 155, 1800, 23, 19, 40, 223, 255, 128, 2, NULL, NULL,
            TOOL_TIP_0188);
    icon_e_border_bottom_L = setup_icon(ICON_VIDED_BORDER_BOTTOM, 473, 195, 1800, 23, 19, 40, 223, 255, 128, 0, NULL,
            NULL, TOOL_TIP_0189);
    icon_e_border_bottom_R = setup_icon(ICON_VIDED_BORDER_BOTTOM, 587, 195, 1800, 23, 19, 40, 223, 255, 128, 2, NULL,
            NULL, TOOL_TIP_0190);

    icon_pause = setup_icon(ICON_PAUSE, 305, 266, 1800, 16, 31, 40, 223, 255, 0, 0, &pause, change_play_type,
            TOOL_TIP_0191);
    icon_sixteenth = setup_icon(ICON_SIXTEENTH, 327, 266, 1800, 16, 31, 40, 223, 255, 0, 0, &sixteenth,
            change_play_type, TOOL_TIP_0192);
    icon_eighth = setup_icon(ICON_EIGHTH, 349, 266, 1800, 16, 31, 40, 223, 255, 0, 0, &eighth, change_play_type,
            TOOL_TIP_0193);
    icon_quarter = setup_icon(ICON_QUARTER, 369, 266, 1800, 16, 31, 40, 223, 255, 0, 0, &quarter, change_play_type,
            TOOL_TIP_0194);
    icon_half = setup_icon(ICON_HALF, 389, 266, 1800, 16, 31, 40, 223, 255, 0, 0, &half, change_play_type,
            TOOL_TIP_0195);
    icon_norm = setup_icon(ICON_NORM, 412, 266, 1800, 16, 31, 40, 223, 255, 0, 0, &norm, change_play_type,
            TOOL_TIP_0196);
    icon_twice = setup_icon(ICON_TWICE, 433, 266, 1800, 16, 31, 40, 223, 255, 0, 0, &twice, change_play_type,
            TOOL_TIP_0197);
    icon_four_times = setup_icon(ICON_FOUR_TIMES, 455, 266, 1800, 16, 31, 40, 223, 255, 0, 0, &four_times,
            change_play_type, TOOL_TIP_0198);
    icon_eight_times = setup_icon(ICON_EIGHT_TIMES, 476, 266, 1800, 16, 31, 40, 223, 255, 0, 0, &eight_times,
            change_play_type, TOOL_TIP_0199);

    icon_backward = setup_icon(ICON_BACKWARD, 384, 157, 1800, 23, 19, 24, 135, 147, 128, 0, &backward,
            change_play_direction, TOOL_TIP_0200);
    icon_forward = setup_icon(ICON_FORWARD, 412, 157, 1800, 23, 19, 24, 135, 147, 128, 0, &forward,
            change_play_direction, TOOL_TIP_0201);
    icon_once = setup_icon(ICON_ONCE, 371, 185, 1800, 23, 19, 24, 135, 147, 128, 0, &once, change_play_mode,
            TOOL_TIP_0202);
    icon_ping_pong = setup_icon(ICON_PING_PONG, 398, 185, 1800, 23, 19, 24, 135, 147, 128, 0, &ping_pong,
            change_play_mode, TOOL_TIP_0203);
    icon_loop = setup_icon(ICON_LOOP, 426, 185, 1800, 23, 19, 24, 135, 147, 128, 0, &loop, change_play_mode,
            TOOL_TIP_0204);

    icon_alpha = setup_icon(ICON_ALPHA_UNLIT, 384, 213, 1800, 23, 19, 24, 135, 147, 128, 0, &alpha, set_alpha_mode,
            TOOL_TIP_0205);
    icon_alpha_on = setup_icon(ICON_ALPHA_LIT, 384, 213, 1800, 23, 19, 24, 135, 147, 0, 0, NULL, NULL, TOOL_TIP_0206);
    icon_no_alpha = setup_icon(ICON_NO_ALPHA_UNLIT, 412, 213, 1800, 23, 19, 24, 135, 147, 128, 0, &no_alpha,
            set_alpha_mode, TOOL_TIP_0207);
    icon_no_alpha_on = setup_icon(ICON_NO_ALPHA_LIT, 412, 213, 1800, 23, 19, 24, 135, 147, 0, 0, NULL, NULL,
            TOOL_TIP_0208);

    BF_IconGetSize(ICON_SLIDE_MARKER, &width, &height);

    icon_slide_marker[0] = setup_icon(ICON_SLIDE_MARKER, slider.x, slider.y, 1820, 23, 19, 40, 223, 255, 128, 0,
            slide_marker, grab_slider, TOOL_TIP_0209);
    icon_slide_marker[1] = setup_icon(ICON_SLIDE_MARKER, slider.x1 + width, slider.y, 1820, 23, 19, 40, 223, 255, 128,
            2, &slide_marker[1], grab_slider, TOOL_TIP_0210);

    for (i = 0; i < 16; i++) {
        icon_riff_block_blank[i] = setup_icon(ICON_RIFF_BLOCK_BLANK, i * 11 + 445, 363, 2600, 10, 5, 40, 223, 255, 0, 0,
                &riff_block_blank[i], set_riff_length, TOOL_TIP_0211);
    }
    for (i = 0; i < 16; i++) {
        icon_riff_block_filled[i] = setup_icon(ICON_RIFF_BLOCK_FILLED, i * 11 + 445, 363, 2600, 10, 5, 40, 223, 255,
                128, 0, NULL, NULL, NO_MESSAGE);
    }

    icon_riffgauge_left = setup_icon(ICON_RIFFGAUGE_LEFT, 445, 375, 2600, 23, 19, 40, 223, 255, 128, 0, NULL, NULL,
            TOOL_TIP_0213);
    for (i = 0; i < 15; i++) {
        icon_riffgauge_middle[i] = setup_icon(ICON_RIFFGAUGE_MIDDLE, i * 11 + 456, 375, 2600, 23, 19, 40, 223, 255, 128,
                0, NULL, NULL, TOOL_TIP_0214);
    }
    icon_riffgauge_right = setup_icon(ICON_RIFFGAUGE_RIGHT, 610, 375, 2600, 23, 19, 40, 223, 255, 128, 0, NULL, NULL,
            TOOL_TIP_0215);

    icon_wire_corner_TL = setup_icon(ICON_WIRE_CORNER, 436, 347, 2600, 23, 19, 40, 223, 255, 128, 0, NULL, NULL,
            TOOL_TIP_0216);
    icon_wire_corner_TR = setup_icon(ICON_WIRE_CORNER, 607, 347, 2600, 23, 19, 40, 223, 255, 128, 2, NULL, NULL,
            TOOL_TIP_0217);
    icon_wire_corner_BL = setup_icon(ICON_WIRE_CORNER, 436, 375, 2600, 23, 19, 40, 223, 255, 128, 1, NULL, NULL,
            TOOL_TIP_0218);
    icon_wire_corner_BR = setup_icon(ICON_WIRE_CORNER, 607, 375, 2600, 23, 19, 40, 223, 255, 128, 3, NULL, NULL,
            TOOL_TIP_0219);

    icon_wire_solid_corner_TL = setup_icon(ICON_WIRE_SOLID_CORNER, 435, 415, 2600, 23, 19, 40, 223, 255, 128, 0, NULL,
            NULL, TOOL_TIP_0220);
    icon_wire_solid_corner_TR = setup_icon(ICON_WIRE_SOLID_CORNER, 606, 415, 2600, 23, 19, 40, 223, 255, 128, 2, NULL,
            NULL, TOOL_TIP_0221);
    icon_wire_solid_corner_BL = setup_icon(ICON_WIRE_SOLID_CORNER, 435, 443, 2600, 23, 19, 40, 223, 255, 128, 1, NULL,
            NULL, TOOL_TIP_0222);
    icon_wire_solid_corner_BR = setup_icon(ICON_WIRE_SOLID_CORNER, 606, 443, 2600, 23, 19, 40, 223, 255, 128, 3, NULL,
            NULL, TOOL_TIP_0223);

    icon_layer_toggle_1 = setup_icon(ICON_LAYER_TOGGLE_1, 201, 336, 2600, 23, 19, 24, 135, 147, 128, 0, &layer_toggle_1,
            set_visible_layer, TOOL_TIP_0224);
    icon_layer_toggle_2 = setup_icon(ICON_LAYER_TOGGLE_2, 201, 356, 2600, 23, 19, 24, 135, 147, 128, 0, &layer_toggle_2,
            set_visible_layer, TOOL_TIP_0225);
    icon_layer_toggle_3 = setup_icon(ICON_LAYER_TOGGLE_3, 201, 376, 2600, 23, 19, 24, 135, 147, 128, 0, &layer_toggle_3,
            set_visible_layer, TOOL_TIP_0226);
    icon_layer_toggle_4 = setup_icon(ICON_LAYER_TOGGLE_4, 201, 396, 2600, 23, 19, 24, 135, 147, 128, 0, &layer_toggle_4,
            set_visible_layer, TOOL_TIP_0227);
    icon_layer_toggle_e = setup_icon(ICON_LAYER_TOGGLE_E, 201, 416, 2600, 23, 19, 24, 135, 147, 128, 0, &layer_toggle_e,
            set_visible_layer, TOOL_TIP_0228);

    BF_IconGetSize(ICON_BASS, &width, &height);
    stills_ed_btn = Create_Button(142, 217, width + 5, height + 5, Go_to_stills_ed, NULL, NULL, NULL, 1, NULL,
            TOOL_TIP_0212);

    BF_IconGetSize(ICON_VOX, &width, &height);
    text_ed_btn = Create_Button(140, 260, width + 5, height + 5, Go_to_text_ed, NULL, NULL, NULL, 1, NULL,
            TOOL_TIP_0229);

    BF_IconGetSize(ICON_RHYTHM, &width, &height);
    video_ed_btn = Create_Button(140, 190, width + 5, height + 5, Go_to_video_ed, NULL, NULL, NULL, 1, NULL,
            TOOL_TIP_0241);

    set_title_click_action(rename_video_riff);

    BF_IconEditRGBA(icon_pause, 0xFFDF28);
    BF_IconEditRGBA(icon_sixteenth, 0xFFDF28);
    BF_IconEditRGBA(icon_eighth, 0xFFDF28);
    BF_IconEditRGBA(icon_quarter, 0xFFDF28);
    BF_IconEditRGBA(icon_half, 0xFFDF28);
    BF_IconEditRGBA(icon_norm, 0xFFDF28);
    BF_IconEditRGBA(icon_twice, 0xFFDF28);
    BF_IconEditRGBA(icon_four_times, 0xFFDF28);
    BF_IconEditRGBA(icon_eight_times, 0xFFDF28);

    fullscrn_preview_btn = Create_Button(VIDEO_ED_PREVIEW_X, VIDEO_ED_PREVIEW_Y, VIDEO_ED_PREVIEW_W, VIDEO_ED_PREVIEW_H,
            full_screen_preview, NULL, NULL, NULL, 1, NULL, TOOL_TIP_0323);

    Setup_edit_riff(riff_nr, row, column);

    muted[0] = video_data.Video_tracks[0].mute;
    muted[1] = video_data.Video_tracks[1].mute;
    muted[2] = video_data.Video_tracks[2].mute;
    muted[3] = video_data.Video_tracks[3].mute;
    muted[4] = video_data.Video_tracks[4].mute;

    video_data.Video_tracks[0].mute = 0;
    video_data.Video_tracks[1].mute = 0;
    video_data.Video_tracks[2].mute = 0;
    video_data.Video_tracks[3].mute = 0;
    video_data.Video_tracks[4].mute = 0;

    vid_riff_ptr[edit_riff]->decoded = 0;
    init_video_play(-1);
}

/*
================
videoedit_mode_init
================
*/
int videoedit_mode_init(void)
{
    int width;
    int height;

    slider.x = 245;
    slider.y = 108;
    slider.x1 = 555;
    slider.width = slider.x1 - slider.x;
    slider.step = 0.0f;

    BF_IconGetSize(ICON_SLIDE_MARKER, &width, &height);

    slider.width -= width;

    video_palette = create_palette();

    fullscrn_blank = create_sprite_list(1, 1, 1);

    set_library_click_action(4, video_library_click_action);
    set_palette_click_action(4, video_palette_click_action);

    set_library_palette(4, video_palette);
    set_palette_delete_action(4, video_palette_delete);

    vid_riff_ptr[edit_riff] = alloc_video_riff();
    NMF_update_ptr(vid_riff_ptr[edit_riff], &vid_riff_ptr[edit_riff]);
    New_Text_data(edit_riff);
    video_edit_mode = 111;

    return 1;
}

/*
================
update_icons
================
*/
void update_icons(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (edit_param.visible_layers[i] == 0) {
            switch (i) {
            case 0:
                BF_IconEditIcon(icon_layer_toggle_1, ICON_LAYER_TOGGLE_1_ON);
                if (vid_edit_column == 0) {
                    BF_IconEditRGBA(icon_layer_toggle_1, 0x80938718);
                } else {
                    BF_IconEditRGBA(icon_layer_toggle_1, 0x80FFDF28);
                }
                break;
            case 1:
                BF_IconEditIcon(icon_layer_toggle_2, ICON_LAYER_TOGGLE_2_ON);
                if (vid_edit_column == 1) {
                    BF_IconEditRGBA(icon_layer_toggle_2, 0x80938718);
                } else {
                    BF_IconEditRGBA(icon_layer_toggle_2, 0x80FFDF28);
                }
                break;
            case 2:
                BF_IconEditIcon(icon_layer_toggle_3, ICON_LAYER_TOGGLE_3_ON);
                if (vid_edit_column == 2) {
                    BF_IconEditRGBA(icon_layer_toggle_3, 0x80938718);
                } else {
                    BF_IconEditRGBA(icon_layer_toggle_3, 0x80FFDF28);
                }
                break;
            case 3:
                BF_IconEditIcon(icon_layer_toggle_4, ICON_LAYER_TOGGLE_4_ON);
                if (vid_edit_column == 3) {
                    BF_IconEditRGBA(icon_layer_toggle_4, 0x80938718);
                } else {
                    BF_IconEditRGBA(icon_layer_toggle_4, 0x80FFDF28);
                }
                break;
            case 4:
                BF_IconEditIcon(icon_layer_toggle_e, ICON_LAYER_TOGGLE_E_ON);
                if (vid_edit_column == 4) {
                    BF_IconEditRGBA(icon_layer_toggle_e, 0x80938718);
                } else {
                    BF_IconEditRGBA(icon_layer_toggle_e, 0x80FFDF28);
                }
                break;
            }
            continue;
        }

        switch (i) {
        case 0:
            BF_IconEditIcon(icon_layer_toggle_1, ICON_LAYER_TOGGLE_1);
            BF_IconEditRGBA(icon_layer_toggle_1, 0x80938718);
            break;
        case 1:
            BF_IconEditIcon(icon_layer_toggle_2, ICON_LAYER_TOGGLE_2);
            BF_IconEditRGBA(icon_layer_toggle_2, 0x80938718);
            break;
        case 2:
            BF_IconEditIcon(icon_layer_toggle_3, ICON_LAYER_TOGGLE_3);
            BF_IconEditRGBA(icon_layer_toggle_3, 0x80938718);
            break;
        case 3:
            BF_IconEditIcon(icon_layer_toggle_4, ICON_LAYER_TOGGLE_4);
            BF_IconEditRGBA(icon_layer_toggle_4, 0x80938718);
            break;
        case 4:
            BF_IconEditIcon(icon_layer_toggle_e, ICON_LAYER_TOGGLE_E);
            BF_IconEditRGBA(icon_layer_toggle_e, 0x80938718);
            break;
        }
    }

    if (vid_riff_ptr[edit_riff]->alpha_mapped == 1) {
        BF_IconEditRGBA(icon_alpha_on, 0x80FFDF28);
        BF_IconEditRGBA(icon_alpha, 0x938718);
        BF_IconEditRGBA(icon_no_alpha, 0x80938718);
        BF_IconEditRGBA(icon_no_alpha_on, 0xFFDF28);
    } else if (vid_riff_ptr[edit_riff]->alpha_mapped == 0) {
        BF_IconEditRGBA(icon_alpha_on, 0xFFDF28);
        BF_IconEditRGBA(icon_alpha, 0x80938718);
        BF_IconEditRGBA(icon_no_alpha, 0x938718);
        BF_IconEditRGBA(icon_no_alpha_on, 0x80FFDF28);
    }

    switch (vid_riff_ptr[edit_riff]->play_mode) {
    case 1:
        BF_IconEditIcon(icon_backward, ICON_BACKWARD_ON);
        BF_IconEditRGBA(icon_backward, 0x80FFDF28);
        BF_IconEditIcon(icon_forward, ICON_FORWARD);
        BF_IconEditRGBA(icon_forward, 0x80938718);
        break;
    case 2:
        BF_IconEditIcon(icon_backward, ICON_BACKWARD);
        BF_IconEditRGBA(icon_backward, 0x80938718);
        BF_IconEditIcon(icon_forward, ICON_FORWARD_ON);
        BF_IconEditRGBA(icon_forward, 0x80FFDF28);
        break;
    }

    switch (vid_riff_ptr[edit_riff]->play_style) {
    case 3:
        BF_IconEditIcon(icon_once, ICON_ONCE_ON);
        BF_IconEditRGBA(icon_once, 0x80FFDF28);
        BF_IconEditIcon(icon_ping_pong, ICON_PING_PONG);
        BF_IconEditRGBA(icon_ping_pong, 0x80938718);
        BF_IconEditIcon(icon_loop, ICON_LOOP);
        BF_IconEditRGBA(icon_loop, 0x80938718);
        break;
    case 4:
        BF_IconEditIcon(icon_once, ICON_ONCE);
        BF_IconEditRGBA(icon_once, 0x80938718);
        BF_IconEditIcon(icon_ping_pong, ICON_PING_PONG_ON);
        BF_IconEditRGBA(icon_ping_pong, 0x80FFDF28);
        BF_IconEditIcon(icon_loop, ICON_LOOP);
        BF_IconEditRGBA(icon_loop, 0x80938718);
        break;
    case 5:
        BF_IconEditIcon(icon_once, ICON_ONCE);
        BF_IconEditRGBA(icon_once, 0x80938718);
        BF_IconEditIcon(icon_ping_pong, ICON_PING_PONG);
        BF_IconEditRGBA(icon_ping_pong, 0x80938718);
        BF_IconEditIcon(icon_loop, ICON_LOOP_ON);
        BF_IconEditRGBA(icon_loop, 0x80FFDF28);
        break;
    }
    Sort_out_srart_end_slider();
}

/*
================
video_edit_mode_loop
================
*/
void video_edit_mode_loop(void)
{
    int x;
    int y;
    int w;
    int h;
    int z;

    process_pad();

    update_icons();

    display_video_ed_text();

    Frame_start_end_change_over_picture();

    workout_riff_pos();

    render_sprite_list(edit_sprites);

    x = VIDEO_ED_PREVIEW_X + x_off_bottom;
    y = VIDEO_ED_PREVIEW_Y + y_off_bottom;
    w = VIDEO_ED_PREVIEW_W;
    h = VIDEO_ED_PREVIEW_H;
    z = 2568;

    if (new_mode == 0) {
        if (preview_video == -1) {
            VS_Play_Routine(vid_edit_row + current_riff_pos, x, y, w, h, z, vid_edit_column, 0, 0, 0, 0, 0, 0);
        } else if (preview_video != -1 && library_previewing) {
            VS_Preview_video_Play();
        }
    }
    Draw_Start_and_End_Frames();
    work_out_gauge_length(x_off_bottom, y_off_bottom);

    process_vedit_buttons();
}

/*
================
Video_Edit_Loop
================
*/
int Video_Edit_Loop(void)
{
    set_scroll_name(vid_riff_ptr[edit_riff]->riff_name);
    render_line_list(fourth_markers);

    if (video_edit_mode == 696) {
        video_edit_full_screen_preview();
    } else if (video_edit_mode == 999) {
        video_edit_mode_loop();
    } else if (video_edit_mode == 666) {
        text_edit_loop();
    } else if (video_edit_mode == 333) {
        Still_edit_loop();
    }
    return 0;
}

int libprev_mode = -1;

int last_video_index = -1;

/*
================
VS_Preview_video_Stop
================
*/
void VS_Preview_video_Stop(void)
{
    if (libprev_mode == 0) {
        delete_video(vid_riff_ptr[preview_riff_nr]->video_index, 0);
        delete_video_riff(preview_riff_nr, 0);
    } else {
        delete_video_riff(preview_riff_nr, 0);
    }

    libprev_mode = -1;
    preview_video = -1;
    preview_riff_nr = -1;
    last_video_index = -1;
}

/*
================
VS_Preview_video_Play
================
*/
void VS_Preview_video_Play(void)
{
    VID_DRAW_EFFECTS draw_effects;

    FX_process_video_fx(0, -1, &draw_effects);
    draw_effects.z = 10;

    if (vid_riff_ptr[preview_riff_nr]) {
        Play_Video_IPU(vid_riff_ptr[preview_riff_nr], preview_riff_nr);
        TexturedVideoSprite(preview_riff_nr, 0, movies[vid_riff_ptr[preview_riff_nr]->video_index]->video.texbp,
                VIDEO_ED_PREVIEW_X, VIDEO_ED_PREVIEW_Y, VIDEO_ED_PREVIEW_X + VIDEO_ED_PREVIEW_W,
                VIDEO_ED_PREVIEW_Y + VIDEO_ED_PREVIEW_H, 2600, 128, 128, 128, 128, 0, 0, 320, 240, &draw_effects, 0);
    }
}

/*
================
VS_Preview_video

Shows a film of the library (lib_mode 0, it is loaded) or of the palette
================
*/
void VS_Preview_video(char *filename, int lib_mode, int index)
{
    char name[32];
    char *namepos;
    char wholefilename[128];

    libprev_mode = lib_mode;

    if (lib_mode == 0) {
        preview_riff_nr = New_video_Riff(0);
        namepos = strrchr(filename, '/');
        strcpy(name, namepos + 1);

        sprintf(wholefilename, "%s/%s", filename, name);

        strcpy(vid_riff_ptr[preview_riff_nr]->filename, wholefilename);
        video_set_to_default(vid_riff_ptr[preview_riff_nr]);

        vid_riff_ptr[preview_riff_nr]->video_index = New_Video_data(preview_riff_nr);
        if (!Load_Video_to_mem(vid_riff_ptr[preview_riff_nr],
                &movies[vid_riff_ptr[preview_riff_nr]->video_index]->video, 0,
                vid_riff_ptr[preview_riff_nr]->filename)) {
            preview_video = 1;
        }
    } else {
        preview_riff_nr = New_video_Riff(0);
        video_set_to_default(vid_riff_ptr[preview_riff_nr]);

        vid_riff_ptr[preview_riff_nr]->video_index = index;
        vid_riff_ptr[preview_riff_nr]->play_kick = 10000;
        vid_riff_ptr[preview_riff_nr]->nr_frames = movies[vid_riff_ptr[preview_riff_nr]->video_index]->video.nr_frames
                - 1;
        vid_riff_ptr[preview_riff_nr]->cur_frame = vid_riff_ptr[preview_riff_nr]->nr_frames - 1;
        vid_riff_ptr[preview_riff_nr]->start_frame = 0;
        vid_riff_ptr[preview_riff_nr]->finish_frame = vid_riff_ptr[preview_riff_nr]->nr_frames - 1;

        preview_video = 1;
    }
    processing_riff = preview_riff_nr;
}
