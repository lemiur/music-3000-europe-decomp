// pointer.c -- the pointer that the stick moves. Its coordinates are in sixteenths of a pixel

#include "common.h"

char pointer_disabled = 0;
char pointer_removed = 0;
POINTER pointer;
POINTER pointer2;
VRAM_ALLOCATION pointer_gfx;
POINT PtArray[512];
POINT BezArray[12];
static SPRITE_LIST_TEX *pointer_sprite;
int s_pointer_x;
int s_pointer_y;
struct { int last_x; int last_y; int tip_count; } last_pointer;

/*
================
remove_pointer
================
*/
void remove_pointer(void)
{
    pointer_removed = 1;
}

/*
================
reenstate_pointer
================
*/
void reenstate_pointer(void)
{
    pointer_removed = 0;
}

/*
================
disable_pointer

The pointer stays where it is
================
*/
void disable_pointer(void)
{
    pointer_disabled = 1;
}

/*
================
enable_pointer
================
*/
void enable_pointer(void)
{
    pointer_disabled = 0;
}

/*
================
BezierForm

Prepares a Bezier curve: multiplies the points by the binomial coefficients
================
*/
void BezierForm(int NumCtlPoints, POINT *p)
{
    int k;
    int n;
    int choose = 0;

    n = NumCtlPoints - 1;

    for (k = 0; k <= n; k++) {
        if (k == 0) {
            choose = 1;
        } else if (k == 1) {
            choose = n;
        } else {
            choose = (int) floor((n - k + 1) * choose / k);
        }
        BezArray[k].x = p[k].x * choose;
        BezArray[k].y = p[k].y * choose;
    }
}

/*
================
BezierCurve

The point of the curve at t, from 0 to 1
================
*/
void BezierCurve(int NumCtlPoints, POINT *pt, double t)
{
    int k;
    int n;
    double t1;
    double tt;
    double u;
    POINT b[12];

    n = NumCtlPoints - 1;
    u = t;

    b[0].x = BezArray[0].x;
    b[0].y = BezArray[0].y;

    for (k = 1; k <= n; k++) {
        b[k].x = (int) floor(BezArray[k].x * u);
        b[k].y = (int) floor(BezArray[k].y * u);
        u *= t;
    }

    pt->x = b[n].x;
    pt->y = b[n].y;
    t1 = 1.0 - t;
    tt = t1;

    for (k = n - 1; k >= 0; k--) {
        pt->x = (int) floor(pt->x + b[k].x * tt);
        pt->y = (int) floor(pt->y + b[k].y * tt);
        tt *= t1;
    }
}

/*
================
Update_accel_curve

Works out the speed for each deflection of the stick, from the pointer's three settings
================
*/
void Update_accel_curve(POINTER *pointer_pass)
{
    int k;
    POINT pn[512];
    POINT bc[12];
    POINT pt;

    memset(pn, 0, sizeof(pn));
    memset(bc, 0, sizeof(bc));

    pn[0].x = 0;
    pn[0].y = pointer_pass->min_speed;
    pn[1].x = 64;
    pn[1].y = pointer_pass->speed_point;
    pn[2].x = 128;
    pn[2].y = pointer_pass->max_speed;

    BezierForm(3, pn);

    for (k = 0; k <= pointer_pass->max_speed; k++) {
        BezierCurve(3, &pt, k / 128.0);

        PtArray[k].x = pt.x;
        PtArray[k].y = pt.y;
    }
}

/*
================
Draw_pointer
================
*/
void Draw_pointer(void)
{
    if (pointer_removed == 1 || !current_mode) {
        return;
    }
    render_sprite_list_tex(pointer_sprite);
}

int pointer_plus_x1 = 10;

int pointer_plus_x2 = 10;

int pointer_plus_y1 = 5;

int pointer_plus_y2 = 5;

/*
================
pointer_auto_move_set

Lets the pointer glide to a place, in pixels, and remembers where it was
================
*/
void pointer_auto_move_set(int x, int y)
{
    x <<= 4;
    y <<= 4;
    pointer.auto_move = 1;
    pointer.move_to_x = x;
    pointer.move_to_y = y;

    s_pointer_x = pointer.x;
    s_pointer_y = pointer.y;
}

