// slider.c -- the sliders: a bar with an arrow at each end and a blob to drag
//
// The three icons of a slider are 0 for less, 1 for more and 2 for the blob. The flags are 1 to show the value, 2 to
// show it as a percentage and 4 to let select set the default value

#include "common.h"

SLIDER *newslider[10];

/*
================
slider_button

The button of one of the three icons
================
*/
BUTTON *slider_button(int id, int whichone)
{
    return newslider[id]->icon[whichone].buttonhandle;
}

int over_slider = 0;

/*
================
slider_button_delay

Repeats a button that is held, faster and faster. Returns 1 when it counts as pressed
================
*/
int slider_button_delay(void)
{
    static int button_frame = 0;
    static int button_wait = 10;

    if (*controller1.action_btn) {
        button_frame++;
    } else {
        button_frame = 0;
        button_wait = 10;
    }
    if ((button_frame % button_wait == 0 && *controller1.action_btn) || *controller1.ONaction_btn) {
        if (button_wait >= 2) {
            button_wait--;
        }
        return 1;
    }
    return 0;
}

/*
================
update_slider_blob

Moves the blob. Coordinates are in sixteenths of a pixel
================
*/
void update_slider_blob(int id, int x, int y)
{
    int w;
    int h;

    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }
    w = newslider[id]->icon[2].buttonhandle->width;
    h = newslider[id]->icon[2].buttonhandle->height;
    Change_Button_Parameters(newslider[id]->icon[2].buttonhandle, x >> 4, y >> 4, w >> 4, h >> 4, NULL, NULL, NULL,
            NULL, 1, NULL);
    BF_IconEditXYZ(newslider[id]->icon[2].iconhandle, x >> 4, y >> 4, newslider[id]->z, 0);
}

/*
================
update_slider_blob_from_value

Moves the blob to the place of the value, after limiting the value
================
*/
void update_slider_blob_from_value(int id)
{
    int x;
    int y;
    int v;
    int dv;
    int ds;
    float f;

    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }

    if (newslider[id]->value < newslider[id]->min) {
        newslider[id]->value = newslider[id]->min;
        if (newslider[id]->valuecallback) {
            newslider[id]->valuecallback(newslider[id]->value);
        }
    }
    if (newslider[id]->value > newslider[id]->max) {
        newslider[id]->value = newslider[id]->max;
        if (newslider[id]->valuecallback) {
            newslider[id]->valuecallback(newslider[id]->value);
        }
    }

    v = newslider[id]->value - newslider[id]->min;
    dv = newslider[id]->max - newslider[id]->min;
    if (newslider[id]->orientation == 0) {
        ds = newslider[id]->x2 - newslider[id]->x1 - (newslider[id]->icon[0].buttonhandle->width >> 4)
                - (newslider[id]->icon[2].buttonhandle->width >> 4);
        f = ds;
        f *= v;
        f /= dv;
        x = newslider[id]->x1 + (newslider[id]->icon[0].buttonhandle->width >> 4) + (int) f;
        y = newslider[id]->y1;
    } else {
        ds = newslider[id]->y2 - newslider[id]->y1 - (newslider[id]->icon[0].buttonhandle->height >> 4)
                - (newslider[id]->icon[2].buttonhandle->height >> 4);
        f = ds;
        f *= v;
        f /= dv;
        x = newslider[id]->x1;
        y = newslider[id]->y1 + (newslider[id]->icon[0].buttonhandle->height >> 4) + (int) f;
    }

    update_slider_blob(id, x << 4, y << 4);
}

