// envelope.c -- envelopes: curves of up to 32 points that change a volume, a pitch or a tempo over time

#include "common.h"

int envelope_check_for_unused;
ENVELOPE *new_envelope_ptr;
ENVELOPE *envelope_ptr[1600];

/*
================
get_free_envelope_nr

Returns the first free number, or -1. Envelope 0 is never given out: it means "none"
================
*/
int get_free_envelope_nr(void)
{
    int i;

    for (i = 1; i < 1600; i++) {
        if (!envelope_ptr[i]) {
            return i;
        }
    }

    return -1;
}

/*
================
get_nr_free_envelope_slots
================
*/
int get_nr_free_envelope_slots(void)
{
    int i;
    int slots;

    slots = 0;
    for (i = 1; i < 1600; i++) {
        if (!envelope_ptr[i]) {
            slots++;
        }
    }

    return slots;
}

/*
================
delete_envelope
================
*/
void delete_envelope(int envelope_nr)
{
    NMF_free(envelope_ptr[envelope_nr]);
    envelope_ptr[envelope_nr] = NULL;
}

/*
================
UnUseEnvelope

Nothing is counted: this only asks for a search for envelopes that aren't used any more
================
*/
void UnUseEnvelope(int envelope_nr)
{
    envelope_check_for_unused = 1;
}

/*
================
UseEnvelope

Does nothing in the release
================
*/
void UseEnvelope(int envelope_nr)
{
}

/*
================
new_envelope

Returns the number of an envelope with these points. If there is one already, it is used again. -1 if there is no room
================
*/
int new_envelope(short HighValue, short LowValue, int NrCalls, u_char nrpoints, u_char delay, u_char loop,
        u_char sustain, ENVELOPE_BD *points)
{
    int i;
    int x;
    int envelope_nr;
    int get_new;

    ASSERT(nrpoints <= 32);

    get_new = 1;
    envelope_nr = -1;
    for (i = 0; i < 1600; i++) {
        if (envelope_ptr[i]) {
            if (envelope_ptr[i]->HighValue == HighValue && envelope_ptr[i]->LowValue == LowValue
                    && envelope_ptr[i]->NrCalls == NrCalls && envelope_ptr[i]->nrpoints == nrpoints
                    && envelope_ptr[i]->delay == delay && envelope_ptr[i]->loop == loop
                    && envelope_ptr[i]->sustain == sustain) {
                for (x = 0; x < nrpoints; x++) {
                    if (envelope_ptr[i]->points[x].offset != points[x].offset
                            || envelope_ptr[i]->points[x].value != points[x].value) {
                        break;
                    }
                }
                if (x == nrpoints) {
                    get_new = 0;
                }
            }
            if (get_new == 0) {
                return i;
            }
        }
    }

    if (get_new == 1) {
        envelope_nr = get_free_envelope_nr();
    }
    if (envelope_nr == -1) {
        return -1;
    }

    new_envelope_ptr = NMF_alloc(sizeof(ENVELOPE), 1, &new_envelope_ptr);
    if (!new_envelope_ptr) {
        return -1;
    }
    memset(new_envelope_ptr, 0, sizeof(ENVELOPE));

    new_envelope_ptr->HighValue = HighValue;
    new_envelope_ptr->LowValue = LowValue;
    new_envelope_ptr->NrCalls = NrCalls;
    new_envelope_ptr->nrpoints = nrpoints;
    new_envelope_ptr->delay = delay;
    new_envelope_ptr->loop = loop;
    new_envelope_ptr->sustain = sustain;
    memcpy(new_envelope_ptr->points, points, sizeof(new_envelope_ptr->points));

    envelope_ptr[envelope_nr] = new_envelope_ptr;
    NMF_update_ptr(new_envelope_ptr, &envelope_ptr[envelope_nr]);

    return envelope_nr;
}

/*
================
find_envelope

Returns the number of an envelope, or -1
================
*/
int find_envelope(ENVELOPE *envelope)
{
    int i;

    for (i = 0; i < 1600; i++) {
        if (envelope_ptr[i] == envelope) {
            return i;
        }
    }

    return -1;
}

/*
================
init_envelope
================
*/
void init_envelope(void)
{
    int i;

    for (i = 0; i < 1600; i++) {
        envelope_ptr[i] = NULL;
    }
    envelope_check_for_unused = 0;
}

/*
================
initialise_envelope_process

Starts an envelope for one note
================
*/
int initialise_envelope_process(ENVELOPE *envelope, ENVELOPE_PROCESS *process)
{
    if (envelope->delay) {
        process->status = 1;
    } else {
        process->status = 2;
    }
    process->sustain = envelope->sustain;
    process->position = 0;
    process->delay_count = envelope->delay;
    process->last_value = envelope->points[0].value;

    return 0;
}

/*
================
initialise_envelope_track_process

Starts an envelope that runs over a stretch of the song and goes from lowval to highval in nrcalls calls
================
*/
int initialise_envelope_track_process(ENVELOPE *envelope, ENVELOPE_TRACK_PROCESS *process, int env_pos, int highval,
        int lowval, int nrcalls)
{
    if (envelope->delay) {
        process->status = 1;
    } else {
        process->status = 2;
    }
    process->sustain = envelope->sustain;
    process->position = 0;
    process->delay_count = envelope->delay;
    process->env_pos = env_pos;
    process->highval = highval;
    process->lowval = lowval;
    process->nrcalls = nrcalls;

    return 0;
}

