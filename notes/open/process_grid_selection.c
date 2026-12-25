// process_grid_selection, griddraw.c -- open
//
// 18 of 142 instructions differ. The original keeps grid->x and grid->y in one register each up to the four limits at the end, here there is
// a copy of both. SWAP is in library.h. Tried: twelve forms of the limits (MIN and MAX, `if` and `else`, the comparisons the other way
// round), and the sums above them in other orders.

#include "common.h"

/*
================
process_grid_selection

Places the sprite of the marked area
================
*/
void process_grid_selection(GRID *grid)
{
    int x0;
    int y0;
    int x1;
    int y1;
    int w;
    int h;
    int maxx;
    int maxy;

    if (grid->selection.selection_mode == 1) {
        w = grid->columns[0].w + grid->columns[0].spacing;
        h = grid->rows[0].h + grid->rows[0].spacing;

        if (grid == get_riff_grid() && *grid->pVScroll) {
            x0 = (95 - grid->selection.column_start) * w - grid->x_pos;
            x1 = (95 - grid->selection.column_end) * w - grid->x_pos;
        } else {
            x0 = grid->selection.column_start * w - grid->x_pos;
            x1 = grid->selection.column_end * w - grid->x_pos;
        }
        y0 = grid->selection.row_start * h - grid->y_pos;
        y1 = grid->selection.row_end * h - grid->y_pos;

        if (x0 > x1) {
            SWAP(x0, x1);
        }
        if (y0 > y1) {
            SWAP(y0, y1);
        }
        if (*grid->pVScroll) {
            SWAP(x0, y0);
            SWAP(x1, y1);
            SWAP(w, h);
        }

        x1 += w;
        y1 += h;
        x0 += grid->x;
        x1 += grid->x;
        y0 += grid->y;
        y1 += grid->y;

        maxx = grid->x + grid->w;
        maxy = grid->y + grid->h;
        x0 = x0 >= grid->x ? x0 > maxx ? maxx : x0 : grid->x;
        x1 = x1 >= grid->x ? x1 > maxx ? maxx : x1 : grid->x;
        y0 = y0 >= grid->y ? y0 > maxy ? maxy : y0 : grid->y;
        y1 = y1 >= grid->y ? y1 > maxy ? maxy : y1 : grid->y;

        grid->selection.sprite->sprite_set->sprite_list[0].xyz1.x = (x0 << 4) + 27648;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz1.y = (y0 << 4) + 28672;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz2.x = (x1 << 4) + 27648;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz2.y = (y1 << 4) + 28672;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz1.z = grid->default_z_value + 8;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz2.z = grid->default_z_value + 8;
        grid->selection.sprite->sprite_set->sprite_list[0].rgb.r = 128;
        grid->selection.sprite->sprite_set->sprite_list[0].rgb.g = 128;
        grid->selection.sprite->sprite_set->sprite_list[0].rgb.b = 128;
        grid->selection.sprite->sprite_set->sprite_list[0].rgb.a = 255;
        grid->selection.sprite->nr_sprites = 1;
    }
}
