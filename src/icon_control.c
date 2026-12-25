// icon_control.c -- the parts of the screen that all editors share: spectrum, beat light, speed, times, title, memory
// bar and video preview

#include "common.h"

char Icons_created = 0;
int spectrum_modes = 130;
int mode_title = 1966608;
int over_full_screen = 0;
int TO_X = 457;
float scroll_x = 630.0f;
int scroll_y = 50;
char track_edit_mode = 1;
short *speccy_address = NULL;
int bpm_light = 0;
float val = 0.0f;
float the_val = 0.25f;
ICON_CONTROL_ICONS ic_icons[5];
char sname[32];
int bpm_at_pointer;
int bpm_nrs[3];
int bpm_ico[7];
int bpm_base_ico;
int status0_ico;
int status1_ico[6];
int status2_ico;
int status3_ico[11];
int status4_ico;
int status5_ico[3];
int lib_arrow_up_ico[5];
int lib_arrow_down_ico[5];
int mode_name;
char scroll_name[32];
static float icon_flasher;

/*
================
reactivate_all_icons_but_savesess
================
*/
void reactivate_all_icons_but_savesess(void)
{
    ic_icons[1].activated = 1;
    ic_icons[2].activated = 1;
    ic_icons[0].activated = 1;
    ic_icons[3].activated = 1;
    ic_icons[4].activated = 1;
    ic_icons[5].activated = 1;    // BUG: there are five icons, so this writes behind the array
}

/*
================
deactivate_all_icons_but_savesess
================
*/
void deactivate_all_icons_but_savesess(void)
{
    ic_icons[1].activated = 0;
    ic_icons[2].activated = 0;
    ic_icons[0].activated = 0;
    ic_icons[3].activated = 0;
    ic_icons[4].activated = 0;
    ic_icons[5].activated = 0;    // BUG: as above
}

/*
================
set_title_click_action
================
*/
void set_title_click_action(void (*on_click)())
{
    ic_icons[4].btn->on_click = on_click;
}

/*
================
set_scroll_name
================
*/
void set_scroll_name(char *name)
{
    strncpy(scroll_name, name, 32);
}

/*
================
Set_Bpm_Light

Lights up the lamp of a beat. The two before it still glow
================
*/
void Set_Bpm_Light(int beat)
{
    int i;
    int beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;

    for (i = 0; i < 7; i++) {
        BF_IconEditRGBA(bpm_ico[i], 0xFFDF28);
    }

    for (i = 0; i < 7; i++) {
        if (i == beat) {
            switch (i) {
            case 0:
                BF_IconEditRGBA(bpm_ico[0], 0x80FFDF28);
                BF_IconEditRGBA(bpm_ico[beats_per_bar - 1], 0x20FFDF28);
                BF_IconEditRGBA(bpm_ico[beats_per_bar - 2], 0x10FFDF28);
                break;
            case 1:
                BF_IconEditRGBA(bpm_ico[1], 0x80FFDF28);
                BF_IconEditRGBA(bpm_ico[0], 0x20FFDF28);
                BF_IconEditRGBA(bpm_ico[beats_per_bar - 1], 0x10FFDF28);
                break;
            default:
                BF_IconEditRGBA(bpm_ico[i], 0x80FFDF28);
                BF_IconEditRGBA(bpm_ico[i - 1], 0x20FFDF28);
                BF_IconEditRGBA(bpm_ico[i - 2], 0x10FFDF28);
                break;
            }
        }
    }
}

/*
================
Set_Bpm_At_Pointer
================
*/
void Set_Bpm_At_Pointer(int bpm)
{
    bpm_at_pointer = bpm;
}

/*
================
Remove_icon
================
*/
int Remove_icon(int index, int mode)
{
    ic_icons[index].visible = 0;
    return 1;
}

/*
================
Reenstate_icon
================
*/
int Reenstate_icon(int index, int mode)
{
    ic_icons[index].visible = 1;
    return 1;
}

/*
================
Deactivate_icon
================
*/
int Deactivate_icon(int index, int mode)
{
    ic_icons[index].activated = 0;
    return 1;
}

/*
================
Activate_icon
================
*/
int Activate_icon(int index, int mode)
{
    ic_icons[index].activated = 1;
    return 1;
}

