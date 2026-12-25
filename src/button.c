// button.c -- areas of the screen that react to the pointer, and their tool tips

#include "common.h"

BUTTON *lastbtn_over = NULL;
SPRITE_LIST *tool_tip_bgnd = NULL;
int last_button_frame = 0;
int TT_show_count = 0;
int TT_show_string_on = 0;
int draw_tool_tip;
char TT_display_string[256];

/*
================
_TT_show_string

Draws this frame's tool tip next to the pointer, moved so that it stays on the screen
================
*/
void _TT_show_string(void)
{
    int width;
    int x_adjust;
    int y_adjust;

    if (tutorialmode && notooltip) {
        return;
    }
    if (TT_show_string_on == 1) {
        width = BF_FntWidth(TT_display_string, FONT_SIZE_NORM, 1);

        x_adjust = 40;
        y_adjust = 40;
        if ((pointer.x >> 4) + x_adjust + width + 24 >= 641) {
            x_adjust = 616 - ((pointer.x >> 4) + x_adjust + width * 2);
        }
        if ((pointer.y >> 4) + y_adjust + 20 >= 481) {
            y_adjust = 460 - ((pointer.y >> 4) + y_adjust);
        }

        if ((pointer.x >> 4) + x_adjust < 20) {
            x_adjust = 20 - (pointer.x >> 4);
        }
        tool_tip_bgnd->sprite_set->sprite_list[0].xyz1.x = pointer.x + ((x_adjust - 4) << 4) + 27648;
        tool_tip_bgnd->sprite_set->sprite_list[0].xyz1.y = (((pointer.y >> 4) + y_adjust) << 4) + 28672;
        tool_tip_bgnd->sprite_set->sprite_list[0].xyz2.x = tool_tip_bgnd->sprite_set->sprite_list[0].xyz1.x
                + ((width + 4) << 4);
        tool_tip_bgnd->sprite_set->sprite_list[0].xyz2.y = tool_tip_bgnd->sprite_set->sprite_list[0].xyz1.y + 320;
        render_sprite_list(tool_tip_bgnd);

        BF_SetCachedPrint();
        BF_FntPrint(TT_display_string, (pointer.x >> 4) + x_adjust, (pointer.y >> 4) + y_adjust, 64002, 0x80FFFFFF,
                FONT_SIZE_NORM);
        BF_PrintCached();

        TT_show_string_on = 0;
    }
}

/*
================
TT_show_string
================
*/
void TT_show_string(char *s)
{
    strncpy(TT_display_string, s, 256);
    TT_show_string_on = 1;
}

/*
================
TT_show_riff_name

Shows the name of the riff or instrument in the grid under the pointer
================
*/
void TT_show_riff_name(int x, int y)
{
    int riff_nr;
    int row;
    int column;

    if (message_active) {
        return;
    }
    if (current_doughnut) {
        return;
    }
    if (current_mode == 1) {
        if (over_grid(song_grid, x, y)) {
            if (grid_get_row_column_at_cursor(song_grid, x, y, &row, &column, NULL, NULL, NULL, NULL)) {
                riff_nr = get_song_info(row, column) & 0x3FFF;
                if (riff_nr > 0) {
                    TT_show_string(riff_ptr[riff_nr]->riff_name);
                }
            }
        } else if (over_grid(video_grid, x, y)) {
            if (grid_get_row_column_at_cursor(video_grid, x, y, &row, &column, NULL, NULL, NULL, NULL)) {
                riff_nr = get_video_info(row, column) & 0x3FFF;
                if (riff_nr > 0) {
                    TT_show_string(vid_riff_ptr[riff_nr]->riff_name);
                }
            }
        }
        return;
    }
    if (current_mode == 2) {
        if (over_grid(riff_grid, x, y)) {
            if (grid_get_row_column_at_cursor(riff_grid, x, y, &row, &column, NULL, NULL, NULL, NULL)) {
                riff_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);
                if (riff_nr > -1) {
                    TT_show_string(instrument_ptr[note_ptr[riff_nr]->instrument]->name);
                }
            }
        }
    }
}

TOOL_TIP_CHANGE tool_tip_hum_rules_button[4][1] = {
    { { TOOL_TIP_0029, TOOL_TIP_0305 } },
    { { TOOL_TIP_0029, TOOL_TIP_0306 } },
    { { TOOL_TIP_0029, TOOL_TIP_0307 } },
    { { TOOL_TIP_0029, TOOL_TIP_0308 } }
};

