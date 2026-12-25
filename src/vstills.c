// vstills.c -- the editor for video riffs that are still pictures

#include "common.h"

/*
================
draw_in_start_end_frame_still

Shows the picture in place of the first and the last frame
================
*/
void draw_in_start_end_frame_still(void)
{
    if (vid_riff_ptr[edit_riff]->nr_frames == 0) {
        return;
    }

    DecodeMovieToMem(vid_riff_ptr[edit_riff], &movies[vid_riff_ptr[edit_riff]->video_index]->video, 0,
            vid_riff_ptr[edit_riff]->start_frame, 0);
    load_IPU_Image(RGBpath);
    SYNC_PATH("vstills.c", 37);
    Video_frame_sprite(0x3100, video_start_frame_x + x_off_top, video_start_frame_y + y_off_top, video_width,
            video_height, 1800);
    Video_frame_sprite(0x3100, video_end_frame_x + x_off_top, video_end_frame_y + y_off_top, video_width,
            video_height, 1800);
}

/*
================
update_icons_stills_ed

Shows which layers are visible, and in red the one that is edited
================
*/
void update_icons_stills_ed(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (edit_param.visible_layers[i] == 0) {
            switch (i) {
            case 0:
                BF_IconEditIcon(icon_layer_toggle_1, ICON_LAYER_TOGGLE_1_ON);
                if (vid_edit_column == 0) {
                    BF_IconEditRGBA(icon_layer_toggle_1, 0x800000FF);
                } else {
                    BF_IconEditRGBA(icon_layer_toggle_1, 0x80FFDF28);
                }
                break;
            case 1:
                BF_IconEditIcon(icon_layer_toggle_2, ICON_LAYER_TOGGLE_2_ON);
                if (vid_edit_column == 1) {
                    BF_IconEditRGBA(icon_layer_toggle_2, 0x800000FF);
                } else {
                    BF_IconEditRGBA(icon_layer_toggle_2, 0x80FFDF28);
                }
                break;
            case 2:
                BF_IconEditIcon(icon_layer_toggle_3, ICON_LAYER_TOGGLE_3_ON);
                if (vid_edit_column == 2) {
                    BF_IconEditRGBA(icon_layer_toggle_3, 0x800000FF);
                } else {
                    BF_IconEditRGBA(icon_layer_toggle_3, 0x80FFDF28);
                }
                break;
            case 3:
                BF_IconEditIcon(icon_layer_toggle_4, ICON_LAYER_TOGGLE_4_ON);
                if (vid_edit_column == 3) {
                    BF_IconEditRGBA(icon_layer_toggle_4, 0x800000FF);
                } else {
                    BF_IconEditRGBA(icon_layer_toggle_4, 0x80FFDF28);
                }
                break;
            case 4:
                BF_IconEditIcon(icon_layer_toggle_e, ICON_LAYER_TOGGLE_E_ON);
                if (vid_edit_column == 4) {
                    BF_IconEditRGBA(icon_layer_toggle_e, 0x800000FF);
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
}

/*
================
cancel_still_ok
================
*/
void cancel_still_ok(void)
{
    modecontrol_change_mode(1);
    *controller1.OFFdelete_btn = 0;
    cancel = 1;
}

/*
================
confirm_still_ok
================
*/
void confirm_still_ok(void)
{
    modecontrol_change_mode(1);
    *controller1.OFFaccept_btn = 0;
    cancel = 0;
}

/*
================
process_buttons_stills_ed

Handles the buttons, and cancel, which asks about changes
================
*/
void process_buttons_stills_ed(void)
{
    int i;

    if (message_active) {
        return;
    }

    if (*controller1.OFFcancel_btn) {
        *controller1.OFFcancel_btn = 0;
        if (changes_made == 1) {
            Create_Message2(0, COMMIT_CHANGES_YES_NO, 1, 1, 1, confirm_still_ok, cancel_still_ok);
        } else {
            cancel_still_ok();
        }
    }

    Process_Button(video_ed_btn);
    Process_Button(text_ed_btn);

    for (i = 0; i < 16; i++) {
        Process_Button(riff_block_blank[i]);
    }
    Process_Button(layer_toggle_1);
    Process_Button(layer_toggle_2);
    Process_Button(layer_toggle_3);
    Process_Button(layer_toggle_4);
    Process_Button(layer_toggle_e);
    Process_Button(alpha);
    Process_Button(no_alpha);
    Process_Button(fullscrn_preview_btn);
}

/*
================
Still_edit_loop

One frame of the editor, with the preview of the song's video or of the library
================
*/
void Still_edit_loop(void)
{
    int x;
    int y;
    int w;
    int h;
    int z;

    update_icons_stills_ed();
    process_buttons_stills_ed();
    workout_riff_pos();
    draw_in_start_end_frame_still();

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
}
