// gravity.c -- the gravity of the pointer: when the stick is let go, it glides to the nearest thing that can be clicked

#include "common.h"

static int over_area = 0;
static int count = 0;
static int last_gravity_frame = 0;
static GRAVITY_POINTS gravity_point[1000];
static G_HEADER gravity_header;
static GRAVITY gravity;    // the point that attracts the pointer now; 999999999: none

/*
================
check_gravity_points

Looks through the listed areas: the one under the pointer attracts it, else the nearest in reach
================
*/
void check_gravity_points(void)
{
    int i;
    int dist_x;
    int dist_y;
    int old_dist_x;
    int old_dist_y;

    for (i = 0; i < gravity_header.nr_points; i++) {
        dist_x = abs(pointer.x - (gravity_point[i].x + gravity_point[i].w / 2));
        dist_y = abs(pointer.y - (gravity_point[i].y + gravity_point[i].h / 2));

        old_dist_x = abs(pointer.x - gravity.x);
        old_dist_y = abs(pointer.y - gravity.y);

        if (pointer.x > gravity_point[i].x && gravity_point[i].x + gravity_point[i].w > pointer.x && over_area == 0) {
            if (pointer.y > gravity_point[i].y && gravity_point[i].y + gravity_point[i].h > pointer.y) {
                gravity.x = gravity_point[i].x + gravity_point[i].w / 2;
                gravity.y = gravity_point[i].y + gravity_point[i].h / 2;
                over_area = 1;
                break;
            }
        }

        if (dist_x >= old_dist_x && dist_y >= old_dist_y) {
            continue;
        }
        if (dist_x < gravity.g_size && dist_y < gravity.g_size && over_area == 0) {
            gravity.x = gravity_point[i].x + gravity_point[i].w / 2;
            gravity.y = gravity_point[i].y + gravity_point[i].h / 2;
        }
    }
}

/*
================
check_gravity_point_manual

The same for a single area, once a frame at most
================
*/
void check_gravity_point_manual(int x, int y, int w, int h)
{
    int dist_x;
    int dist_y;
    int old_dist_x;
    int old_dist_y;

    if (last_gravity_frame == frame_cnt) {
        return;
    }

    last_gravity_frame = frame_cnt;

    dist_x = abs(pointer.x - (w / 2 + x));
    dist_y = abs(pointer.y - (h / 2 + y));

    old_dist_x = abs(pointer.x - gravity.x);
    old_dist_y = abs(pointer.y - gravity.y);

    if (pointer.x > x && x + w > pointer.x && over_area == 0) {
        if (pointer.y > y && y + h > pointer.y) {
            gravity.x = x + w / 2;
            gravity.y = y + h / 2;
            over_area = 1;
        }
    }

    if (dist_x >= old_dist_x && dist_y >= old_dist_y) {
        return;
    }
    if (dist_x < gravity.g_size && dist_y < gravity.g_size && over_area == 0) {
        gravity.x = x + w / 2;
        gravity.y = y + h / 2;
    }
}

/*
================
update_pointer_gravity

Moves the pointer a part of the way to the point found in this frame, unless the stick is held. The steps are
small at first and grow from frame to frame
================
*/
void update_pointer_gravity(void)
{
    if (pointer.auto_move == 0) {
        int dist_x = pointer.x - gravity.x;
        int dist_y = pointer.y - gravity.y;
        int x;
        int y;
        static int div_val = 1;

        x = *controller1.pointer_x - 128;
        y = *controller1.pointer_y - 128;

        if (gravity.x == 999999999 || gravity.y == 999999999) {
            return;
        }
        gravity.x = 999999999;
        gravity.y = 999999999;
        over_area = 0;

        count = 0;

        if (x < -35 || x >= 36) {
            div_val = gravity.g_strength;
        } else if (y < -35 || y >= 36) {
            div_val = gravity.g_strength;
        } else {
            if ((gravity.g_size / 4 > dist_x || gravity.g_size / 4 > dist_y) && div_val == gravity.g_strength) {
                div_val = gravity.g_strength / 4;
            }

            if (div_val >= 5) {
                div_val -= 4;
            }

            if (dist_x) {
                pointer.x -= dist_x / div_val;
            }

            if (dist_y) {
                pointer.y -= dist_y / div_val;
            }
        }
    }
}

/*
================
init_pointer_gravity

No point and no areas; sets reach and strength
================
*/
void init_pointer_gravity(void)
{
    gravity.x = 999999999;
    gravity.y = 999999999;
    gravity.g_size = 480;
    gravity.g_strength = 40;

    memset(&gravity_header, 0, sizeof(gravity_header));
    memset(gravity_point, 0, sizeof(gravity_point));
}
