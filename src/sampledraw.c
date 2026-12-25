// sampledraw.c -- draws the wave of a sample as a row of lines, one for each pixel

#include "common.h"

int g_nSampleOffX = 27648;
int g_nSampleOffY = 28672;
int g_nSampleZ = 1304;
int g_bDrawSampleData = 0;

/*
================
update_line_list

Works out the lines. With 6 samples or more to a pixel, each line runs from the least to the greatest; otherwise the
lines join up
================
*/
int update_line_list(short *address, int start_range, int end_range, sampdraw_t *pSampDraw)
{
    int i;
    int cy;
    int index;
    int t;
    int skip;
    int maxv;
    int minv;
    int px;
    int py;

    cy = pSampDraw->height / 2;
    index = 0;
    pSampDraw->pLines->nr_lines = 0;

    for (i = 0; i < pSampDraw->width; i++) {
        if (i == 0) {
            px = (pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz1.x = g_nSampleOffX
                    + ((i + pSampDraw->x) << 4)) & 0xFFFF;
            py = (pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz1.y = g_nSampleOffY
                    + ((pSampDraw->y + cy) << 4)) & 0xFFFF;
        } else {
            pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz1.x = px;
            pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz1.y = py;
        }

        skip = (end_range - start_range) / pSampDraw->width;

        if (skip >= 6) {
            maxv = -32768;
            minv = 0x8000;
            for (t = start_range + index; t < start_range + index + skip; t++) {
                if (address[t] > maxv) {
                    maxv = address[t];
                }
                if (address[t] < minv) {
                    minv = address[t];
                }
            }

            index += skip;

            pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz1.x = g_nSampleOffX
                    + ((i + pSampDraw->x) << 4);
            pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz1.y = g_nSampleOffY
                    + ((pSampDraw->y + cy + minv * pSampDraw->height / 64738) << 4);

            pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz2.x = g_nSampleOffX
                    + ((i + pSampDraw->x) << 4);
            pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz2.y = g_nSampleOffY
                    + ((pSampDraw->y + cy + maxv * pSampDraw->height / 64738) << 4);
            pSampDraw->pLines->nr_lines++;
        } else {
            skip = (end_range - start_range) * 0x8000 / pSampDraw->width;

            index += skip;

            px = (pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz2.x = g_nSampleOffX
                    + ((i + pSampDraw->x) << 4)) & 0xFFFF;
            py = (pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines].xyz2.y = g_nSampleOffY
                    + ((pSampDraw->y + cy + address[index / 32768 + start_range] * pSampDraw->height / 64738) << 4))
                    & 0xFFFF;

            pSampDraw->pLines->nr_lines++;
        }
    }

    return pSampDraw->width;
}

/*
================
draw_sample_data
================
*/
int draw_sample_data(sampdraw_t *pSampDraw)
{
    if (g_bDrawSampleData) {
        render_line_list(pSampDraw->pLines);
    }
    return 0;
}

/*
================
initialise_sample_draw

A new wave for a part of the screen, in one colour
================
*/
sampdraw_t *initialise_sample_draw(int x, int y, int width, int height, unsigned int nZ, int r, int g, int b)
{
    int i;
    sampdraw_t *pRet;

    pRet = memalign(64, sizeof(sampdraw_t));

    pRet->x = x;
    pRet->y = y;
    pRet->width = width;
    pRet->height = height;
    pRet->nColour = (g << 8) | r | (b << 16) | 0x80000000;
    pRet->pLines = create_line_list(width * 2);

    for (i = 0; i < width; i++) {
        pRet->pLines->line_set->line_list[i].rgb.r = r;
        pRet->pLines->line_set->line_list[i].rgb.g = g;
        pRet->pLines->line_set->line_list[i].rgb.b = b;

        pRet->pLines->line_set->line_list[i].xyz1.z = nZ;
        pRet->pLines->line_set->line_list[i].xyz2.z = nZ;
    }

    pRet->pLines->nr_lines = 0;

    return pRet;
}

/*
================
sample_draw_select_region

Gives the lines under a sprite the colour of the selection
================
*/
void sample_draw_select_region(PACKET_SPRITE *pSpr, sampdraw_t *pSampDraw)
{
    int i = 0;
    PACKET_LINE *pLine = pSampDraw->pLines->line_set->line_list;
    PACKET_LINE *pEnd;

    while (pLine->xyz1.x < pSpr->xyz1.x && i < pSampDraw->pLines->nr_lines) {
        *(u_int *) &pLine->rgb = pSampDraw->nColour;
        i++;
        pLine++;
    }
    while (pLine->xyz2.x < pSpr->xyz2.x && i < pSampDraw->pLines->nr_lines) {
        *(u_int *) &pLine->rgb = 0x80FFDF28;
        i++;
        pLine++;
    }

    pEnd = &pSampDraw->pLines->line_set->line_list[pSampDraw->pLines->nr_lines];
    while (pLine < pEnd && i < pSampDraw->pLines->nr_lines) {
        *(u_int *) &pLine->rgb = pSampDraw->nColour;
        i++;
        pLine++;
    }
    ASSERT(i == pLine - pSampDraw->pLines->line_set->line_list);
    ASSERT(i == pSampDraw->pLines->nr_lines);
}

/*
================
destroy_sample_draw
================
*/
void destroy_sample_draw(sampdraw_t **ppSampDraw)
{
    if (*ppSampDraw) {
        free_line_list((*ppSampDraw)->pLines);
        free(*ppSampDraw);
        *ppSampDraw = NULL;
    }
}
