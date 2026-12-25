// envelope_process_track, envelope.c -- open
//
// 12 of 129 instructions differ, all of them by two registers: pos and lowval have each other's. The original has pos in
// $t3 (a7 in the output of `match`) and lowval in $t4.
//
// valueL and valueR must be `short`. As `int` they give the same instructions, but both would be in the debug info, and the
// original's doesn't list them.
//
// Why the registers are exchanged: the compiler gives them out in the order of uses * log2(uses) / length of life. pos has
// 8 uses in 65 instructions (24 / 65 = 0.3692), lowval 9 in 73 (27 / 73 = 0.3699), so lowval is first. In the original pos
// was first. So one or two instructions more stood between the last use of pos and the last use of lowval when the
// registers were given out, and disappeared later.
//
// - `__asm__("")` in front of `process->status = 0` or of `value += lowval` makes the function match. But it leaves a line
//   record of its own there, and the original has none. So it isn't the answer.
// - A message that assigns a global to itself isn't it either: a small global leaves nothing at all with -G8, a large
//   one leaves three instructions.
// - What gave nothing: other orders and types, lowval and highval read elsewhere, the formulas in one to four steps,
//   other variables used again, statements without effect, `else` arms, other loops.
// - Funkmaster Flex has the same function from SN's compiler, and there the form below matches. So it doesn't show what is
//   missing here.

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
        // These leave no record
        int pos;    // our name
        short valueL;    // our name
        short valueR;    // our name
        int lowval;    // our name
        int highval;    // our name

        pointL = 0;
        pos = process->env_pos * envelope->NrCalls / process->nrcalls;
        for (i = 0; i < envelope->nrpoints - 1; i++) {
            if (pos >= envelope->points[i].offset && pos <= envelope->points[i + 1].offset) {
                pointL = i;
                break;
            }
        }
        pointR = pointL + 1;

        valueR = envelope->points[pointR].value;
        valueL = envelope->points[pointL].value;
        dist = envelope->points[pointR].offset - envelope->points[pointL].offset;
        diff = valueR - valueL;
        value = (diff << 12) / dist * (pos - envelope->points[pointL].offset);
        value >>= 12;
        value += valueL;

        lowval = process->lowval;
        highval = process->highval;
        value = value * (highval - lowval) / envelope->HighValue + lowval;

        if (process->nrcalls != process->env_pos) {
            process->env_pos++;
        } else {
            process->status = 0;
            value = envelope->points[envelope->nrpoints - 1].value;
            value = value * (highval - lowval) / envelope->HighValue;
            value += lowval;
        }
        process->last_value = value;
        return value;
    }
    scePrintf("ERROR @ LINE %d in %s\n", 532, "envelope.c");
    return -1;
}
