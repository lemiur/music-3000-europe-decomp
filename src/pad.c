// pad.c -- reads the controllers

#include "common.h"

long idle_frames = 0;
int onpressindex = 1;
int onpress_message_delay = 0;
PADDATA controller1;
PADDATA controller2;
char action_btn_disabled[2];
char btns_disabled[2];
int phase[2];
u_long128 pad_dma_buf[2][16];
char onpresses[12];
char onpress_message[64];

/*
================
Enable_Buttons
================
*/
void Enable_Buttons(int port)
{
    btns_disabled[port] = 0;
}

/*
================
Disable_Buttons
================
*/
void Disable_Buttons(int port)
{
    btns_disabled[port] = 1;
}

/*
================
Enable_Action_Button
================
*/
void Enable_Action_Button(int port)
{
    action_btn_disabled[port] = 0;
}

/*
================
Disable_Action_Button
================
*/
void Disable_Action_Button(int port)
{
    action_btn_disabled[port] = 1;
}

/*
================
reset_onpress_buffer
================
*/
void reset_onpress_buffer(void)
{
    memset(onpresses, 0, sizeof(onpresses));
    onpressindex = 0;
}

/*
================
PadCheck

Reads a controller. The pointer and the scrolling take their values from the D-pad or a stick, as the options say. ON...
is set in the frame in which a button goes down, OFF... when it is released. In the main menu, sequences on the D-pad
unlock a track and skins
================
*/
void PadCheck(PADDATA *p, int port, int slot)
{
    u_char rdata[32];
    u_int data;
    PADDATA new;
    PADDATA orig_pad;
    int lvalue;
    int uvalue;
    int a;

    data = 0;

    if (scePadRead(port, slot, rdata) > 0) {
        data = ((rdata[2] << 8) | rdata[3]) ^ 0xFFFF;
    }
    new.prev_stat = p->prev_stat;
    new.pad_state = p->pad_state;
    new.conected = p->conected;

    new.Left = rdata[9];
    new.Right = rdata[8];
    new.Up = rdata[10];
    new.Down = rdata[11];
    new.L1 = rdata[16];
    new.L2 = rdata[18];
    new.L3 = !(rdata[2] & 2);
    new.Square = rdata[15];
    new.Circle = rdata[13];
    new.Triangle = rdata[12];
    new.Cross = rdata[14];
    new.R1 = rdata[17];
    new.R2 = rdata[19];
    new.R3 = !(rdata[2] & 4);
    new.Select = ((int) data >> 8) & 1;
    new.Start = ((int) data >> 11) & 1;

    new.JOYLx = rdata[6];
    new.JOYLy = rdata[7];
    new.JOYRx = rdata[4];
    new.JOYRy = rdata[5];

    orig_pad = new;

    new.Left = 0;
    new.Right = 0;
    new.Up = 0;
    new.Down = 0;
    new.JOYLx = 127;
    new.JOYLy = 127;
    new.Left = 0;
    new.Right = 0;
    new.Up = 0;
    new.Down = 0;
    new.JOYRx = 127;
    new.JOYRy = 127;

    switch (cconfig[port].pointer) {
    case 1:
        new.JOYRx = (orig_pad.Right >> 1) + 128 - (orig_pad.Left >> 1);
        new.JOYRy = (orig_pad.Down >> 1) + 128 - (orig_pad.Up >> 1);
        break;
    case 2:
        new.JOYRx = orig_pad.JOYLx;
        new.JOYRy = orig_pad.JOYLy;
        break;
    case 3:
        new.JOYRx = orig_pad.JOYRx;
        new.JOYRy = orig_pad.JOYRy;
        break;
    }

    lvalue = 72;
    uvalue = 184;

    switch (cconfig[port].scroll) {
    case 1:
        new.Left = orig_pad.Left;
        new.Right = orig_pad.Right;
        new.Up = orig_pad.Up;
        new.Down = orig_pad.Down;
        break;
    case 2:
        if (orig_pad.JOYLx <= lvalue) {
            new.Left = abs(lvalue - orig_pad.JOYLx) * 2;
        }
        if (orig_pad.JOYLx >= uvalue) {
            new.Right = abs(orig_pad.JOYLx - uvalue) * 2;
        }
        if (orig_pad.JOYLy <= lvalue) {
            new.Up = abs(lvalue - orig_pad.JOYLy) * 2;
        }
        if (orig_pad.JOYLy >= uvalue) {
            new.Down = abs(orig_pad.JOYLy - uvalue) * 2;
        }
        break;
    case 3:
        if (orig_pad.JOYRx <= lvalue) {
            new.Left = abs(lvalue - orig_pad.JOYRx) * 2;
        }
        if (orig_pad.JOYRx >= uvalue) {
            new.Right = abs(orig_pad.JOYRx - uvalue) * 2;
        }
        if (orig_pad.JOYRy <= lvalue) {
            new.Up = abs(lvalue - orig_pad.JOYRy) * 2;
        }
        if (orig_pad.JOYRy >= uvalue) {
            new.Down = abs(orig_pad.JOYRy - uvalue) * 2;
        }
        break;
    }

    new.ONLeft = new.Left && !p->Left;
    new.ONRight = new.Right && !p->Right;
    new.ONUp = new.Up && !p->Up;
    new.ONDown = new.Down && !p->Down;
    new.ONL1 = new.L1 && !p->L1;
    new.ONL2 = new.L2 && !p->L2;
    new.ONL3 = new.L3 & ~p->L3;
    new.ONSquare = new.Square && !p->Square;
    new.ONCircle = new.Circle && !p->Circle;
    new.ONTriangle = new.Triangle && !p->Triangle;
    new.ONCross = new.Cross && !p->Cross;
    new.ONR1 = new.R1 && !p->R1;
    new.ONR2 = new.R2 && !p->R2;
    new.ONR3 = new.R3 & ~p->R3;
    new.ONSelect = new.Select && !p->Select;
    new.ONStart = new.Start && !p->Start;

    if (port == 0) {
        if (current_mode == 18) {
            if (new.ONSelect) {
                reset_onpress_buffer();
            }
            if (new.ONUp) {
                onpresses[onpressindex++] = 'U';
            }
            if (new.ONDown) {
                onpresses[onpressindex++] = 'D';
            }
            if (new.ONLeft) {
                onpresses[onpressindex++] = 'L';
            }
            if (new.ONRight) {
                onpresses[onpressindex++] = 'R';
            }
            onpressindex %= 12;

            if (!strncmp(onpresses, "UDLRUDLRUDLR", 12)) {
                comms_play_vag(8);
                reset_onpress_buffer();

                options.hidden_skins |= 0x80;
                strcpy(onpress_message, "HIDDEN TRACK UNLOCKED");
                onpress_message_delay = 200;
            } else if (!strncmp(onpresses, "LRLRLRLRLRLR", 12)) {
                comms_play_vag(8);
                reset_onpress_buffer();

                options.hidden_skins |= 1;
                strcpy(onpress_message, "HIDDEN SKIN 1 UNLOCKED");
                onpress_message_delay = 200;
            } else if (!strncmp(onpresses, "LLRRLLRRLLRR", 12)) {
                comms_play_vag(8);
                reset_onpress_buffer();

                options.hidden_skins |= 2;
                strcpy(onpress_message, "HIDDEN SKIN 2 UNLOCKED");
                onpress_message_delay = 200;
            } else if (!strncmp(onpresses, "LLLRRRLLLRRR", 12)) {
                comms_play_vag(8);
                reset_onpress_buffer();

                options.hidden_skins |= 4;
                strcpy(onpress_message, "HIDDEN SKIN 3 UNLOCKED");
                onpress_message_delay = 200;
            } else if (!strncmp(onpresses, "LLLLRRRRLLLL", 12)) {
                comms_play_vag(8);
                reset_onpress_buffer();

                options.hidden_skins |= 8;
                strcpy(onpress_message, "HIDDEN SKIN 4 UNLOCKED");
                onpress_message_delay = 200;
            }
            if (onpress_message_delay > 0) {
                onpress_message_delay--;
                if (onpress_message[0]) {
                    a = onpress_message_delay;
                    if (a >= 129) {
                        a = 128;
                    }
                    BF_FntPrintCentre(onpress_message, 50, 590, 400, -1, (a << 24) | 0xFFFFFF, FONT_SIZE_NORM);
                }
            }
        } else {
            onpressindex = 1;
        }
    }

    new.OFFLeft = !new.Left && p->Left;
    new.OFFRight = !new.Right && p->Right;
    new.OFFUp = !new.Up && p->Up;
    new.OFFDown = !new.Down && p->Down;
    new.OFFL1 = !new.L1 && p->L1;
    new.OFFL2 = !new.L2 && p->L2;
    new.OFFL3 = ~new.L3 & p->L3;
    new.OFFSquare = !new.Square && p->Square;
    new.OFFCircle = !new.Circle && p->Circle;
    new.OFFTriangle = !new.Triangle && p->Triangle;
    new.OFFCross = !new.Cross && p->Cross;
    new.OFFR1 = !new.R1 && p->R1;
    new.OFFR2 = !new.R2 && p->R2;
    new.OFFR3 = ~new.R3 & p->R3;
    new.OFFSelect = !new.Select && p->Select;
    new.OFFStart = !new.Start && p->Start;

    new.action_btn = cconfig[port].action_btn;
    new.ONaction_btn = cconfig[port].ONaction_btn;
    new.OFFaction_btn = cconfig[port].OFFaction_btn;
    new.cancel_btn = cconfig[port].cancel_btn;
    new.ONcancel_btn = cconfig[port].ONcancel_btn;
    new.OFFcancel_btn = cconfig[port].OFFcancel_btn;
    new.accept_btn = cconfig[port].accept_btn;
    new.ONaccept_btn = cconfig[port].ONaccept_btn;
    new.OFFaccept_btn = cconfig[port].OFFaccept_btn;
    new.delete_btn = cconfig[port].delete_btn;
    new.ONdelete_btn = cconfig[port].ONdelete_btn;
    new.OFFdelete_btn = cconfig[port].OFFdelete_btn;
    new.pointer_x = cconfig[port].pointer_x;
    new.pointer_y = cconfig[port].pointer_y;

    Set_Btns();

    memcpy(p, &new, sizeof(*p));
    tutinput(p);

    if (action_btn_disabled[port] == 1) {
        *p->action_btn = 0;
        *p->ONaction_btn = 0;
        *p->OFFaction_btn = 0;
    }

    if (btns_disabled[port] == 1) {
        if (p->action_btn) {
            *p->action_btn = 0;
        }
        if (p->ONaction_btn) {
            *p->ONaction_btn = 0;
        }
        if (p->OFFaction_btn) {
            *p->OFFaction_btn = 0;
        }
        if (p->cancel_btn) {
            *p->cancel_btn = 0;
        }
        if (p->ONcancel_btn) {
            *p->ONcancel_btn = 0;
        }
        if (p->OFFcancel_btn) {
            *p->OFFcancel_btn = 0;
        }
        if (p->accept_btn) {
            *p->accept_btn = 0;
        }
        if (p->ONaccept_btn) {
            *p->ONaccept_btn = 0;
        }
        if (p->OFFaccept_btn) {
            *p->OFFaccept_btn = 0;
        }
        if (p->delete_btn) {
            *p->delete_btn = 0;
        }
        if (p->ONdelete_btn) {
            *p->ONdelete_btn = 0;
        }
        if (p->OFFdelete_btn) {
            *p->OFFdelete_btn = 0;
        }
    }

    idle_frames++;
    if (new.ONLeft == 0 && new.ONRight == 0 && new.ONUp == 0 && new.ONDown == 0 && new.ONL1 == 0 && new.ONL2 == 0
            && new.ONL3 == 0 && new.ONSelect == 0 && new.ONSquare == 0 && new.ONCircle == 0 && new.ONTriangle == 0
            && new.ONCross == 0 && new.ONR1 == 0 && new.ONR2 == 0 && new.ONR3 == 0 && new.ONStart == 0
            && new.JOYLx >= 50 && new.JOYLx < 207 && new.JOYLy >= 50 && new.JOYLy < 207 && new.JOYRx >= 50
            && new.JOYRx < 207 && new.JOYRy >= 50 && new.JOYRy < 207) {
        return;
    }

    library_stop_preview();
    SampEditPreviewStop();
    idle_frames = 0;
}

