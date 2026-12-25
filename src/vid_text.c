// vid_text.c -- video riffs that are text: their data, and their editor

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define SCE_GS_TEX0_1       0x06

int text_riff = 0;
VIDEO_TEXT *vid_text_ptr[999];
BUTTON *keyboard_button_1;
BUTTON *keyboard_button_2;

/*
================
VT_Delete_text
================
*/
void VT_Delete_text(int index_nr)
{
    NMF_free(vid_text_ptr[index_nr]);
    vid_text_ptr[index_nr] = NULL;
}

/*
================
VT_get_free_slot
================
*/
int VT_get_free_slot(void)
{
    int i;

    for (i = 1; i < 999; i++) {
        if (!vid_text_ptr[i]) {
            return i;
        }
    }
    return -1;
}

/*
================
New_Text_data

Gives a video riff an empty text
================
*/
int New_Text_data(int riff_nr)
{
    int text_nr;

    text_nr = VT_get_free_slot();

    vid_text_ptr[text_nr] = NMF_alloc(sizeof(VIDEO_TEXT), 2, &vid_text_ptr[text_nr]);

    if (!vid_text_ptr[text_nr]) {
        return -1;
    }

    vid_riff_ptr[riff_nr]->video_text = text_nr;

    memset(vid_text_ptr[text_nr]->textline1, 0, 4);
    memset(vid_text_ptr[text_nr]->textline2, 0, 4);

    return 1;
}

/*
================
Change_Text_Size

Takes the size from the start of a library item's name
================
*/
void Change_Text_Size(char *name)
{
    int i;
    int height;
    char s[8];

    for (i = 0; i < strlen(name); i++) {
        if (name[i] == ' ') {
            strncpy(s, name, i);
            break;
        }
    }

    height = atoi(s);

    video_undo.text_height = vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->height;
    video_add_undo_redo(6);

    vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->height = height;
    changes_made = 1;
}

/*
================
Draw_Video_Text

Draws the text with the effect of its layer, then the coloured sprite over it
================
*/
void Draw_Video_Text(int texbp, VID_DRAW_EFFECTS *draw_fx, char draw_sprite, char mode, int x, int y, int w,
        int h, int z)
{
    int ratiox = 640 / w;
    int ratioy = 512 / h;

    SYNC_PATH("vid_text.c", 128);
    SetGsRegister(SCE_GS_TEX0_1, texbp | 0x24014000 | 0x2000000600000000L);

    g_pVidFuncs[draw_fx->layer_fx_nr](draw_fx->x1 / ratiox + x, draw_fx->y1 / ratioy + y, draw_fx->x2 / ratiox + x,
            draw_fx->y2 / ratioy + y, draw_fx->divisions_x, draw_fx->divisions_y, draw_fx->u0, draw_fx->v0, draw_fx->u1,
            draw_fx->v1, draw_fx->tile_u, draw_fx->tile_v,
            draw_fx->r | (draw_fx->g << 8) | (draw_fx->b << 16) | (draw_fx->a << 24), draw_fx->z + z, draw_fx->rotate_z,
            draw_fx->layer_fx_param_1, draw_fx->layer_fx_param_2, 1);
    SYNC_PATH("vid_text.c", 132);
    if (draw_sprite == 1) {
        g_pVidFuncs[draw_fx->layer_fx_nr](draw_fx->x1 / ratiox + x, draw_fx->y1 / ratioy + y, draw_fx->x2 / ratiox + x,
                draw_fx->y2 / ratioy + y, draw_fx->divisions_x, draw_fx->divisions_y, draw_fx->u0, draw_fx->v0,
                draw_fx->u1, draw_fx->v1, draw_fx->tile_u, draw_fx->tile_v,
                draw_fx->fade_sprite.r | (draw_fx->fade_sprite.g << 8) | (draw_fx->fade_sprite.b << 16)
                | (draw_fx->fade_sprite.a << 24), draw_fx->fade_sprite.z + z, draw_fx->rotate_z,
                draw_fx->layer_fx_param_1, draw_fx->layer_fx_param_2, 0);
    }
}