/*
================
pointer_auto_move_back

Lets it glide back
================
*/
void pointer_auto_move_back(void)
{
    pointer_auto_move_set(s_pointer_x >> 4, s_pointer_y >> 4);
}

/*
================
pointer_auto_move_process

One step of the glide. It ends at the goal, or when the player moves the stick
================
*/
void pointer_auto_move_process(void)
{
    int speed = 14;
    float distance_x = abs(pointer.x - pointer.move_to_x);
    float distance_y = abs(pointer.y - pointer.move_to_y);
    float ratio = (distance_x < distance_y ? distance_x : distance_y)
            / (distance_x > distance_y ? distance_x : distance_y);
    int x;
    int y;

    pointer.move_per_frame_x = distance_x < distance_y ? (int) (ratio * 16.0f) : 16;
    pointer.move_per_frame_y = distance_x >= distance_y ? (int) (ratio * 16.0f) : 16;

    pointer.move_per_frame_x = pointer.x >= pointer.move_to_x ? -pointer.move_per_frame_x : pointer.move_per_frame_x;
    pointer.move_per_frame_y = pointer.y >= pointer.move_to_y ? -pointer.move_per_frame_y : pointer.move_per_frame_y;

    x = *controller1.pointer_x - 128;
    y = *controller1.pointer_y - 128;
    if (x < -35 || x >= 36 || y < -35 || y >= 36) {
        pointer.auto_move = 0;
        *controller1.pointer_x = 35;
    } else if (pointer.x == pointer.move_to_x && pointer.y == pointer.move_to_y) {
        pointer.auto_move = 0;
        *controller1.pointer_x = 35;
    } else {
        if (pointer.x != pointer.move_to_x) {
            pointer.x += pointer.move_per_frame_x * speed;
            if (pointer.move_per_frame_x < 0) {
                if (pointer.x < pointer.move_to_x) {
                    pointer.x = pointer.move_to_x;
                }
            } else if (pointer.x > pointer.move_to_x) {
                pointer.x = pointer.move_to_x;
            }
        }
        if (pointer.y != pointer.move_to_y) {
            pointer.y += pointer.move_per_frame_y * speed;
            if (pointer.move_per_frame_y < 0) {
                if (pointer.y < pointer.move_to_y) {
                    pointer.y = pointer.move_to_y;
                }
            } else if (pointer.y > pointer.move_to_y) {
                pointer.y = pointer.move_to_y;
            }
        }
    }
}