/*
================
PadInit
================
*/
void PadInit(void)
{
    scePadInit(0);
    scePadPortOpen(0, 0, pad_dma_buf[0]);
    scePadPortOpen(1, 0, pad_dma_buf[1]);

    controller1.phase = 0;
    controller1.conected = 0;

    controller2.phase = 0;
    controller2.conected = 0;

    btns_disabled[0] = 0;
    btns_disabled[1] = 0;

    action_btn_disabled[0] = 0;
    action_btn_disabled[1] = 0;

    phase[0] = 0;
    phase[1] = 0;

    Set_Btns();
}

/*
================
Check_Pad_Status

Follows the state that the pad library reports. Returns 0 when the controller has gone
================
*/
int Check_Pad_Status(PADDATA *pad, int port, int slot)
{
    pad->pad_state = scePadGetState(port, slot);

    if (pad->pad_state != pad->prev_stat) {
        pad->prev_stat = pad->pad_state;

        switch (pad->pad_state) {
        case 0:
            scePrintf("Controller is not connected %d\n", port);
            phase[port] = 0;
            pad->phase = 0;
            pad->conected = 0;
            return 0;
        case 1:
            scePrintf("Controller was not found (processing continuing) %d\n", port);
            phase[port] = 0;
            pad->phase = 0;
            pad->conected = 0;
            return 0;
        case 2:
            scePrintf("Detected the CTP 1.0 controller %d\n", port);
            phase[port] = 0;
            pad->phase = 0;
            pad->conected = 0;
            return 0;
        case 5:
            scePrintf("Communicating with controller %d\n", port);
            pad->conected = 1;
            return 1;
        case 6:
            scePrintf("Detected the CTP 2.0 controller %d\n", port);
            pad->conected = 1;
            return 1;
        case 7:
            scePrintf("Communication error detected %d\n", port);
            phase[port] = 0;
            pad->phase = 0;
            pad->conected = 0;
            return 0;
        }
    }
    pad->prev_stat = pad->pad_state;
    return 1;
}