/*
================
Process_Video_Text

Prints a riff's text into the buffer for effects, and draws that on the screen
================
*/
void Process_Video_Text(int riff_nr, int x, int y, int w, int h, int z, VID_DRAW_EFFECTS *draw_fx, int mode)
{
    char textline[128];

    sprintf(textline, "%s\n%s", vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->textline1,
            vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->textline2);

    VF_FntPrint(textline, 0x80808080, vid_text_ptr[vid_riff_ptr[riff_nr]->video_text]->height, 1);

    FX_MoveRG2BA(0x2C00, 0x3100);
    FX_FillRGB();

    Draw_Video_Text(0x2C00, draw_fx, 1, (char) mode, x, y, w, h, z);
}

/*
================
update_icons_text_ed

Shows which layers are visible, and in red the one that is edited
================
*/
void update_icons_text_ed(void)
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
video_text_confirm

The keyboard is done: takes over the two lines
================
*/
void video_text_confirm(char *the_text1, char *the_text2)
{
    changes_made = 1;

    strcpy(video_undo.textline1, vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1);
    strcpy(video_undo.textline2, vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2);
    video_add_undo_redo(5);

    strcpy(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1, the_text1);
    strcpy(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2, the_text2);
}

/*
================
bring_out_the_keyboard_for_text_editing
================
*/
void bring_out_the_keyboard_for_text_editing(void)
{
    qwerty_slide_out();
    qwerty_set_text2(vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1,
            vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2);
    qwerty_set_confirm_callback2(video_text_confirm);
    qwerty_set_max_chars2(32, 32);
}

/*
================
cancel_text_ok
================
*/
void cancel_text_ok(void)
{
    modecontrol_change_mode(1);
    *controller1.OFFdelete_btn = 0;
    cancel = 1;
    text_riff = 1;
}

/*
================
confirm_text_ok
================
*/
void confirm_text_ok(void)
{
    modecontrol_change_mode(1);
    *controller1.OFFaccept_btn = 0;
    cancel = 0;
    text_riff = 1;
}

/*
================
process_buttons_text_ed

Handles the buttons, and cancel, which asks about changes
================
*/
void process_buttons_text_ed(void)
{
    int i;

    if (message_active || IsQwertyActive()) {
        return;
    }

    if (*controller1.OFFcancel_btn) {
        *controller1.OFFcancel_btn = 0;

        if (changes_made == 1) {
            Create_Message2(0, COMMIT_CHANGES_YES_NO, 1, 1, 1, confirm_text_ok, cancel_text_ok);
        } else {
            cancel_text_ok();
        }
    }

    Process_Button(video_ed_btn);
    Process_Button(stills_ed_btn);
    Process_Button(keyboard_button_1);
    Process_Button(keyboard_button_2);

    for (i = 0; i < 16; i++) {
        Process_Button(riff_block_blank[i]);
    }
    Process_Button(layer_toggle_1);
    Process_Button(layer_toggle_2);
    Process_Button(layer_toggle_3);
    Process_Button(layer_toggle_4);
    Process_Button(layer_toggle_e);
    Process_Button(fullscrn_preview_btn);
}

/*
================
draw_in_start_end_frame
================
*/
void draw_in_start_end_frame(void)
{
    char textline[128];    // unused in the original as well: the debug info and the stack frame have it

    sprintf(textline, "%s\n%s", vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline1,
            vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->textline2);

    VF_FntPrint(textline, 0x80808080, vid_text_ptr[vid_riff_ptr[edit_riff]->video_text]->height, 1);

    Video_frame_sprite(0x3100, video_start_frame_x + x_off_top, video_start_frame_y + y_off_top, video_width,
            video_height, 1800);
    Video_frame_sprite(0x3100, video_end_frame_x + x_off_top, video_end_frame_y + y_off_top, video_width,
            video_height, 1800);
}

/*
================
text_edit_loop

One frame of the editor
================
*/
void text_edit_loop(void)
{
    int x;
    int y;
    int w;
    int h;
    int z;

    workout_riff_pos();
    process_buttons_text_ed();
    update_icons_text_ed();

    x = VIDEO_ED_PREVIEW_X + x_off_bottom;
    y = VIDEO_ED_PREVIEW_Y + y_off_bottom;
    w = VIDEO_ED_PREVIEW_W;
    h = VIDEO_ED_PREVIEW_H;
    z = 2568;

    VS_Play_Routine(vid_edit_row + current_riff_pos, x, y, w, h, z, vid_edit_column, 0, 0, 0, 0, 0, 0);

    draw_in_start_end_frame();
}