TOOL_TIP_CHANGE tool_tip_sound_fx_editor[4][6] = {
    {
        { TOOL_TIP_0176, TOOL_TIP_0281 },
        { TOOL_TIP_0177, TOOL_TIP_0282 },
        { TOOL_TIP_0178, TOOL_TIP_0283 },
        { TOOL_TIP_0179, TOOL_TIP_0284 },
        { TOOL_TIP_0180, TOOL_TIP_0285 },
        { TOOL_TIP_0181, TOOL_TIP_0286 }
    },
    {
        { TOOL_TIP_0179, TOOL_TIP_0290 },
        { TOOL_TIP_0180, TOOL_TIP_0291 },
        { TOOL_TIP_0181, TOOL_TIP_0292 },
        { TOOL_TIP_0176, TOOL_TIP_0287 },
        { TOOL_TIP_0177, TOOL_TIP_0288 },
        { TOOL_TIP_0178, TOOL_TIP_0289 }
    },
    {
        { TOOL_TIP_0176, TOOL_TIP_0293 },
        { TOOL_TIP_0177, TOOL_TIP_0294 },
        { TOOL_TIP_0178, TOOL_TIP_0295 },
        { TOOL_TIP_0179, TOOL_TIP_0296 },
        { TOOL_TIP_0180, TOOL_TIP_0297 },
        { TOOL_TIP_0181, TOOL_TIP_0298 }
    },
    {
        { TOOL_TIP_0176, TOOL_TIP_0299 },
        { TOOL_TIP_0177, TOOL_TIP_0300 },
        { TOOL_TIP_0178, TOOL_TIP_0301 },
        { TOOL_TIP_0179, TOOL_TIP_0302 },
        { TOOL_TIP_0180, TOOL_TIP_0303 },
        { TOOL_TIP_0181, TOOL_TIP_0304 }
    }
};

TOOL_TIP_CHANGE tool_tip_library_button[9][5] = {
    {
        { TOOL_TIP_0041, TOOL_TIP_0257 },
        { TOOL_TIP_0042, TOOL_TIP_0258 },
        { TOOL_TIP_0043, TOOL_TIP_0259 },
        { TOOL_TIP_0044, TOOL_TIP_0260 },
        { TOOL_TIP_0045, TOOL_TIP_0261 }
    },
    {
        { TOOL_TIP_0041, TOOL_TIP_0262 },
        { TOOL_TIP_0042, TOOL_TIP_0263 },
        { TOOL_TIP_0043, TOOL_TIP_0264 },
        { TOOL_TIP_0044, NO_MESSAGE },
        { TOOL_TIP_0045, TOOL_TIP_0265 }
    },
    {
        { TOOL_TIP_0041, TOOL_TIP_0266 },
        { TOOL_TIP_0042, TOOL_TIP_0267 },
        { TOOL_TIP_0043, TOOL_TIP_0268 },
        { TOOL_TIP_0044, TOOL_TIP_0269 },
        { TOOL_TIP_0045, NO_MESSAGE }
    },
    {
        { TOOL_TIP_0041, TOOL_TIP_0270 },
        { TOOL_TIP_0042, TOOL_TIP_0271 },
        { TOOL_TIP_0043, NO_MESSAGE },
        { TOOL_TIP_0044, TOOL_TIP_0272 },
        { TOOL_TIP_0045, NO_MESSAGE }
    },
    {
        { TOOL_TIP_0041, NO_MESSAGE },
        { TOOL_TIP_0042, NO_MESSAGE },
        { TOOL_TIP_0043, NO_MESSAGE },
        { TOOL_TIP_0044, NO_MESSAGE },
        { TOOL_TIP_0045, NO_MESSAGE }
    },
    {
        { TOOL_TIP_0041, NO_MESSAGE },
        { TOOL_TIP_0042, NO_MESSAGE },
        { TOOL_TIP_0043, NO_MESSAGE },
        { TOOL_TIP_0044, NO_MESSAGE },
        { TOOL_TIP_0045, NO_MESSAGE }
    },
    {
        { TOOL_TIP_0041, TOOL_TIP_0273 },
        { TOOL_TIP_0042, TOOL_TIP_0274 },
        { TOOL_TIP_0043, TOOL_TIP_0275 },
        { TOOL_TIP_0044, TOOL_TIP_0276 },
        { TOOL_TIP_0045, NO_MESSAGE }
    },
    {
        { TOOL_TIP_0041, NO_MESSAGE },
        { TOOL_TIP_0042, NO_MESSAGE },
        { TOOL_TIP_0043, NO_MESSAGE },
        { TOOL_TIP_0044, NO_MESSAGE },
        { TOOL_TIP_0045, NO_MESSAGE }
    },
    {
        { TOOL_TIP_0041, TOOL_TIP_0277 },
        { TOOL_TIP_0042, TOOL_TIP_0278 },
        { TOOL_TIP_0043, TOOL_TIP_0279 },
        { TOOL_TIP_0044, TOOL_TIP_0280 },
        { TOOL_TIP_0045, NO_MESSAGE }
    }
};