/*
================
create_icon
================
*/
int create_icon(int index, int x, int y, int z, int r, int g, int b)
{
    int icon_ind;

    icon_ind = BF_IconPrint(index, x, y, z, (g << 8) | r | (b << 16) | 0x80000000, 0);
    return icon_ind;
}

/*
================
create_ic_icon
================
*/
void create_ic_icon(int ic_icon_index, int icon_ind, int x, int y, int z, int w, int h, int r, int g, int b,
        int mode_visible, int mode_active, void (*on_click)(), int tool_tip)
{
    ic_icons[ic_icon_index].btn = Create_Button(x - 5, y - 5, w + 5, h + 5, on_click, NULL, NULL, NULL, 1,
            NULL, tool_tip);
    ic_icons[ic_icon_index].icon = create_icon(icon_ind, x, y, z, r, g, b);
    ic_icons[ic_icon_index].x = x;
    ic_icons[ic_icon_index].y = y;
    ic_icons[ic_icon_index].w = w;
    ic_icons[ic_icon_index].h = h;
    ic_icons[ic_icon_index].r = r;
    ic_icons[ic_icon_index].g = g;
    ic_icons[ic_icon_index].b = b;
    ic_icons[ic_icon_index].activated = 1;
    ic_icons[ic_icon_index].visible = 1;
    ic_icons[ic_icon_index].mode_active = mode_active;
    ic_icons[ic_icon_index].mode_visible = mode_visible;
}

/*
================
Do_the_swirl

The lamps go round while no song plays
================
*/
void Do_the_swirl(void)
{
    int i;

    bpm_light = (int) (val += the_val);
    bpm_light %= 7;

    for (i = 0; i < 7; i++) {
        BF_IconEditRGBA(bpm_ico[i], 0xFFDF28);
    }

    for (i = 0; i < 7; i++) {
        if (i == bpm_light) {
            if (i > 0) {
                BF_IconEditRGBA(bpm_ico[i - 1], 0x40FFDF28);
            } else {
                BF_IconEditRGBA(bpm_ico[6], 0x40FFDF28);
            }
            if (i >= 2) {
                BF_IconEditRGBA(bpm_ico[i - 2], 0x20FFDF28);
            } else {
                if (i == 0) {
                    BF_IconEditRGBA(bpm_ico[5], 0x20FFDF28);
                }
                if (i == 1) {
                    BF_IconEditRGBA(bpm_ico[6], 0x20FFDF28);
                }
            }

            BF_IconEditRGBA(bpm_ico[i], 0x80FFDF28);
            i++;
        }
    }
}

