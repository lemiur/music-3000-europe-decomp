// sampler.c -- the USB sampler: commands to the IOP, which runs the driver, and its answers

#include "common.h"

int comms_frame = 0;
int comms_count = 0;
int transfer_complete = 0;
int comms_wait = 0;
int long_data_wait = 0;
int current_command = 0;
int data_count = 0;
int item_count = 0;
int usb_sampler_plugged_in = 0;
short *prev_address = NULL;
struct { int type; int *data; } comms_info[] = {
    { 1, NULL },
    { 2, NULL },
    { 3, NULL },
    { 4, NULL },
    { 5, NULL },
    { 6, NULL },
    { 7, NULL },
    { 8, NULL }
};
int sampling = 0;
static int COMMS_result[16];
int *comms_buf;
int *iop_comms_buf;
unsigned int out_data[8192];
sceSifCmdHdr sch;
sceSifCmdSRData srd;

/*
================
WaitForTransferComplete

Waits until the IOP reports that it has the data
================
*/
void WaitForTransferComplete(void)
{
    do {
        FlushCache(0);
    } while (transfer_complete == 0);
}

/*
================
SS_comms_send_data

Sends a command, words of which the first is its number, to the IOP
================
*/
void SS_comms_send_data(unsigned int *data, int length, int wait_for_completion)
{
    unsigned int id;

    transfer_complete = 0;

    comms_wait = 1;
    FlushCache(0);

    sch.opt = 255;

    do {
        id = sceSifSendCmd(1, &sch, 112, data, iop_comms_buf, length + 8);
    } while (id == 0);

    while (sceSifDmaStat(id) >= 0) {
    }
    if (wait_for_completion) {
        WaitForTransferComplete();
    }
}

/*
================
SS_process_comms_data

An answer of the IOP: 6 the data has arrived, 7 the sampler was unplugged, 8 it was plugged in
================
*/
void SS_process_comms_data(int command)
{
    switch (command) {
    case 7:
        usb_sampler_plugged_in = 0;
        break;
    case 8:
        usb_sampler_plugged_in = 1;
        break;
    case 6:
        transfer_complete = 1;
        break;
    }
}

/*
================
sampler_is_attached

Asks the IOP whether there is a sampler
================
*/
int sampler_is_attached(void)
{
    int i = 0;

    out_data[i++] = 1;
    out_data[i++] = (unsigned int) COMMS_result;

    SS_comms_send_data(out_data, i * 4, 1);

    return COMMS_result[0];
}

/*
================
sampler_start_sample

Starts to record to an address in the main memory
================
*/
void sampler_start_sample(int ee_addr)
{
    int i = 0;

    out_data[i++] = 3;
    out_data[i++] = ee_addr;

    SS_comms_send_data(out_data, i * 4, 0);

    sampling = 1;
}

/*
================
sampler_close_sampler

Stops the sampler
================
*/
void sampler_close_sampler(void)
{
    int i = 0;

    out_data[i++] = 5;
    SS_comms_send_data(out_data, i * 4, 0);
}