/*
================
set_slider_pos
================
*/
void set_slider_pos(int id, int x1, int y1, int x2, int y2)
{
    int w;
    int h;

    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }
    newslider[id]->x1 = x1;
    newslider[id]->y1 = y1;
    newslider[id]->x2 = x2;
    newslider[id]->y2 = y2;

    w = newslider[id]->icon[0].buttonhandle->width >> 4;
    h = newslider[id]->icon[0].buttonhandle->height >> 4;
    Change_Button_Parameters(newslider[id]->icon[0].buttonhandle, x1, y1, w, h, NULL, NULL, NULL, NULL, 1, NULL);
    BF_IconEditXYZ(newslider[id]->icon[0].iconhandle, x1, y1, newslider[id]->z, 0);

    w = newslider[id]->icon[1].buttonhandle->width >> 4;
    h = newslider[id]->icon[1].buttonhandle->height >> 4;
    Change_Button_Parameters(newslider[id]->icon[1].buttonhandle, x2, y2, w, h, NULL, NULL, NULL, NULL, 1, NULL);
    BF_IconEditXYZ(newslider[id]->icon[1].iconhandle, x2, y2, newslider[id]->z, 0);

    update_slider_blob_from_value(id);
}

/*
================
set_slider_min_max_value
================
*/
void set_slider_min_max_value(int id, int min, int max, int value)
{
    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }
    newslider[id]->min = min;
    newslider[id]->max = max;
    newslider[id]->value = value;
    update_slider_blob_from_value(id);
}

/*
================
set_slider_value
================
*/
void set_slider_value(int id, int value)
{
    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }
    newslider[id]->value = value;
    update_slider_blob_from_value(id);
}

/*
================
set_slider_default
================
*/
void set_slider_default(int id, int defaultvalue)
{
    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }
    newslider[id]->defaultvalue = defaultvalue;
    if (newslider[id]->defaultvalue < newslider[id]->min) {
        newslider[id]->defaultvalue = newslider[id]->min;
    }
    if (newslider[id]->defaultvalue > newslider[id]->max) {
        newslider[id]->defaultvalue = newslider[id]->max;
    }
}

/*
================
get_slider_value
================
*/
int get_slider_value(int id)
{
    if (id < 0) {
        return 0;
    }
    if (!newslider[id]) {
        return 0;
    }
    return newslider[id]->value;
}

/*
================
get_slider_locked

Is the blob held?
================
*/
int get_slider_locked(int id)
{
    if (id < 0) {
        return 0;
    }
    if (!newslider[id]) {
        return 0;
    }
    return newslider[id]->lockedyn;
}

/*
================
set_slider_enabledyn

Allows the slider, or forbids it and shows it dimmed
================
*/
void set_slider_enabledyn(int id, int enabledyn)
{
    int i;

    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }
    newslider[id]->enabledyn = enabledyn;
    if (enabledyn) {
        for (i = 0; i < 3; i++) {
            BF_IconEditRGBA(newslider[id]->icon[i].iconhandle, 0x80FFDF28);
        }
        return;
    }

    for (i = 0; i < 3; i++) {
        BF_IconEditRGBA(newslider[id]->icon[i].iconhandle, 0x30FFDF28);
    }
}

/*
================
set_slider_visibleyn
================
*/
void set_slider_visibleyn(int id, int visibleyn)
{
    int i;

    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }
    newslider[id]->visibleyn = visibleyn;
    if (visibleyn) {
        for (i = 0; i < 3; i++) {
            BF_IconEditRGBA(newslider[id]->icon[i].iconhandle, 0x80FFDF28);
        }
        return;
    }

    for (i = 0; i < 3; i++) {
        BF_IconEditRGBA(newslider[id]->icon[i].iconhandle, 0);
    }
}

/*
================
unlock_slider

Lets go of the blob
================
*/
void unlock_slider(int id)
{
    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }
    comms_play_vag(16);
    set_pointer_bounds_to_default();
    newslider[id]->lockedyn = 0;
}

/*
================
check_to_unlock_sliders

The cancel button lets go of a held blob
================
*/
void check_to_unlock_sliders(void)
{
    int id;

    if (*controller1.OFFcancel_btn == 0) {
        return;
    }

    for (id = 0; id < 10; id++) {
        if (!newslider[id]) {
            continue;
        }
        if (newslider[id]->lockedyn) {
            unlock_slider(id);
            *controller1.OFFcancel_btn = 0;
        }
    }
}

