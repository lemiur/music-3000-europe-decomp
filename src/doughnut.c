// doughnut.c -- the ring menu that opens around the pointer

#include "common.h"

int doughnut_mode = 0;
struct { int x; int y; } doughnut_positions[] = {
    { -5, -52 },
    { 42, -31 },
    { 48, 21 },
    { 5, 52 },
    { -42, 31 },
    { -48, -21 },
    { -16, -49 },
    { 16, 49 }
};
struct { int angle_from; int angle_to; int segment_nr; } doughnut_segment_angles[] = {
    { 0, 29, 0 },
    { 30, 89, 1 },
    { 90, 149, 2 },
    { 150, 209, 3 },
    { 210, 269, 4 },
    { 270, 329, 5 },
    { 330, 359, 0 },
    { 0, 103, 0 },
    { 104, 284, 1 },
    { 285, 360, 0 }
};
DOUNUT_TOOL_TIP_LOOKUP donut_tool_tip_lookup[] = {
    { ICON_DONUT_ACCEPT, TOOL_TIP_0309 },
    { ICON_DONUT_TIME_BASED_EFFECTS, TOOL_TIP_0310 },
    { ICON_DONUT_AUTOCHORD, TOOL_TIP_0311 },
    { ICON_DONUT_CLONE, TOOL_TIP_0312 },
    { ICON_DONUT_COPY, TOOL_TIP_0313 },
    { ICON_DONUT_CUT, TOOL_TIP_0314 },
    { ICON_DONUT_DEF_NOTE_PARAMS, TOOL_TIP_0315 },
    { ICON_DONUT_DELETE, TOOL_TIP_0316 },
    { ICON_DONUT_DEMO_RIFF, TOOL_TIP_0317 },
    { ICON_DONUT_EDIT_NOTE_PARAMS, TOOL_TIP_0318 },
    { ICON_DONUT_MOVE, TOOL_TIP_0319 },
    { ICON_DONUT_REALTIME_RECORD, TOOL_TIP_0320 },
    { ICON_DONUT_RECOLOUR_RIFF, TOOL_TIP_0321 },
    { ICON_DONUT_RIFFEDIT, TOOL_TIP_0322 },
    { ICON_DONUT_EDIT_INSTRUMENT, TOOL_TIP_0443 },
    { ICON_DONUT_CLONE_INSTRUMENT, TOOL_TIP_0444 },
    { ICON_DONUT_REPLACE_INSTRUMENT, TOOL_TIP_0445 }
};
BUTTON *donut_button = NULL;
static int segment_nr = 0;
DOUGHNUT *current_doughnut;
int save_pointer_x;
int save_pointer_y;
static float doughnut_flasher;

/*
================
donut_get_tool_tip_index

The tool tip that belongs to an icon of a ring
================
*/
inline int donut_get_tool_tip_index(int icon_nr)
{
    register int i;
    register int nr = sizeof(donut_tool_tip_lookup) / sizeof(donut_tool_tip_lookup[0]);

    for (i = 0; i < nr; i++) {
        if (donut_tool_tip_lookup[i].icon_nr == icon_nr) {
            return donut_tool_tip_lookup[i].tool_tip_nr;
        }
    }
    return 0;
}

/*
================
create_doughnut6

A ring with six segments: an icon and an action for each
================
*/
DOUGHNUT *create_doughnut6(int icon_1, void (*option_action_1)(), int icon_2, void (*option_action_2)(), int icon_3,
        void (*option_action_3)(), int icon_4, void (*option_action_4)(), int icon_5, void (*option_action_5)(),
        int icon_6, void (*option_action_6)())
{
    DOUGHNUT *doughnut;

    doughnut = memalign(64, sizeof(DOUGHNUT));
    memset(doughnut, 0, sizeof(*doughnut));

    doughnut->option[0].action = option_action_1;
    doughnut->option[1].action = option_action_2;
    doughnut->option[2].action = option_action_3;
    doughnut->option[3].action = option_action_4;
    doughnut->option[4].action = option_action_5;
    doughnut->option[5].action = option_action_6;

    doughnut->option[0].icon = icon_1;
    doughnut->option[1].icon = icon_2;
    doughnut->option[2].icon = icon_3;
    doughnut->option[3].icon = icon_4;
    doughnut->option[4].icon = icon_5;
    doughnut->option[5].icon = icon_6;

    doughnut->nr_segments = 6;

    memset(doughnut->shortcut, -1, sizeof(doughnut->shortcut));
    return doughnut;
}