/*
================
Check_Pad_Type

Brings a new controller, step by step, to its analogue mode (40 to 42) and then to its pressure-sensitive buttons (70 to
77). After that, or if it has neither, it reads it in each frame. Returns whether it was read
================
*/
int Check_Pad_Type(PADDATA *p, int port, int slot)
{
    int type = 0;
    int id;
    int exid;

    switch (phase[port]) {
    case 0:
        id = scePadInfoMode(port, slot, 1, 0);
        if (id == 0) {
            break;
        }
        exid = scePadInfoMode(port, slot, 2, 0);
        if (exid > 0) {
            id = exid;
        }
        switch (id) {
        case 4:
            phase[port] = 40;
            break;
        case 7:
            phase[port] = 70;
            break;
        default:
            phase[port] = 99;
            break;
        }
        break;
    case 40:
        if (!scePadInfoMode(port, slot, 4, -1)) {
            phase[port] = 99;
            break;
        }

        phase[port]++;
        // fall through
    case 41:
        if (scePadSetMainMode(port, slot, 1, 3) == 1) {
            phase[port]++;
        }
        break;
    case 42:
        if (scePadGetReqState(port, slot) == 1) {
            phase[port]--;
        }
        if (!scePadGetReqState(port, slot)) {
            phase[port] = 0;
        }
        break;
    case 70:
        if (scePadInfoPressMode(port, slot) == 1) {
            phase[port] = 76;
        } else {
            phase[port] = 99;
        }
        break;
    case 76:
        if (scePadEnterPressMode(port, slot) == 1) {
            phase[port]++;
        }
        break;
    case 77:
        if (scePadGetReqState(port, slot) == 1) {
            phase[port]--;
        }
        if (!scePadGetReqState(port, slot)) {
            phase[port] = 99;
        }
        break;
    default:
        PadCheck(p, port, slot);
        type = 1;
        break;
    }

    p->statustext[0] = '\0';
    p->phase = phase[port];

    return type;
}

/*
================
PadRead
================
*/
int PadRead(PADDATA *p, int port, int slot)
{
    int pad_type;

    Check_Pad_Status(p, port, slot);

    if (p->conected == 1) {
        pad_type = Check_Pad_Type(p, port, slot);
    } else {
        return 0;
    }

    if (pad_type == 0) {
        return 0;
    }

    return 1;
}
