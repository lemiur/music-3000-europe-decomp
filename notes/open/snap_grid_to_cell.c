// snap_grid_to_cell, griddraw.c -- open
//
// 26 of 137 instructions differ, all of them by their register: i is in t0 in the original and in a3 here, the address of the cell the other
// way round. Tried: 69 forms, among them x and y set at other places, `while` loops, nested tests and other orders of the comparisons.

#include "common.h"

/*
================
snap_grid_to_cell

After scrolling, moves the grid on until a whole cell is at its edge
================
*/
void snap_grid_to_cell(GRID *grid)
{
    int i;
    int x;
    int y;

    x = 0;
    if (grid->snap_x_on && grid->x_pos != grid->snap_to_x) {
        for (i = 0; i < grid->nr_columns; i++) {
            if (grid->x_pos == x) {
                break;
            }
            if (x < grid->x_pos && x + grid->columns[i].w > grid->x_pos) {
                if (grid->last_x_scroll > 0) {
                    if (grid->snap_x_on) {
                        grid->snap_to_x = x + grid->columns[i].w + grid->columns[i].spacing;
                    }
                    break;
                } else if (grid->last_x_scroll < 0) {
                    if (grid->snap_x_on) {
                        grid->snap_to_x = x;
                    }
                    break;
                }
            }
            x = x + grid->columns[i].w + grid->columns[i].spacing;
        }
    }

    if (grid->snap_y_on && grid->y_pos != grid->snap_to_y) {
        for (i = 0, y = 0; i < grid->nr_rows; i++) {
            if (grid->y_pos == y) {
                break;
            }
            if (y < grid->y_pos && y + grid->rows[i].h > grid->y_pos) {
                if (grid->last_y_scroll > 0) {
                    if (grid->snap_y_on) {
                        grid->snap_to_y = y + grid->rows[i].h + grid->rows[i].spacing;
                    }
                    break;
                } else if (grid->last_y_scroll < 0) {
                    if (grid->snap_y_on) {
                        grid->snap_to_y = y;
                    }
                    break;
                }
            }
            y = y + grid->rows[i].h + grid->rows[i].spacing;
        }
    }

    if (grid->snap_x_on && grid->x_pos < grid->snap_to_x) {
        grid->x_pos++;
        grid->changed = 1;
    }
    if (grid->snap_x_on && grid->x_pos > grid->snap_to_x) {
        grid->x_pos--;
        grid->changed = 1;
    }
    if (grid->snap_y_on && grid->y_pos < grid->snap_to_y) {
        grid->y_pos++;
        grid->changed = 1;
    }
    if (grid->snap_y_on && grid->y_pos > grid->snap_to_y) {
        grid->y_pos--;
        grid->changed = 1;
    }

    update_grid_sprites(grid, -1, -1);
}