/*
================
clear_envelope_process_sustain

The note ends: go to the last stretch of the envelope. sustain is 1 to hold at the last point but one, 2 when the note
has just ended, and 3 on the way to the last point
================
*/
int clear_envelope_process_sustain(ENVELOPE *envelope, ENVELOPE_PROCESS *process)
{
    process->position = envelope->points[envelope->nrpoints - 2].offset;
    process->sustain = 2;

    return 0;
}

/*
================
envelope_process

Moves the envelope of a note on by one call. Returns its value
================
*/
int envelope_process(ENVELOPE *envelope, ENVELOPE_PROCESS *process)
{
    int i;
    int pointL;
    int pointR;
    int dist;
    int diff;
    int value;

    if (envelope->NrCalls == 0) {
        scePrintf("Request To Process Bad Envelope\n");
        return 0;
    }
    if (process->status == 0) {
        return process->last_value;
    }
    if (process->status == 1) {
        if (process->delay_count == 0) {
            return envelope->points[0].value;
        }
        process->delay_count--;
    } else if (process->status == 2) {
        pointL = 0;
        for (i = 0; i < envelope->nrpoints - 1; i++) {
            if (process->position >= envelope->points[i].offset
                    && process->position <= envelope->points[i + 1].offset) {
                pointL = i;
                break;
            }
        }
        pointR = pointL + 1;

        dist = envelope->points[pointR].offset - envelope->points[pointL].offset;
        diff = envelope->points[pointR].value - envelope->points[pointL].value;
        value = (diff << 12) / dist * (process->position - envelope->points[pointL].offset);
        value >>= 12;
        value += envelope->points[pointL].value;

        if (process->sustain) {
            if (process->sustain == 1) {
                if (pointL == envelope->nrpoints - 2) {
                    if (envelope->loop) {
                        process->position = 0;
                        return value;
                    }
                    return envelope->points[pointL].value;
                }
                if (process->position == envelope->NrCalls) {
                    if (envelope->loop) {
                        process->position = 0;
                    } else {
                        process->status = 0;
                    }
                } else {
                    process->position++;
                }
            }
            if (process->sustain == 2) {
                int a;
                int v;
                int d;

                a = envelope->points[envelope->nrpoints - 2].value;
                v = process->last_value;
                d = envelope->points[envelope->nrpoints - 1].offset - envelope->points[envelope->nrpoints - 2].offset;
                process->position = envelope->points[envelope->nrpoints - 1].offset - v * d / a;
                value = v;
                process->sustain = 3;
            }
            if (process->sustain == 3) {
                if (process->position == envelope->NrCalls) {
                    process->status = 0;
                } else {
                    process->position++;
                }
            }
        } else {
            if (process->position == envelope->NrCalls) {
                if (envelope->loop) {
                    process->position = 0;
                } else {
                    process->status = 0;
                }
            } else {
                process->position++;
            }
        }
        process->last_value = value;
        return value;
    }
    scePrintf("ERROR @ LINE %d in %s\n", 418, "envelope.c");
    return -1;
}

/*
================
envelope_scale_value
================
*/
int envelope_scale_value(ENVELOPE *envelope, int highest_point_value, int lowest_point_value, int val)
{
    return val * (highest_point_value - lowest_point_value) / envelope->HighValue + lowest_point_value;
}

/*
================
envelope_clear_all
================
*/
void envelope_clear_all(void)
{
    int i;

    for (i = 1599; i >= 0; i--) {
        if (envelope_ptr[i]) {
            NMF_free(envelope_ptr[i]);
            envelope_ptr[i] = NULL;
        }
    }
}

/*
================
CloneEnvelope
================
*/
int CloneEnvelope(int existing_envelope_nr)
{
    int envelope_nr;

    envelope_nr = get_free_envelope_nr();
    if (envelope_nr == -1) {
        return -1;
    }
    new_envelope_ptr = NMF_alloc(sizeof(ENVELOPE), 1, &new_envelope_ptr);
    if (!new_envelope_ptr) {
        return -1;
    }
    memcpy(new_envelope_ptr, envelope_ptr[existing_envelope_nr], sizeof(ENVELOPE));

    envelope_ptr[envelope_nr] = new_envelope_ptr;
    NMF_update_ptr(new_envelope_ptr, &envelope_ptr[envelope_nr]);

    return envelope_nr;
}

/*
================
ChangeEnvelopeProperties

Envelopes can be shared, so a changed one is a new one
================
*/
int ChangeEnvelopeProperties(ENVELOPE *new_env, int envelope_nr)
{
    int new_envelope_nr;

    new_envelope_nr = new_envelope(new_env->HighValue, new_env->LowValue, new_env->NrCalls, new_env->nrpoints,
            new_env->delay, new_env->loop, new_env->sustain, new_env->points);
    UseEnvelope(new_envelope_nr);
    UnUseEnvelope(envelope_nr);

    return new_envelope_nr;
}