/*
================
print_slider_value

Writes the value on the blob, if the slider wants it
================
*/
void print_slider_value(int id)
{
    char s[32];

    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }
    if (new_mode && mode_coordinates[new_mode].scroll_out_count == 0) {
        return;
    }
    if (newslider[id]->flags & 1) {
        sprintf(s, "%d", newslider[id]->value);
        if (newslider[id]->flags & 2) {
            strcat(s, "%");
        }
        BF_FntPrintCentre(s, newslider[id]->icon[2].buttonhandle->x >> 4,
                (newslider[id]->icon[2].buttonhandle->x >> 4) + (newslider[id]->icon[2].buttonhandle->width >> 4),
                (newslider[id]->icon[2].buttonhandle->y >> 4) - 1, newslider[id]->z + 5, 0x80000000, FONT_SIZE_NORM);
    }
}

/*
================
process_slider

One frame of a slider: a held blob follows the pointer, an arrow moves it by one. Over the blob, left and right work
like the arrows
================
*/
void process_slider(int id)
{
    int i;
    int j;
    int x;
    int y;
    float f;

    if (id < 0) {
        return;
    }
    if (!newslider[id]) {
        return;
    }

    if (newslider[id]->value < newslider[id]->min) {
        newslider[id]->value = newslider[id]->min;
    }
    if (newslider[id]->value > newslider[id]->max) {
        newslider[id]->value = newslider[id]->max;
    }

    if (newslider[id]->visibleyn == 0) {
        return;
    }

    print_slider_value(id);

    if (newslider[id]->enabledyn == 0) {
        return;
    }

    if (!(message_active == 0 && !IsQwertyActive())) {
        return;
    }

    if (newslider[id]->lockedyn) {
        if (newslider[id]->orientation == 0) {
            x = pointer.x - newslider[id]->icon[2].buttonhandle->width / 2;
            y = newslider[id]->icon[2].buttonhandle->y;
        } else {
            x = newslider[id]->icon[2].buttonhandle->x;
            y = pointer.y - newslider[id]->icon[2].buttonhandle->height / 2;
        }
        update_slider_blob(id, x, y);

        if (newslider[id]->orientation == 0) {
            f = (x >> 4) - (newslider[id]->icon[0].buttonhandle->width >> 4) - newslider[id]->x1;
            f /= newslider[id]->x2 - newslider[id]->x1 - (newslider[id]->icon[0].buttonhandle->width >> 4)
                    - (newslider[id]->icon[2].buttonhandle->width >> 4);
            f *= newslider[id]->max - newslider[id]->min;
            f += newslider[id]->min;
        } else {
            f = (y >> 4) - (newslider[id]->icon[0].buttonhandle->height >> 4) - newslider[id]->y1;
            f /= newslider[id]->y2 - newslider[id]->y1 - (newslider[id]->icon[0].buttonhandle->height >> 4)
                    - (newslider[id]->icon[2].buttonhandle->height >> 4);
            f *= newslider[id]->max - newslider[id]->min;
            f += newslider[id]->min;
        }
        newslider[id]->value = (int) f;

        *controller1.ONaction_btn = 0;
        if (newslider[id]->valuecallback) {
            newslider[id]->valuecallback(newslider[id]->value);
        }

        if (*controller1.OFFaction_btn) {
            if (newslider[id]->lockedyn == 1) {
                unlock_slider(id);
            } else {
                newslider[id]->lockedyn--;
            }
        }

        return;
    }

    for (i = 0; i < 3; i++) {
        if (tutorialmode && i == 2) {
            continue;
        }

        Process_Button(newslider[id]->icon[i].buttonhandle);

        if (!(pointer.x >= newslider[id]->icon[i].buttonhandle->x
                && newslider[id]->icon[i].buttonhandle->x + newslider[id]->icon[i].buttonhandle->width >= pointer.x
                && pointer.y >= newslider[id]->icon[i].buttonhandle->y
                && newslider[id]->icon[i].buttonhandle->y + newslider[id]->icon[i].buttonhandle->height >= pointer.y)) {
            continue;
        }
        over_slider = 1;

        j = i;
        if (i == 2) {
            if (controller1.ONLeft) {
                *controller1.ONaction_btn = 1;
                j = 0;
            }
            if (controller1.OFFLeft) {
                *controller1.OFFaction_btn = 1;
                j = 0;
            }
            if (controller1.Left) {
                *controller1.action_btn = 1;
                j = 0;
            }
            if (controller1.ONRight) {
                *controller1.ONaction_btn = 1;
                j = 1;
            }
            if (controller1.OFFRight) {
                *controller1.OFFaction_btn = 1;
                j = 1;
            }
            if (controller1.Right) {
                *controller1.action_btn = 1;
                j = 1;
            }
        }

        if (*controller1.action_btn) {
            newslider[id]->icon[j].button_frame++;
        } else {
            newslider[id]->icon[j].button_frame = 0;
            newslider[id]->icon[j].button_wait = 10;
        }

        if (j == 2 && controller1.ONSelect && (newslider[id]->flags & 4)) {
            comms_play_vag(1);
            newslider[id]->value = newslider[id]->defaultvalue;
            if (newslider[id]->valuecallback) {
                newslider[id]->valuecallback(newslider[id]->value);
            }
            update_slider_blob_from_value(id);
        } else {
            if (j == 2 && *controller1.ONaction_btn) {
                comms_play_vag(5);
                // 2: the press that takes the blob doesn't let go of it again
                newslider[id]->lockedyn = 2;
                if (newslider[id]->orientation == 0) {
                    set_pointer_bounds(newslider[id]->icon[0].buttonhandle->x
                            + newslider[id]->icon[0].buttonhandle->width + newslider[id]->icon[2].buttonhandle->width
                            / 2, newslider[id]->icon[0].buttonhandle->y + newslider[id]->icon[0].buttonhandle->height
                            / 2, newslider[id]->icon[1].buttonhandle->x - newslider[id]->icon[2].buttonhandle->width
                            / 2, newslider[id]->icon[0].buttonhandle->y
                            + newslider[id]->icon[0].buttonhandle->height / 2);
                } else {
                    set_pointer_bounds(newslider[id]->icon[0].buttonhandle->x
                            + newslider[id]->icon[0].buttonhandle->width / 2,
                            newslider[id]->icon[0].buttonhandle->y + newslider[id]->icon[0].buttonhandle->height
                            + newslider[id]->icon[2].buttonhandle->height / 2,
                            newslider[id]->icon[0].buttonhandle->x + newslider[id]->icon[0].buttonhandle->width / 2,
                            newslider[id]->icon[1].buttonhandle->y - newslider[id]->icon[2].buttonhandle->height / 2);
                }
                if (newslider[id]->valuecallback) {
                    newslider[id]->valuecallback(newslider[id]->value);
                }
                continue;
            }

            if (j == 0 && newslider[id]->value > newslider[id]->min
                    && ((newslider[id]->icon[j].button_frame % newslider[id]->icon[j].button_wait == 0
                    && *controller1.action_btn) || *controller1.ONaction_btn)) {
                if (newslider[id]->icon[j].button_wait >= 2) {
                    newslider[id]->icon[j].button_wait--;
                }
                if (*controller1.ONaction_btn) {
                    comms_play_vag(1);
                }
                newslider[id]->value--;
                if (newslider[id]->valuecallback) {
                    newslider[id]->valuecallback(newslider[id]->value);
                }
                update_slider_blob_from_value(id);
            } else if (j == 1 && newslider[id]->value < newslider[id]->max
                    && ((newslider[id]->icon[j].button_frame % newslider[id]->icon[j].button_wait == 0
                    && *controller1.action_btn) || *controller1.ONaction_btn)) {
                if (newslider[id]->icon[j].button_wait >= 2) {
                    newslider[id]->icon[j].button_wait--;
                }
                if (*controller1.ONaction_btn) {
                    comms_play_vag(1);
                }
                newslider[id]->value++;
                if (newslider[id]->valuecallback) {
                    newslider[id]->valuecallback(newslider[id]->value);
                }
                update_slider_blob_from_value(id);
            }
        }
    }
}