TOOL_TIP_HEADER tool_tip_rules[] = {
    { tool_tip_hum_rules_button[0], 4, 1, 0 },
    { tool_tip_sound_fx_editor[0], 5, 6, 0 },
    { tool_tip_library_button[0], 9, 5, 0 }
};

/*
================
Button_Reset_Last
================
*/
void Button_Reset_Last(void)
{
    lastbtn_over = NULL;
}

/*
================
ToolTip_SetMode

Chooses the set of tool tips for buttons that have a different meaning in each mode
================
*/
void ToolTip_SetMode(int rules_nr, int mode_nr)
{
    tool_tip_rules[rules_nr].current_mode = mode_nr;
    Button_Reset_Last();
}

/*
================
ToolTip_CheckForIndexChange

The tool tip a button has in the present mode
================
*/
int ToolTip_CheckForIndexChange(int tip_nr)
{
    int i;
    int x;
    int new_tip_nr;
    TOOL_TIP_CHANGE *tip_change;

    new_tip_nr = tip_nr;

    for (i = 0; i < 3U; i++) {
        tip_change = &tool_tip_rules[i].tip_list[tool_tip_rules[i].nr_buttons * tool_tip_rules[i].current_mode];

        for (x = 0; x < tool_tip_rules[i].nr_buttons; x++) {
            if (tip_change->current_tip_index == tip_nr) {
                new_tip_nr = tip_change->new_tip_index;
                return new_tip_nr;
            }
            tip_change++;
        }
    }

    return new_tip_nr;
}

/*
================
show_tool_tip

The tip appears when the pointer has been on the button for 25 frames, and stays for 85. Some tips have a name filled in
================
*/
void show_tool_tip(BUTTON *btn)
{
    int tool_tip_nr;

    tool_tip_nr = ToolTip_CheckForIndexChange(btn->tool_tip_index);
    if (tool_tip_nr == 0) {
        return;
    }
    draw_tool_tip = 0;

    switch (btn->over) {
    case 1:
        if (btn->counter == 0) {
            draw_tool_tip = 1;
            btn->over = 2;
            btn->counter = 85;
            TT_show_count = 0;
        } else {
            btn->counter--;
        }
        break;
    case 2:
        if (btn->counter == 0) {
            btn->over = 3;
        } else {
            draw_tool_tip = 1;
            btn->counter--;
        }
        break;
    }

    if (draw_tool_tip) {
        if (tool_tip_nr == 469 && current_instrument_nr) {
            if (instrument_ptr[current_instrument_nr]) {
                char s[256];

                memset(s, 0, sizeof(s));
                strcat(s, language[tool_tip_nr].string);
                strcat(s, " ");
                strcat(s, instrument_ptr[current_instrument_nr]->name);
                TT_show_string(s);
            }
            return;
        }
        if (tool_tip_nr == 102) {
            memcardtext_slot(1, "");
            TT_show_string(memcardtext);
        } else if (tool_tip_nr == 103) {
            memcardtext_slot(2, "");
            TT_show_string(memcardtext);
        } else if (tool_tip_nr == 104) {
            memcardtext_game_disc();
            TT_show_string(memcardtext);
        } else {
            TT_show_string(language[tool_tip_nr].string);
        }
    }
}

/*
================
Change_Button_Parameters
================
*/
int Change_Button_Parameters(BUTTON *button, int x, int y, int width, int height, void (*on_click)(),
        void (*on_release)(), void (*on_over)(), void (*on_pulloff)(), char is_gravity, void (*on_accept)())
{
    button->x = x << 4;
    button->y = y << 4;
    button->width = width << 4;
    button->height = height << 4;
    button->is_gravity = is_gravity;
    button->enabled = 1;
    button->on_click = on_click;
    button->on_release = on_release;
    button->on_over = on_over;
    button->on_pulloff = on_pulloff;
    button->on_accept = on_accept;
    return 0;
}