/*
================
Draw_Title

The frame of the status line, the lamps and the digits of the speed
================
*/
void Draw_Title(void)
{
    int width_status[6];
    int ico_x = 325;

    BF_IconGetSize(ICON_STATUS0, width_status, NULL);
    BF_IconGetSize(ICON_STATUS1, &width_status[1], NULL);
    BF_IconGetSize(ICON_STATUS2, &width_status[2], NULL);
    BF_IconGetSize(ICON_STATUS3, &width_status[3], NULL);
    BF_IconGetSize(ICON_STATUS4, &width_status[4], NULL);
    BF_IconGetSize(ICON_STATUS5, &width_status[5], NULL);

    status0_ico = create_icon(ICON_STATUS0, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[0];
    status1_ico[0] = create_icon(ICON_STATUS1, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[1];
    status1_ico[1] = create_icon(ICON_STATUS1, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[1];
    status1_ico[2] = create_icon(ICON_STATUS1, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[1];
    status1_ico[3] = create_icon(ICON_STATUS1, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[1];
    status1_ico[4] = create_icon(ICON_STATUS1, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[1];
    status1_ico[5] = create_icon(ICON_STATUS1, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[1];
    status2_ico = create_icon(ICON_STATUS2, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[2];
    status3_ico[0] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[1] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[2] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[3] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[4] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[5] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[6] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[7] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[8] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[9] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status3_ico[10] = create_icon(ICON_STATUS3, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[3];
    status4_ico = create_icon(ICON_STATUS4, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[4];
    status5_ico[0] = create_icon(ICON_STATUS5, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[5];
    status5_ico[1] = create_icon(ICON_STATUS5, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[5];
    status5_ico[2] = create_icon(ICON_STATUS5, ico_x, 34, 2305, 40, 223, 255);
    ico_x += width_status[5];

    bpm_ico[6] = create_icon(ICON_BPM0, 250, 21, 2305, 40, 223, 255);
    bpm_ico[5] = create_icon(ICON_BPM1, 282, 23, 2305, 40, 223, 255);
    bpm_ico[4] = create_icon(ICON_BPM2, 294, 29, 2305, 40, 223, 255);
    bpm_ico[3] = create_icon(ICON_BPM3, 285, 42, 2305, 40, 223, 255);
    bpm_ico[2] = create_icon(ICON_BPM4, 264, 47, 2305, 40, 223, 255);
    bpm_ico[1] = create_icon(ICON_BPM5, 232, 49, 2305, 40, 223, 255);
    bpm_ico[0] = create_icon(ICON_BPM6, 214, 31, 2305, 40, 223, 255);
    bpm_base_ico = create_icon(ICON_BPM_BASE, 210, 19, 2305, 40, 223, 255);

    bpm_nrs[0] = BF_IconPrint(ICON_NUMBER0, 240, 31, 2305, 0x80FFDF28, 0);
    bpm_nrs[1] = BF_IconPrint(ICON_NUMBER0, 253, 31, 2305, 0x80FFDF28, 0);
    bpm_nrs[2] = BF_IconPrint(ICON_NUMBER0, 266, 31, 2305, 0x80FFDF28, 0);

    Icons_created = 1;
}

/*
================
Dont_Draw_Title
================
*/
void Dont_Draw_Title(void)
{
    int i;

    // BUG: there are three digits. The others are what lies behind the array
    for (i = 0; i < 7; i++) {
        BF_IconUnPrint(&bpm_nrs[i]);
    }

    for (i = 0; i < 7; i++) {
        BF_IconUnPrint(&bpm_ico[i]);
    }

    BF_IconUnPrint(&bpm_base_ico);

    BF_IconUnPrint(&status0_ico);

    for (i = 0; i < 6; i++) {
        BF_IconUnPrint(&status1_ico[i]);
    }
    BF_IconUnPrint(&status2_ico);

    for (i = 0; i < 11; i++) {
        BF_IconUnPrint(&status3_ico[i]);
    }
    BF_IconUnPrint(&status4_ico);

    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&status5_ico[i]);
    }
    for (i = 0; i < 5; i++) {
        BF_IconUnPrint(&lib_arrow_up_ico[i]);
        BF_IconUnPrint(&lib_arrow_down_ico[i]);
    }

    Icons_created = 0;
}

/*
================
full_screen_video_on_over
================
*/
void full_screen_video_on_over(struct _BUTTON_ *btn)
{
    over_full_screen = 1;
}

/*
================
full_screen_video_on_not_over
================
*/
void full_screen_video_on_not_over(struct _BUTTON_ *btn)
{
    over_full_screen = 0;
}

/*
================
init_icon_control
================
*/
void init_icon_control(void)
{
    create_ic_icon(1, ICON_VUMODETOP, 335, 422, 2900, 25, 21, 40, 223, 255, 130, 130, vumodeup, TOOL_TIP_0059);
    create_ic_icon(2, ICON_VUMODEBOTTOM, 335, 451, 2900, 25, 21, 40, 223, 255, 130, 130, vumodedown, TOOL_TIP_0060);
    create_ic_icon(0, ICON_VUMODEMID, 334, 436, 2900, 13, 21, 40, 223, 255, 130, 130, vumodereset, TOOL_TIP_0062);
    create_ic_icon(3, -1, preview_x, preview_y, 0, 104, 68, 0, 0, 0, 0, 2, Go_full_screen, TOOL_TIP_0066);
    create_ic_icon(4, -1, TO_X, scroll_y, 0, 630 - TO_X, 30, 0, 0, 0, 97774, 97774, NULL, TOOL_TIP_0067);

    Change_Button_Parameters(ic_icons[3].btn, ic_icons[3].btn->x >> 4, ic_icons[3].btn->y >> 4,
            ic_icons[3].btn->width >> 4, ic_icons[3].btn->height >> 4, ic_icons[3].btn->on_click,
            ic_icons[3].btn->on_release, full_screen_video_on_over, full_screen_video_on_not_over,
            ic_icons[3].btn->is_gravity, ic_icons[3].btn->on_accept);

    create_equalizer(360, 415, 2900, 280, 55, 0, 23, 9, 4, 3, 10, 20, 20, 1);
    Draw_Title();
}

/*
================
Update_icon_control_Pos_in

Moves the icons with the mode that slides out
================
*/
void Update_icon_control_Pos_in(void)
{
    int z;
    int y;
    int x;
    int x1;
    int y1;
    int z1;

    x = mode_coordinates[current_mode].cur[0].X;
    y = mode_coordinates[current_mode].cur[0].Y;
    z = mode_coordinates[current_mode].def[0].constZ;

    x1 = mode_coordinates[current_mode].cur[1].X;
    y1 = mode_coordinates[current_mode].cur[1].Y;
    z1 = mode_coordinates[current_mode].def[1].constZ;

    switch (current_mode) {
    case 1:
        BF_IconEditXYZ(ic_icons[1].icon, x1 + 335, y1 + 422, 2900, 0);
        BF_IconEditXYZ(ic_icons[2].icon, x1 + 335, y1 + 451, 2900, 0);
        BF_IconEditXYZ(ic_icons[0].icon, x1 + 334, y1 + 436, 2900, 0);
        set_equalizer_xy(x1 + 360, y1 + 415);
        break;
    case 3:
        break;
    case 6:
        BF_IconEditXYZ(ic_icons[1].icon, x1 + 335, y1 + 422, 2900, 0);
        BF_IconEditXYZ(ic_icons[2].icon, x1 + 335, y1 + 451, 2900, 0);
        BF_IconEditXYZ(ic_icons[0].icon, x1 + 334, y1 + 436, 2900, 0);
        set_equalizer_xy(x1 + 360, y1 + 415);
        break;
    case 8:
        BF_IconEditXYZ(ic_icons[1].icon, x1 + 335, y1 + 422, 2900, 0);
        BF_IconEditXYZ(ic_icons[2].icon, x1 + 335, y1 + 451, 2900, 0);
        BF_IconEditXYZ(ic_icons[0].icon, x1 + 334, y1 + 436, 2900, 0);
        set_equalizer_xy(x1 + 360, y1 + 415);
        break;
    case 5:
        BF_IconEditXYZ(ic_icons[1].icon, x1 + 335, y1 + 422, 2900, 0);
        BF_IconEditXYZ(ic_icons[2].icon, x1 + 335, y1 + 451, 2900, 0);
        BF_IconEditXYZ(ic_icons[0].icon, x1 + 334, y1 + 436, 2900, 0);
        set_equalizer_xy(x1 + 360, y1 + 415);
        break;
    }
}

/*
================
Update_icon_control_Pos_out

Moves them with the mode that slides in
================
*/
void Update_icon_control_Pos_out(void)
{
    int x;
    int y;
    int z;
    int x1;
    int y1;
    int z1;

    x = mode_coordinates[new_mode].cur[0].X;
    y = mode_coordinates[new_mode].cur[0].Y;
    z = mode_coordinates[new_mode].def[0].constZ;

    x1 = mode_coordinates[new_mode].cur[1].X;
    y1 = mode_coordinates[new_mode].cur[1].Y;
    z1 = mode_coordinates[new_mode].def[1].constZ;

    if (new_mode != 1) {
        return;
    }

    BF_IconEditXYZ(ic_icons[1].icon, x1 + 335, y1 + 422, 2900, 0);
    BF_IconEditXYZ(ic_icons[2].icon, x1 + 335, y1 + 451, 2900, 0);
    BF_IconEditXYZ(ic_icons[0].icon, x1 + 334, y1 + 436, 2900, 0);
    set_equalizer_xy(x1 + 360, y1 + 415);
    return;
}

/*
================
Display_Play_time

Shows how long the song has played, and the time at the row under the pointer
================
*/
void Display_Play_time(void)
{
    char s[32];
    int mins_pointer;
    int secs_pointer;
    int huns_pointer;
    int column;
    int row;
    int acc_bpm;
    float av_bpm;
    float beats_per_bar;
    float time_beat;

    column = 0;
    row = 0;
    acc_bpm = 0;
    av_bpm = 0.0f;
    beats_per_bar = 0.0f;
    time_beat = 0.0f;

    sprintf(s, "%02d:%02d:%02d", playtime_mm, playtime_ss, playtime_hh);
    BF_FntPrint(s, 328, 50, 2305, 0x80FFDF28, FONT_SIZE_NORM);

    if (current_mode == 1) {
        if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            grid_get_row_column_at_cursor(song_grid, pointer.x >> 4, pointer.y >> 4, &row, &column, NULL,
                    NULL, NULL, NULL);
        } else if (over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            grid_get_row_column_at_cursor(video_grid, pointer.x >> 4, pointer.y >> 4, &row, &column, NULL,
                    NULL, NULL, NULL);
        } else if (over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)) {
            grid_get_row_column_at_cursor(fx_grid, pointer.x >> 4, pointer.y >> 4, &row, &column, NULL,
                    NULL, NULL, NULL);
        } else if (over_grid(number_grid, pointer.x >> 4, pointer.y >> 4)) {
            grid_get_row_column_at_cursor(number_grid, pointer.x >> 4, pointer.y >> 4, &row, &column, NULL,
                    NULL, NULL, NULL);
        }
    } else if (current_mode == 2) {
        if (over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4)) {
            grid_get_row_column_at_cursor(riff_grid, pointer.x >> 4, pointer.y >> 4, &row, &column, NULL,
                    NULL, NULL, NULL);
        }
    } else {
        row = 0;
    }

    time_beat = 0.0f;
    if (row > 0) {
        if (current_mode == 2) {
            acc_bpm = current_bpm;
            beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;
            av_bpm = acc_bpm;
            time_beat = beats_per_bar / (av_bpm / 60.0f) * 100.0f * row;
            time_beat /= PS_get_notes_per_bar() * riff_edit_zoom;
        } else {
            acc_bpm = get_bpm_fast_lookup(row);
            beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;
            av_bpm = acc_bpm / (row + 1);
            time_beat = beats_per_bar / (av_bpm / 60.0f) * 100.0f * row;
        }
    }

    mins_pointer = (int) (time_beat / 6000.0f) % 60;
    secs_pointer = (int) (time_beat / 100.0f) % 60;
    huns_pointer = (int) time_beat % 100;

    sprintf(s, "%02d:%02d:%02d", mins_pointer, secs_pointer, huns_pointer);
    BF_FntPrint(s, 390, 54, 2305, 0x80FFDF28, FONT_SIZE_SMALLER);
}

/*
================
Display_current_data
================
*/
void Display_current_data(void)
{
    int scroll_width;

    switch (current_mode) {
    case 1:
        if (trackedit_mode == 4) {
            mode_name = AUTO_GEN_VIDEO;
        } else if (trackedit_mode == 2) {
            mode_name = EFFECTS_EDITOR;
        } else if (trackedit_mode == 1) {
            mode_name = BPM_EDITOR;
        } else if (trackedit_mode == 3) {
            mode_name = VOLUME_EDITOR;
        } else if (trackedit_mode == 0) {
            mode_name = TRACK_EDITOR;
        }
        break;
    case 2:
        mode_name = RIFF_EDITOR;
        break;
    case 3:
        mode_name = VIDEO_EDITOR;
        break;
    case 5:
        mode_name = HUM_A_TUNE;
        break;
    case 6:
        mode_name = SAMPLER;
        break;
    case 7:
        mode_name = BLOCK_SIZE;
        break;
    case 8:
        mode_name = MIXER_LAYER;
        break;
    case 10:
        mode_name = TRACK_EDITOR;
        break;
    case 11:
        mode_name = TEXT_EDITOR;
        break;
    case 12:
        mode_name = STILLS_EDITOR;
        break;
    case 13:
        mode_name = VIDEO_EFFECT_EDITOR;
        break;
    case 14:
        mode_name = INSTRUMENT_EDITOR;
        break;
    case 16:
        mode_name = MEMORY_CARD_MANAGER;
        break;
    case 0:
    case 4:
        return;
    }
    BF_SetCachedPrint();
    SetScissor(TO_X, scroll_y - 2, 630, scroll_y + 20);
    BF_FntPrintWide(scroll_name, (int) scroll_x, scroll_y, 2305, 0x80FFDF28, FONT_SIZE_SMALLER);
    BF_PrintCached();

    SetScissor(0, 0, 640, 512);
    BF_IconEditIcon(bpm_nrs[0], bpm_at_pointer / 100 % 10 + ICON_NUMBER0);
    BF_IconEditIcon(bpm_nrs[1], bpm_at_pointer / 10 % 10 + ICON_NUMBER0);
    BF_IconEditIcon(bpm_nrs[2], bpm_at_pointer % 10 + ICON_NUMBER0);

    if (new_mode == 0) {
        BF_FntPrintRight(language[mode_name].string, 630, 20, 2305, 0x80FFDF28, FONT_SIZE_NORM);
    }
    memorybar();

    Display_Play_time();

    scroll_width = BF_FntWidth(scroll_name, FONT_SIZE_SMALLER, 2);
    if (scroll_width + scroll_x < TO_X) {
        scroll_x = 630.0f;
    } else {
        scroll_x -= 0.5;
    }
}

int lees_debug_bollocks = 1;

SPRITE_LIST *memorybar_spr;

/*
================
icon_control_loop

One frame. Icons fade when the next mode doesn't have them
================
*/
void icon_control_loop(float fade)
{
    int i;
    int pos;
    float icon_flash;
    int alp;
    unsigned char def_alpha;

    if (IsQwertyActive()) {
        def_alpha = -128 - (IsQwertyActive() >> 1);
    } else {
        def_alpha = 128;
    }
    for (i = 0; i < 5; i++) {
        if (ic_icons[i].visible == 0) {
            BF_IconEditRGBA(ic_icons[i].icon, ic_icons[i].r | (ic_icons[i].g << 8) | (ic_icons[i].b << 16));
        } else if (ic_icons[i].activated == 0) {
            BF_IconEditRGBA(ic_icons[i].icon, ic_icons[i].r | (ic_icons[i].g << 8) | (ic_icons[i].b << 16)
                    | 0x40000000);
        } else if (((ic_icons[i].mode_active >> current_mode) & 1) && ic_icons[i].btn->on_click) {
            BF_IconEditRGBA(ic_icons[i].icon, ic_icons[i].r | (ic_icons[i].g << 8) | (ic_icons[i].b << 16)
                    | (def_alpha << 24));
            if ((i == 4 && playing_song == 0 && !IsQwertyActive()) || (i != 4 && !IsQwertyActive())) {
                Process_Button(ic_icons[i].btn);
            }
        } else if (!((ic_icons[i].mode_visible >> current_mode) & 1)) {
            BF_IconEditRGBA(ic_icons[i].icon, ic_icons[i].r | (ic_icons[i].g << 8) | (ic_icons[i].b << 16));
        }
        if (((ic_icons[i].mode_active >> current_mode) & 1) && new_mode
                && !((ic_icons[i].mode_active >> new_mode) & 1)) {
            alp = def_alpha - mode_coordinates[new_mode].alpha;
            if (alp < 64) {
                alp = 64;
            }
            BF_IconEditRGBA(ic_icons[i].icon, ic_icons[i].r | (ic_icons[i].g << 8) | (ic_icons[i].b << 16)
                    | (alp << 24));
        }

        if (!((ic_icons[i].mode_active >> current_mode) & 1) && new_mode
                && ((ic_icons[i].mode_active >> new_mode) & 1)) {
            alp = mode_coordinates[new_mode].alpha;
            if (alp < 64) {
                alp = 64;
            }
            BF_IconEditRGBA(ic_icons[i].icon, ic_icons[i].r | (ic_icons[i].g << 8) | (ic_icons[i].b << 16)
                    | (alp << 24));
        }
    }

    icon_flasher += 0.25132743f;
    icon_flash = sinf(icon_flasher) * 64.0f + 125.0f;

    if (((spectrum_modes >> current_mode) & 1) && !((spectrum_modes >> new_mode) & 1)) {
        alp = def_alpha - mode_coordinates[new_mode].alpha;
        if (alp < 64) {
            alp = 64;
        }
        spectrum_change_alpha(alp);
    } else if (!((spectrum_modes >> current_mode) & 1) && ((spectrum_modes >> new_mode) & 1)) {
        alp = mode_coordinates[new_mode].alpha;
        if (alp < 64) {
            alp = 64;
        }
        spectrum_change_alpha(alp);
    }
    if (((spectrum_modes >> current_mode) & 1) || ((spectrum_modes >> new_mode) & 1)) {
        static int check_frame = 0;

        if (frame_cnt != check_frame) {
            scePrintf("SKIPPED A FRAME\n");
        }
        check_frame = frame_cnt + 1;

        draw_spectrum(g_numSamples);
    } else if (lees_debug_bollocks == 0) {
        ASSERT(0);
    }
    if (!((mode_title >> current_mode) & 1)) {
        if (playing_song == 0) {
            Do_the_swirl();
        }
        Display_current_data();
        if (Icons_created == 0) {
            Draw_Title();
        }
    } else if (Icons_created == 1) {
        Dont_Draw_Title();
    }
    if (((2 >> current_mode) & 1) && trackedit_mode == 0) {
        if (playing_song) {
            pos = PS_song_position;
        } else {
            pos = -1;
            if (new_mode == 0 && ((2 >> new_mode) & 1)) {
                preview_x = mode_coordinates[new_mode].cur[1].X + 203;
                preview_y = mode_coordinates[new_mode].cur[1].Y + 402;
            } else {
                preview_x = mode_coordinates[current_mode].cur[1].X + 203;
                preview_y = mode_coordinates[current_mode].cur[1].Y + 402;
            }
        }
        if (new_mode == 0) {
            Draw_video_preview(pos, -1, preview_x, preview_y, 104, 68, 2900, 1);
        }
    }
}

/*
================
memorybar

The two ends of the bar are the memory that samples and films use
================
*/
void memorybar(void)
{
    int audio_width;
    int video_width;

    if (!memorybar_spr) {
        memorybar_spr = create_sprite_list(3, 16, 16);
    }
    memorybar_spr->nr_sprites = 2;

    audio_width = (int) (nm_counters[1].used_mem * (1.0f / 0x1200000) * 218.0f);
    video_width = (int) (nm_counters[2].used_mem * (1.0f / 0x1200000) * 218.0f);

    memorybar_spr->sprite_set->sprite_list[0].xyz1.x = (369 << 4) + 27648;
    memorybar_spr->sprite_set->sprite_list[0].xyz1.y = (42 << 4) + 28672;
    memorybar_spr->sprite_set->sprite_list[0].xyz1.z = 2315;

    memorybar_spr->sprite_set->sprite_list[0].xyz2.x = ((audio_width + 369) << 4) + 27648;
    memorybar_spr->sprite_set->sprite_list[0].xyz2.y = (46 << 4) + 28672;
    memorybar_spr->sprite_set->sprite_list[0].xyz2.z = 2315;

    memorybar_spr->sprite_set->sprite_list[0].rgb.r = 40;
    memorybar_spr->sprite_set->sprite_list[0].rgb.g = 223;
    memorybar_spr->sprite_set->sprite_list[0].rgb.b = 255;
    memorybar_spr->sprite_set->sprite_list[0].rgb.a = 255;

    memorybar_spr->sprite_set->sprite_list[1].xyz1.x = (587 << 4) + 27648;
    memorybar_spr->sprite_set->sprite_list[1].xyz1.y = (42 << 4) + 28672;
    memorybar_spr->sprite_set->sprite_list[1].xyz1.z = 2315;

    memorybar_spr->sprite_set->sprite_list[1].xyz2.x = ((587 - video_width) << 4) + 27648;
    memorybar_spr->sprite_set->sprite_list[1].xyz2.y = (46 << 4) + 28672;
    memorybar_spr->sprite_set->sprite_list[1].xyz2.z = 2315;

    memorybar_spr->sprite_set->sprite_list[1].rgb.r = 223;
    memorybar_spr->sprite_set->sprite_list[1].rgb.g = 40;
    memorybar_spr->sprite_set->sprite_list[1].rgb.b = 40;
    memorybar_spr->sprite_set->sprite_list[1].rgb.a = 255;

    render_sprite_list(memorybar_spr);
}