/*
================
process_sliders
================
*/
void process_sliders(void)
{
    int i;

    over_slider = 0;

    for (i = 0; i < 10; i++) {
        process_slider(i);
    }
}

/*
================
destroy_slider

Removes a slider and sets the caller's number to -1
================
*/
void destroy_slider(int *id)
{
    int i;

    if (*id < 0) {
        return;
    }
    if (!newslider[*id]) {
        return;
    }

    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&newslider[*id]->icon[i].iconhandle);
        Destroy_Button(newslider[*id]->icon[i].buttonhandle);
        newslider[*id]->icon[i].buttonhandle = NULL;
    }

    if (newslider[*id]->lockedyn) {
        set_pointer_bounds_to_default();
    }

    free(newslider[*id]);
    newslider[*id] = NULL;
    *id = -1;
}

/*
================
create_slider

Adds a slider and returns its number, or -1. Orientation 0 lies, 1 stands. icon and tt are the icons and the tool tips
of the two arrows and the blob
================
*/
int create_slider(int x1, int y1, int x2, int y2, int z, int orientation, int min, int max, int defaultvalue,
        void (*valuecallback)(), int icondec, int ttdec, int iconinc, int ttinc, int iconblob, int ttblob, int flags)
{
    int i;
    int s;
    int w;
    int h;

    s = -1;
    for (i = 0; i < 10; i++) {
        if (!newslider[i]) {
            s = i;
            break;
        }
    }
    if (s < 0) {
        scePrintf("ERROR: No Free Sliders Available\n");
        return -1;
    }

    newslider[s] = memalign(64, sizeof(SLIDER));
    if (!newslider[s]) {
        scePrintf("ERROR: No Slider Memory Available\n");
        return -1;
    }

    newslider[s]->x1 = x1;
    newslider[s]->y1 = y1;
    newslider[s]->x2 = x2;
    newslider[s]->y2 = y2;
    newslider[s]->z = z;
    newslider[s]->flags = flags;
    newslider[s]->orientation = orientation;
    newslider[s]->min = min;
    newslider[s]->max = max;
    newslider[s]->defaultvalue = defaultvalue;
    newslider[s]->value = defaultvalue;
    newslider[s]->lockedyn = 0;
    newslider[s]->enabledyn = 1;
    newslider[s]->visibleyn = 1;
    newslider[s]->valuecallback = valuecallback;

    BF_IconGetSize(icondec, &w, &h);
    newslider[s]->icon[0].iconhandle = BF_IconPrint(icondec, x1, y1, z, 0x80FFDF28, 0);
    newslider[s]->icon[0].buttonhandle = Create_Button(x1, y1, w, h, NULL, NULL, NULL, NULL, 1, NULL, ttdec);
    newslider[s]->icon[0].button_frame = 0;
    newslider[s]->icon[0].button_wait = 10;
    BF_IconGetSize(iconinc, &w, &h);
    newslider[s]->icon[1].iconhandle = BF_IconPrint(iconinc, x2, y2, z, 0x80FFDF28, 0);
    newslider[s]->icon[1].buttonhandle = Create_Button(x2, y2, w, h, NULL, NULL, NULL, NULL, 1, NULL, ttinc);
    newslider[s]->icon[1].button_frame = 0;
    newslider[s]->icon[1].button_wait = 10;
    BF_IconGetSize(iconblob, &w, &h);
    newslider[s]->icon[2].iconhandle = BF_IconPrint(iconblob, 0, 0, z, 0x80FFDF28, 0);
    newslider[s]->icon[2].buttonhandle = Create_Button(0, 0, w, h, NULL, NULL, NULL, NULL, 1, NULL, ttblob);
    newslider[s]->icon[2].button_frame = 0;
    newslider[s]->icon[2].button_wait = 10;

    update_slider_blob_from_value(s);

    return s;
}

/*
================
init_slider
================
*/
void init_slider(void)
{
    memset(newslider, 0, sizeof(newslider));
}
