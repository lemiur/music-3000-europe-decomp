// envelope_process_track, envelope.c -- open
//
// 12 of 129 instructions differ, all of them by their register. In the original the address of the points' values is loaded first (t2), then
// lowval, highval and HighValue (t4 to t6); here the address comes last. Tried: the operands of the sum in other orders, the sum split into
// several statements, highval and lowval read at four other places, no `pos` (111 differ), and no lowval and highval (25).

#include "common.h"

/*
================
envelope_process_track

Moves an envelope of the song on by one call. Returns its value
================
*/
int envelope_process_track(ENVELOPE *envelope, ENVELOPE_TRACK_PROCESS *process)
{
    int pointL;
    int pointR;
    int i;
    int dist;
    int diff;
    int value;
    int pos;
    int lowval;
    int highval;

    if (process->status == 0) {
        return process->last_value;
    }
    if (process->status == 1) {
        if (process->delay_count == 0) {
            return envelope->points[0].value;
        }
        process->delay_count--;
    }
    if (process->status == 2) {
        pointL = 0;
        pos = process->env_pos * envelope->NrCalls / process->nrcalls;
        for (i = 0; i < envelope->nrpoints - 1; i++) {
            if (pos >= envelope->points[i].offset && pos <= envelope->points[i + 1].offset) {
                pointL = i;
                break;
            }
        }
        lowval = process->lowval;
        highval = process->highval;
        pointR = pointL + 1;

        diff = envelope->points[pointR].value - envelope->points[pointL].value;
        dist = envelope->points[pointR].offset - envelope->points[pointL].offset;
        value = (diff << 12) / dist * (pos - envelope->points[pointL].offset);
        value >>= 12;
        value += envelope->points[pointL].value;
        value = value * (highval - lowval) / envelope->HighValue + lowval;

        if (process->nrcalls != process->env_pos) {
            process->env_pos++;
        } else {
            process->status = 0;
            value = envelope->points[envelope->nrpoints - 1].value * (process->highval - process->lowval)
                    / envelope->HighValue + process->lowval;
        }
        process->last_value = value;
        return value;
    }
    scePrintf("ERROR @ LINE %d in %s\n", 532, "envelope.c");
    return -1;
}