/*
================
Create_Button

Makes a button. All sizes are in pixels, and are kept in sixteenths. The first call also makes the box behind the tool
tips
================
*/
BUTTON *Create_Button(int x, int y, int width, int height, void (*on_click)(), void (*on_release)(), void (*on_over)(),
        void (*on_pulloff)(), char is_gravity, void (*on_accept)(), int tool_tip_index)
{
    BUTTON *newbut;

    newbut = memalign(64, sizeof(BUTTON));

    if (newbut) {
        newbut->x = x << 4;
        newbut->y = y << 4;
        newbut->width = width << 4;
        newbut->height = height << 4;
        newbut->is_gravity = is_gravity;
        newbut->enabled = 1;
        newbut->on_click = on_click;
        newbut->on_release = on_release;
        newbut->on_over = on_over;
        newbut->on_pulloff = on_pulloff;
        newbut->on_accept = on_accept;
        newbut->tool_tip_index = tool_tip_index;
        newbut->over = 0;
        newbut->counter = 0;
    }

    if (!tool_tip_bgnd) {
        tool_tip_bgnd = create_sprite_list(1, 10, 10);

        tool_tip_bgnd->sprite_set->sprite_list[0].rgb.r = 0;
        tool_tip_bgnd->sprite_set->sprite_list[0].rgb.g = 0;
        tool_tip_bgnd->sprite_set->sprite_list[0].rgb.b = 0;
        tool_tip_bgnd->sprite_set->sprite_list[0].rgb.a = 64;
        tool_tip_bgnd->sprite_set->sprite_list[0].xyz1.z = 64001;
        tool_tip_bgnd->sprite_set->sprite_list[0].xyz2.z = 64001;
        tool_tip_bgnd->nr_sprites = 1;
    }

    return newbut;
}

/*
================
Button_Status
================
*/
void Button_Status(BUTTON *btn, char enabled)
{
    btn->enabled = enabled;
}

/*
================
Destroy_Button
================
*/
int Destroy_Button(BUTTON *btn)
{
    if (btn == lastbtn_over) {
        Button_Reset_Last();
    }
    if (btn) {
        free(btn);
    }
    return 1;
}

/*
================
Process_Button

Calls the functions of a button for what the pointer and the pad do. Returns bits: 1 the pointer moved onto it, 2
pressed, 4 released, 8 accepted, 0x8000 nothing was checked. Only one button is served in each frame
================
*/
int Process_Button(BUTTON *btn)
{
    int nRetVal;

    draw_tool_tip = 0;

    if (!tutbuttonok(btn)) {
        return 0x8000;
    } else if (!btn) {
        return 0x8000;
    } else if (btn->enabled != 1) {
        return 0x8000;
    } else if (message_active) {
        return 0x8000;
    }

    if (pointer.x < btn->x || btn->x + btn->width < pointer.x || pointer.y < btn->y
            || btn->y + btn->height < pointer.y) {
        if (lastbtn_over && lastbtn_over == btn) {
            if (lastbtn_over->on_pulloff) {
                if ((int) lastbtn_over->on_pulloff & ~0xFFFFFFF) {
                    scePrintf("**** BUTTON DATA IS NOT VALID ****\n");
                    BREAK();
                }

                lastbtn_over->on_pulloff(lastbtn_over);
            }
            lastbtn_over = NULL;
        }

        return 0;
    }

    if (last_button_frame == frame_cnt) {
        return 0x8000;
    }
    last_button_frame = frame_cnt;
    nRetVal = 0;

    if (btn != lastbtn_over) {
        if (lastbtn_over) {
            if (lastbtn_over->on_pulloff) {
                lastbtn_over->on_pulloff(lastbtn_over);
                btn->over = 0;
            }
        }

        nRetVal |= 1;
        lastbtn_over = btn;
        if (btn->on_over) {
            btn->on_over(btn);
        }
        btn->over = 1;
        btn->counter = 25;
    }

    show_tool_tip(btn);

    if (btn->is_gravity == 1) {
        check_gravity_point_manual(btn->x, btn->y, btn->width, btn->height);
    }

    if (*controller1.ONaction_btn == 1) {
        tutbuttondown(btn);
        nRetVal |= 2;
        if (btn->on_click) {
            comms_play_vag(1);
            btn->on_click(btn);
        }
    }

    if (*controller1.OFFaction_btn == 1 && btn->on_release) {
        nRetVal |= 4;
        btn->on_release(btn);
    }
    if (*controller1.OFFaccept_btn == 1 && btn->on_accept) {
        tutbuttonaccept(btn);
        nRetVal |= 8;
        btn->on_accept(btn);
    }

    return nRetVal;
}

/*
================
set_cursor_over
================
*/
void set_cursor_over(struct _BUTTON_ *btn)
{
    *(int *) btn->data_store = 1;
}

/*
================
reset_cursor_over
================
*/
void reset_cursor_over(struct _BUTTON_ *btn)
{
    *(int *) btn->data_store = 0;
}

/*
================
click_fx_dummy
================
*/
void click_fx_dummy(struct _BUTTON_ *btn)
{
}
