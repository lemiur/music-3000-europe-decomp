// comms.c -- calls to the I/O processor: sound output, sound effects, USB and CD sampling. A call waits, in a loop with
// a short delay, until the one before has ended and then until it has ended itself

#include "common.h"

int sif_ended = 1;
int comms_init_ok = 0;
int usb_plugged_in = 0;
void (*sampler_callback_func)() = NULL;
static u_int sdata[32];
static u_int rdata[32];
sceSifQueueData qd;
sceSifServeData sd0;
sceSifServeData sd1;
sceSifServeData *rdp;
static sceSifClientData cd0;
static sceSifClientData cd1;
static sceSifClientData cd2;
static unsigned int usbbuffer[128];
static unsigned short bigbuffer[5120];

/*
================
intr_func

End of a call to the I/O processor
================
*/
void intr_func(void *data)
{
    sif_ended = 1;
}

/*
================
comms_start_audio_dma
================
*/
void comms_start_audio_dma(int ee_address, int size, int samplerate)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sdata[0] = ee_address;
    sdata[1] = size;
    sdata[2] = samplerate;
    sceSifCallRpc(&cd0, 33, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_get_buffer_position
================
*/
int comms_get_buffer_position(void)
{
    int buffer_position;

    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd0, 35, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    FlushCache(0);
    buffer_position = rdata[0];
    return buffer_position;
}

/*
================
comms_set_master_volume
================
*/
void comms_set_master_volume(int master_volume)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sdata[0] = master_volume;
    sceSifCallRpc(&cd0, 36, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_stop_audio_dma
================
*/
void comms_stop_audio_dma(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd0, 34, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_clear_iop_buffers
================
*/
void comms_clear_iop_buffers(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd0, 37, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_set_sound_fx_volume
================
*/
void comms_set_sound_fx_volume(int volume)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sdata[0] = volume;
    sceSifCallRpc(&cd0, 38, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_send_vag_to_iop

Copies the interface's sound effects to the I/O processor
================
*/
void comms_send_vag_to_iop(int ee_address, int size)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sdata[0] = ee_address;
    sdata[1] = size;
    sceSifCallRpc(&cd1, 97, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
any_channel_used

A channel of the mixer that plays, 0 if the song plays, or -1
================
*/
int any_channel_used(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        if (channels[i].flags & 4) {
            return i;
        }
    }

    if (PS_get_song_mode() >= 2) {
        return 0;
    }
    return -1;
}

/*
================
comms_play_vag

Plays a sound effect of the interface, unless the song or a sample can be heard
================
*/
void comms_play_vag(int sample_nr)
{
    int ch_used = any_channel_used();

    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    if (sif_ended == 0) {
        scePrintf("sif zero\n");
    } else if (ch_used == -1) {
        while (sif_ended == 0) {
            int i;

            for (i = 0; i < 10; i += 2) {
                i--;
            }
        }
        sif_ended = 0;
        sdata[0] = sample_nr;
        sceSifCallRpc(&cd1, 98, 0, sdata, 128, rdata, 128, intr_func, rdata);
        while (sif_ended == 0) {
            int i;

            for (i = 0; i < 10; i += 2) {
                i--;
            }
        }
    }
}

/*
================
comms_play_vag_loop
================
*/
void comms_play_vag_loop(int sample_nr)
{
    int ch_used = any_channel_used();

    if (ch_used == -1) {
        while (sif_ended == 0) {
            int i;

            for (i = 0; i < 10; i += 2) {
                i--;
            }
        }
        sif_ended = 0;
        sdata[0] = sample_nr;
        sceSifCallRpc(&cd1, 102, 0, sdata, 128, rdata, 128, intr_func, rdata);
        while (sif_ended == 0) {
            int i;

            for (i = 0; i < 10; i += 2) {
                i--;
            }
        }
    }
}

/*
================
comms_stop_vag_loop
================
*/
void comms_stop_vag_loop(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 103, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_play_vag_pair
================
*/
void comms_play_vag_pair(int sample_nr_L, int sample_nr_R)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sdata[0] = sample_nr_L;
    sdata[1] = sample_nr_R;
    sceSifCallRpc(&cd1, 99, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_stop_vag_pair
================
*/
void comms_stop_vag_pair(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 100, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_stop_vag
================
*/
void comms_stop_vag(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 101, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_usbsampler_open
================
*/
void comms_usbsampler_open(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 49, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_usbsampler_setvolume
================
*/
void comms_usbsampler_setvolume(int volume)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sdata[0] = volume;
    sceSifCallRpc(&cd1, 52, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_usbsampler_close
================
*/
void comms_usbsampler_close(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 50, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_usbsampler_attached
================
*/
int comms_usbsampler_attached(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 51, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    return rdata[0];
}

/*
================
comms_cdsampler_open

Sampling from a music CD. It takes the place of the USB sampler
================
*/
void comms_cdsampler_open(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 65, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    usb_plugged_in = 1;
}

/*
================
comms_cdsampler_close
================
*/
void comms_cdsampler_close(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 66, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    usb_plugged_in = 0;
}

/*
================
comms_cdsampler_prev
================
*/
void comms_cdsampler_prev(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 67, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_cdsampler_rew
================
*/
void comms_cdsampler_rew(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 68, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_cdsampler_play
================
*/
void comms_cdsampler_play(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 69, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_cdsampler_pause
================
*/
void comms_cdsampler_pause(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 70, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_cdsampler_record
================
*/
void comms_cdsampler_record(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 71, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_cdsampler_stop
================
*/
void comms_cdsampler_stop(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 72, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_cdsampler_fwd
================
*/
void comms_cdsampler_fwd(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 73, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_cdsampler_next
================
*/
void comms_cdsampler_next(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 74, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
}

/*
================
comms_cdsampler_ti
================
*/
int comms_cdsampler_ti(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 75, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    FlushCache(0);
    return rdata[0];
}

/*
================
comms_cdsampler_tl
================
*/
int comms_cdsampler_tl(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 76, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    FlushCache(0);
    return rdata[0];
}

/*
================
comms_cdsampler_tp
================
*/
int comms_cdsampler_tp(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 77, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    FlushCache(0);
    return rdata[0];
}

/*
================
comms_cdsampler_status
================
*/
int comms_cdsampler_status(void)
{
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    sif_ended = 0;
    sceSifCallRpc(&cd1, 78, 0, sdata, 128, rdata, 128, intr_func, rdata);
    while (sif_ended == 0) {
        int i;

        for (i = 0; i < 10; i += 2) {
            i--;
        }
    }
    FlushCache(0);
    return rdata[0];
}

/*
================
irq_func
================
*/
void *irq_func(unsigned int fno, void *data, int size)
{
    return data;
}

/*
================
process_usb_functions

The I/O processor reports that the USB sampler was plugged in or pulled out
================
*/
void *process_usb_functions(unsigned int fno, void *data, int size)
{
    switch (fno) {
    case 81:
        scePrintf("-------------------------------------------------\n");
        scePrintf("--------------- sampler plugged in --------------\n");
        scePrintf("-------------------------------------------------\n");
        usb_plugged_in = 1;
        break;
    case 82:
        scePrintf("-------------------------------------------------\n");
        scePrintf("--------------- sampler unplugged  --------------\n");
        scePrintf("-------------------------------------------------\n");
        usb_plugged_in = 0;
        break;
    }

    return data;
}

/*
================
set_sampler_callback
================
*/
void set_sampler_callback(void (*sample_callback)())
{
    sampler_callback_func = sample_callback;
}

/*
================
process_usb_big_trans

The I/O processor sends recorded sound
================
*/
void *process_usb_big_trans(unsigned int fno, void *data, int size)
{
    if (sampler_callback_func) {
        sampler_callback_func(data, size);
    }
    return data;
}

/*
================
comms_init

The communication thread: connects to the I/O processor's three services, then answers its calls for ever
================
*/
int comms_init(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        sceGsSyncV(0);
    }
    scePrintf("binding DMA_FUNCTIONS...\n");
    while (1) {
        if (sceSifBindRpc(&cd0, 17, 0) < 0) {
            scePrintf("bind error\n");
            BREAK();
        }

        if (cd0.serve) {
            break;
        }
        i = 0x10000;
        while (i--) {
        }
    }
    for (i = 0; i < 4; i++) {
        sceGsSyncV(0);
    }
    scePrintf("binding USB_FUCNTIONS...\n");
    while (1) {
        if (sceSifBindRpc(&cd1, 18, 0) < 0) {
            scePrintf("bind error\n");
            BREAK();
        }

        if (cd1.serve) {
            break;
        }
        i = 0x10000;
        while (i--) {
        }
    }
    for (i = 0; i < 4; i++) {
        sceGsSyncV(0);
    }
    scePrintf("binding CD_FUCNTIONS...\n");
    while (1) {
        // BUG: binds cd2, but the test below asks whether cd1 is connected, which it already is
        if (sceSifBindRpc(&cd2, 21, 0) < 0) {
            scePrintf("bind error\n");
            BREAK();
        }

        if (cd1.serve) {
            break;
        }
        i = 0x10000;
        while (i--) {
        }
    }

    sceSifSetRpcQueue(&qd, GetThreadId());
    sceSifRegisterRpc(&sd0, 19, process_usb_functions, usbbuffer, irq_func, NULL, &qd);
    sceSifRegisterRpc(&sd1, 20, process_usb_big_trans, bigbuffer, irq_func, NULL, &qd);
    comms_init_ok = 1;

    while (1) {
        while ((rdp = sceSifGetNextRequest(&qd)) != NULL) {
            sceSifExecRequest(rdp);
        }

        SleepThread();
    }

    return 0;
}