/*
================
reset_doughnut

Opens the ring at the pointer, or as near as the screen's edge allows. The icons fade in one after the other
================
*/
void reset_doughnut(DOUGHNUT *doughnut)
{
    int i;

    comms_play_vag(4);

    save_pointer_x = pointer.x;
    save_pointer_y = pointer.y;
    disable_pointer();

    doughnut->alpha = 0.0f;
    doughnut->fade_control = 1;

    if (pointer.x >> 4 < 563) {
        doughnut->nCentreX = pointer.x >> 4;
    } else {
        doughnut->nCentreX = 563;
    }
    if (pointer.y >> 4 < 435) {
        doughnut->nCentreY = pointer.y >> 4;
    } else {
        doughnut->nCentreY = 435;
    }
    for (i = 0; i < doughnut->nr_segments; i++) {
        int icon_width;
        int icon_height;

        if (doughnut->option[i].icon) {
            BF_IconGetSize(doughnut->option[i].icon, &icon_width, &icon_height);

            if (doughnut->nr_segments == 6) {
                doughnut->option[i].x = doughnut->nCentreX + doughnut_positions[i].x - icon_width / 2;
                doughnut->option[i].y = doughnut->nCentreY + doughnut_positions[i].y - icon_height / 2;
            } else {
                doughnut->option[i].x = doughnut->nCentreX + doughnut_positions[i + 6].x - icon_width / 2;
                doughnut->option[i].y = doughnut->nCentreY + doughnut_positions[i + 6].y - icon_height / 2;
            }
            doughnut->option[i].z = 63100;
            doughnut->option[i].r = 40;
            doughnut->option[i].g = 223;
            doughnut->option[i].b = 255;
            doughnut->option[i].a = 0;

            doughnut->option[i].fade = 0.0f;
            doughnut->option[i].delay = i + 5;

            doughnut->option[i].icon_id = BF_IconPrint(doughnut->option[i].icon, doughnut->option[i].x,
                    doughnut->option[i].y, doughnut->option[i].z,
                    doughnut->option[i].r | (doughnut->option[i].g << 8) | (doughnut->option[i].b << 16)
                    | (doughnut->option[i].a << 24), 0);
        }
    }

    doughnut->chosen_opt = -1;
    if (doughnut->option[segment_nr].icon == 0) {
        segment_nr = 0;
    }
}