/*
================
update_pointer

One frame: moves the pointer, counts down to the tool tip, and places the picture and its shadow
================
*/
void update_pointer(void)
{
    int move_x;
    int move_y;

    if (pointer_removed == 1 || current_mode == 0) {
        return;
    }
    if (pointer_disabled == 0) {
        if (pointer.auto_move) {
            pointer_auto_move_process();
        } else {
            move_x = *controller1.pointer_x - 128;
            move_y = *controller1.pointer_y - 128;

            if (move_x < -35 || move_x >= 36) {
                if (move_x < 0) {
                    pointer.x -= PtArray[abs(move_x) - 35].y;
                }
                if (move_x > 0) {
                    pointer.x += PtArray[abs(move_x) - 35].y;
                }
            }
            if (move_y < -35 || move_y >= 36) {
                if (move_y < 0) {
                    pointer.y -= PtArray[abs(move_y) - 35].y - PtArray[abs(move_y) - 35].y / 3;
                }
                if (move_y > 0) {
                    pointer.y += PtArray[abs(move_y) - 35].y - PtArray[abs(move_y) - 35].y / 3;
                }
            }

            if (pointer.x < pointer.min_x) {
                pointer.x = pointer.min_x;
            } else if (pointer.x > pointer.max_x) {
                pointer.x = pointer.max_x;
            }
            if (pointer.y < pointer.min_y) {
                pointer.y = pointer.min_y;
            } else if (pointer.y > pointer.max_y) {
                pointer.y = pointer.max_y;
            }
        }
    }
    if (last_pointer.last_x == pointer.x && last_pointer.last_y == pointer.y) {
        last_pointer.tip_count--;
    } else {
        last_pointer.tip_count = 25;
        TT_show_count = 85;
    }

    last_pointer.last_x = pointer.x;
    last_pointer.last_y = pointer.y;

    TT_show_riff_name(pointer.x >> 4, pointer.y >> 4);

    pointer_sprite->sprite_set->sprite_list[0].xyz1.x = pointer.x + 27648;
    pointer_sprite->sprite_set->sprite_list[0].xyz1.y = (pointer.y >> 4) * 16 + 28672;
    pointer_sprite->sprite_set->sprite_list[0].xyz2.x = pointer_sprite->sprite_set->sprite_list[0].xyz1.x
            + pointer_sprite->sprite_set->sprite_list[0].uv2.u;
    pointer_sprite->sprite_set->sprite_list[0].xyz2.y = pointer_sprite->sprite_set->sprite_list[0].xyz1.y
            + pointer_sprite->sprite_set->sprite_list[0].uv2.v;

    pointer_sprite->sprite_set->sprite_list[1].xyz1.x = pointer.x + 27648 + (pointer_plus_x1 << 4);
    pointer_sprite->sprite_set->sprite_list[1].xyz1.y = (((pointer_plus_y1 << 4) + pointer.y) >> 4) * 16 + 28672;
    pointer_sprite->sprite_set->sprite_list[1].xyz2.x = pointer_sprite->sprite_set->sprite_list[0].xyz1.x
            + pointer_sprite->sprite_set->sprite_list[0].uv2.u + (pointer_plus_x2 << 4);
    pointer_sprite->sprite_set->sprite_list[1].xyz2.y = pointer_sprite->sprite_set->sprite_list[0].xyz1.y
            + (pointer_sprite->sprite_set->sprite_list[0].uv2.v + (pointer_plus_y2 << 4));
}

/*
================
init_pointer
================
*/
void init_pointer(void)
{
    pointer.x = 0;
    pointer.y = 0;
    pointer.mode = 1;
    pointer.store = NULL;

    pointer2.x = 0;
    pointer2.y = 0;
    pointer2.mode = 1;
    pointer2.store = NULL;
}

/*
================
init_pointer_gfx

Sets up the sprites for the picture and its shadow
================
*/
void init_pointer_gfx(void)
{
    if (pointer_sprite) {
        pointer_sprite->tim2File = &pointer_gfx.TIM2;
    } else {
        pointer_sprite = create_sprite_list_tex(&pointer_gfx.TIM2, 2);
        pointer_sprite->sprite_set->sprite_list[0].xyz1.z = 64010;
        pointer_sprite->sprite_set->sprite_list[0].xyz2.z = 64010;
        pointer_sprite->sprite_set->sprite_list[1].xyz1.z = 64000;
        pointer_sprite->sprite_set->sprite_list[1].xyz2.z = 64000;
        pointer_sprite->sprite_set->sprite_list[1].rgb.r = 0;
        pointer_sprite->sprite_set->sprite_list[1].rgb.g = 0;
        pointer_sprite->sprite_set->sprite_list[1].rgb.b = 0;
        pointer_sprite->sprite_set->sprite_list[1].rgb.a = 48;
    }
}

/*
================
set_pointer_bounds

Keeps the pointer inside a rectangle
================
*/
void set_pointer_bounds(int min_x, int min_y, int max_x, int max_y)
{
    pointer.min_x = min_x;
    pointer.min_y = min_y;
    pointer.max_x = max_x;
    pointer.max_y = max_y;
}

/*
================
set_pointer_bounds_to_default

Keeps it on the screen
================
*/
void set_pointer_bounds_to_default(void)
{
    pointer.min_x = 0;
    pointer.min_y = 0;
    pointer.max_x = 9800;
    pointer.max_y = 7440;
}