/*
================
process_doughnut

One frame of the ring. The stick chooses a segment, action runs it, cancel closes the ring, and L1, L2, R1 and R2 make
it a shortcut for that segment. Returns the segment that was run, -1 while the ring is open and -2 when it has faded out
================
*/
int process_doughnut(DOUGHNUT *doughnut)
{
    float x;
    float y;
    float angle;
    float flash;
    int i;
    int result;
    int prev_segment;

    result = -1;
    prev_segment = segment_nr;

    pointer.x = save_pointer_x;
    pointer.y = save_pointer_y;

    if (doughnut->fade_control) {
        int i;

        if (doughnut->fade_control == 1) {
            int faded = 0;

            if (doughnut->alpha < 220.0f) {
                doughnut->alpha += 44.0f;
                faded = 1;
            }

            for (i = 0; i < doughnut->nr_segments; i++) {
                if (doughnut->option[i].fade < 255.0f) {
                    if (doughnut->option[i].delay == 0) {
                        int prev = (int) doughnut->option[i].fade;

                        doughnut->option[i].fade += 51.0f;
                        doughnut->option[i].fade = doughnut->option[i].fade < 255.0f
                                ? doughnut->option[i].fade : 255.0f;
                        if (prev != doughnut->option[i].fade) {
                            faded = 1;
                        }

                        doughnut->option[i].a = (int) doughnut->option[i].fade;

                        BF_IconEdit(doughnut->option[i].icon_id, doughnut->option[i].x, doughnut->option[i].y,
                                doughnut->option[i].z, doughnut->option[i].r | (doughnut->option[i].g << 8)
                                | (doughnut->option[i].b << 16) | (doughnut->option[i].a << 24), 0);
                    } else {
                        doughnut->option[i].delay--;
                    }
                }
            }

            if (faded == 0) {
                doughnut->fade_control = 0;
            }
        } else if (doughnut->fade_control == 2) {
            int faded = 0;

            if (doughnut->alpha > 0.0f) {
                doughnut->alpha -= 44.0f;
                faded = 1;
            }

            for (i = 0; i < doughnut->nr_segments; i++) {
                if (doughnut->option[i].fade > 0.0f) {
                    if (doughnut->option[i].delay == 0) {
                        int prev = (int) doughnut->option[i].fade;

                        doughnut->option[i].fade -= 51.0f;
                        doughnut->option[i].fade = doughnut->option[i].fade > 0.0f ? doughnut->option[i].fade : 0.0f;
                        if (prev != doughnut->option[i].fade) {
                            faded = 1;
                        }

                        doughnut->option[i].a = (int) doughnut->option[i].fade;

                        BF_IconEdit(doughnut->option[i].icon_id, doughnut->option[i].x, doughnut->option[i].y,
                                doughnut->option[i].z, doughnut->option[i].r | (doughnut->option[i].g << 8)
                                | (doughnut->option[i].b << 16) | (doughnut->option[i].a << 24), 0);
                    } else {
                        doughnut->option[i].delay--;
                    }
                }
            }

            if (faded == 0) {
                enable_pointer();
                result = -2;
            }
        }

        doughnut->nFrame = (int) (doughnut->alpha * 9.0f / 5.0f);
    }

    if (doughnut->fade_control == 0) {
        x = *controller1.pointer_x - 128.0f;
        y = *controller1.pointer_y - 128.0f;

        if (x * x + y * y < 10000.0f) {
            x = 0.0f;
            y = 0.0f;
        }

        angle = atan2f(-x, y);
        angle *= 57.29578f;
        angle += 180.0f;

        if (*controller1.OFFcancel_btn) {
            doughnut->fade_control = 2;
            doughnut->chosen_opt = 6;
            comms_play_vag(3);
            *controller1.OFFcancel_btn = 0;
            *controller1.ONcancel_btn = 0;
        }

        if (controller1.OFFL1) {
            doughnut->shortcut[0] = segment_nr;
        }
        if (controller1.OFFL2) {
            doughnut->shortcut[1] = segment_nr;
        }
        if (controller1.OFFR1) {
            doughnut->shortcut[2] = segment_nr;
        }
        if (controller1.OFFR2) {
            doughnut->shortcut[3] = segment_nr;
        }
        if (x + y != 0.0f) {
            for (i = 0; i < doughnut->nr_segments + 1; i++) {
                int offset = doughnut->nr_segments != 6 ? 6 : 0;

                if (doughnut_segment_angles[i + offset].angle_from <= angle
                        && doughnut_segment_angles[i + offset].angle_to >= angle) {
                    int new_segment_nr = doughnut_segment_angles[i + offset].segment_nr;

                    if (doughnut->option[new_segment_nr].icon) {
                        if (segment_nr != new_segment_nr) {
                            segment_nr = new_segment_nr;
                            comms_play_vag(1);
                        }
                    }
                    break;
                }
            }
        }

        doughnut_flasher += 0.25132743f;

        flash = sinf(doughnut_flasher) * 64.0f + 64.0f;

        if (*controller1.OFFaction_btn) {
            if (doughnut->option[segment_nr].action && tutdonutenable(segment_nr)) {
                comms_play_vag(3);

                doughnut->option[segment_nr].action(segment_nr);
                doughnut->fade_control = 2;
                doughnut->chosen_opt = segment_nr;
                result = segment_nr;
            }
        }

        for (i = 0; i < doughnut->nr_segments; i++) {
            if (i == segment_nr) {
                BF_IconEdit(doughnut->option[i].icon_id, doughnut->option[i].x, doughnut->option[i].y,
                        doughnut->option[i].z, doughnut->option[i].r | (doughnut->option[i].g << 8)
                        | (doughnut->option[i].b << 16) | ((int) flash << 24), 0);

                donut_button->x = pointer.x - 10;
                donut_button->y = pointer.y - 10;
                donut_button->width = 20;
                donut_button->height = 20;
                donut_button->tool_tip_index = donut_get_tool_tip_index(doughnut->option[i].icon);
                if (prev_segment != segment_nr) {
                    donut_button->over = 0;
                    donut_button->counter = 85;
                    Button_Reset_Last();
                }
                Process_Button(donut_button);
            } else {
                BF_IconEdit(doughnut->option[i].icon_id, doughnut->option[i].x, doughnut->option[i].y,
                        doughnut->option[i].z, doughnut->option[i].r | (doughnut->option[i].g << 8)
                        | (doughnut->option[i].b << 16) | (doughnut->option[i].a << 24), 0);
            }
        }
    }

    if (result == -2) {
        for (i = 0; i < doughnut->nr_segments; i++) {
            BF_IconUnPrint(&doughnut->option[i].icon_id);
        }
    }

    return result;
}

/*
================
process_doughnut_shortcut_keys

The shoulder buttons run the segments that were assigned to them while no ring is open
================
*/
void process_doughnut_shortcut_keys(DOUGHNUT *doughnut)
{
    if (!current_doughnut) {
        if (controller1.OFFL1) {
            doughnut->option[0].action(doughnut->shortcut[0]);
            doughnut->chosen_opt = doughnut->shortcut[0];
        }
        if (controller1.OFFL2) {
            doughnut->option[0].action(doughnut->shortcut[1]);
            doughnut->chosen_opt = doughnut->shortcut[1];
        }
        if (controller1.OFFR1) {
            doughnut->option[0].action(doughnut->shortcut[2]);
            doughnut->chosen_opt = doughnut->shortcut[2];
        }
        if (controller1.OFFR2) {
            doughnut->option[0].action(doughnut->shortcut[3]);
            doughnut->chosen_opt = doughnut->shortcut[3];
        }
    }
}

/*
================
initialise_doughnut

The one button that shows the tool tips of all rings
================
*/
void initialise_doughnut(void)
{
    donut_button = Create_Button(0, 0, 1, 1, NULL, NULL, NULL, NULL, 0, NULL, NO_MESSAGE);
}
