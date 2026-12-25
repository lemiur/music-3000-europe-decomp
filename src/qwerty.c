// qwerty.c -- the keyboard on the screen, for one or two lines of text

#include "common.h"

#define isupper(c) ((_ctype_ + 1)[(unsigned int) (c)] & 1)
#define tolower(c) ({ int __x = (c); isupper(__x) ? __x - 'A' + 'a' : __x; })

enum {
    QWERTY_CAPS,
    QWERTY_TOGGLE,
    QWERTY_SPACE,
    QWERTY_CR,
    QWERTY_CONFIRM
};

static void InitQwerty(void);
static void DoDeleteAction(void);
static void CloseQwerty(void);

SPRITE_LIST *g_pConfirm = NULL;
const unsigned char g_nCharMap[2][4][11] = {
    {
        { 49, 50, 51, 52, 53, 54, 55, 56, 57, 48, 45 },
        { 81, 87, 69, 82, 84, 89, 85, 73, 79, 80, 39 },
        { 65, 83, 68, 70, 71, 72, 74, 75, 76, 40, 41 },
        { 90, 88, 67, 86, 66, 78, 77, 44, 46, 47, 63 }
    },
    {
        { 33, 34, 35, 36, 37, 94, 38, 42, 43, 124, 58 },
        { 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139 },
        { 140, 141, 142, 143, 144, 147, 148, 149, 150, 151, 152 },
        { 153, 154, 160, 161, 162, 163, 164, 165, 60, 62, 64 }
    }
};
qwerty_icon_t g_QwertyIcons[] = {
    { ICON_QWERTY_LEFT, -1, 226, 290 },
    { ICON_QWERTY_MID1, -1, 233, 290 },
    { ICON_QWERTY_MID1, -1, 245, 290 },
    { ICON_QWERTY_MID2, -1, 257, 290 },
    { ICON_QWERTY_RIGHT, -1, 264, 290 },
    { ICON_QWERTY_LEFT, -1, 271, 290 },
    { ICON_QWERTY_MID1, -1, 278, 290 },
    { ICON_QWERTY_MID1, -1, 290, 290 },
    { ICON_QWERTY_MID2, -1, 302, 290 },
    { ICON_QWERTY_RIGHT, -1, 309, 290 },
    { ICON_QWERTY_LEFT, -1, 320, 290 },
    { ICON_QWERTY_MID1, -1, 327, 290 },
    { ICON_QWERTY_MID1, -1, 339, 290 },
    { ICON_QWERTY_MID1, -1, 351, 290 },
    { ICON_QWERTY_MID1, -1, 363, 290 },
    { ICON_QWERTY_MID1, -1, 375, 290 },
    { ICON_QWERTY_MID1, -1, 387, 290 },
    { ICON_QWERTY_MID1, -1, 399, 290 },
    { ICON_QWERTY_RIGHT, -1, 411, 290 },
    { ICON_QWERTY_LEFT, -1, 422, 290 },
    { ICON_QWERTY_MID1, -1, 429, 290 },
    { ICON_QWERTY_MID1, -1, 441, 290 },
    { ICON_QWERTY_MID2, -1, 453, 290 },
    { ICON_QWERTY_RIGHT, -1, 460, 290 },
    { ICON_QWERTY_LEFT, -1, 467, 290 },
    { ICON_QWERTY_MID1, -1, 474, 290 },
    { ICON_QWERTY_MID1, -1, 486, 290 },
    { ICON_QWERTY_MID2, -1, 498, 290 },
    { ICON_QWERTY_RIGHT, -1, 505, 290 },
    { ICON_QWERTY_TEXT_LEFT, -1, 226, 167 },
    { ICON_QWERTY_TEXT_MID, -1, 233, 167 },
    { ICON_QWERTY_TEXT_MID, -1, 272, 167 },
    { ICON_QWERTY_TEXT_MID, -1, 311, 167 },
    { ICON_QWERTY_TEXT_MID, -1, 350, 167 },
    { ICON_QWERTY_TEXT_MID, -1, 389, 167 },
    { ICON_QWERTY_TEXT_MID, -1, 428, 167 },
    { ICON_QWERTY_TEXT_MID, -1, 467, 167 },
    { ICON_QWERTY_TEXT_RIGHT, -1, 506, 167 }
};
qwerty_button_t g_QwertyButton[] = {
    { NULL, 226, 290, 45, 17, 276, NULL, ICON_QWERTY_CAPS_OFF, -1 },
    { NULL, 271, 290, 45, 17, 277, NULL, ICON_QWERTY_SYMBOL_ON, -1 },
    { NULL, 320, 290, 98, 17, 0, "SPACE", 0, -1 },
    { NULL, 422, 290, 45, 17, 279, NULL, ICON_QWERTY_CR, -1 },
    { NULL, 467, 290, 45, 17, 280, NULL, ICON_QWERTY_CONFIRM, -1 }
};
eQwertyState g_nState = QWERTY_STATE_OFF;
int qwerty_special_enabled = 1;
char keys[46] = "1234567890.qwertyuiop'asdfghjkl()zxcvbnm,./?";
int g_nCurChar;
int g_nIcons[4][11];
BUTTON *g_pButtons[4][11];
BUTTON *g_pLastButton;
int g_bSpecials;
int g_bShifted;
int g_nKeyDims[2];
unsigned char g_EnteredString[2][27];
int g_nCurLine;
int g_nCount;
int g_nQwertyRepeat;
pQwertyFunc qwerty_confirm_callback;
pQwertyFunc2 qwerty_confirm_callback2;
int qwerty_max_chars[2];
int qwerty_max_lines;

/*
================
keyboardactive
================
*/
int keyboardactive(void)
{
    return g_nState != QWERTY_STATE_OFF;
}

/*
================
qwerty_get_uppercase_button
================
*/
BUTTON *qwerty_get_uppercase_button(void)
{
    return g_QwertyButton[0].pButton;
}

/*
================
qwerty_get_special_button
================
*/
BUTTON *qwerty_get_special_button(void)
{
    return g_QwertyButton[1].pButton;
}

/*
================
qwerty_get_space_button
================
*/
BUTTON *qwerty_get_space_button(void)
{
    return g_QwertyButton[2].pButton;
}

/*
================
qwerty_get_accept_button
================
*/
BUTTON *qwerty_get_accept_button(void)
{
    return g_QwertyButton[4].pButton;
}

/*
================
qwerty_get_letter_button

The key of a character, for the tutorial
================
*/
BUTTON *qwerty_get_letter_button(int letter)
{
    int j;
    int row;
    int column;

    if (letter >= 'A' && letter <= 'Z') {
        letter += 'a' - 'A';
    }
    for (j = 0; j < 46U; j++) {
        if (keys[j] == letter) {
            break;
        }
    }
    if (j == 46) {
        scePrintf("Failed to find requested letter\n");
        while (1) {
        }
    }
    row = j / 11;
    column = j - row * 11;
    if (row >= 4) {
        scePrintf("Row number too big\n");
        while (1) {
        }
    }
    if (column >= 11) {
        scePrintf("Column number too big\n");
        while (1) {
        }
    }
    return g_pButtons[row][column];
}

/*
================
qwerty_slide_out

Opens the keyboard. Text, callback and limits are set after this
================
*/
void qwerty_slide_out(void)
{
    if (g_nState == QWERTY_STATE_OFF) {
        InitQwerty();
        g_nState = QWERTY_STATE_SLIDING_ON;
        qwerty_max_chars[1] = 26;
        qwerty_max_chars[0] = 26;
    }
}

/*
================
qwerty_set_text
================
*/
void qwerty_set_text(char *set_text)
{
    if (g_QwertyButton[3].nIdx > 0) {
        BF_IconEditRGBA(g_QwertyButton[3].nIdx, 0x80808080);
    }
    memset(g_EnteredString, 0, sizeof(g_EnteredString));
    qwerty_max_lines = 1;
    g_nCurLine = 0;

    if (set_text) {
        g_nCurChar = strlen(set_text);
        strcpy(g_EnteredString[0], set_text);
    } else {
        g_nCurChar = 0;
    }
}

/*
================
qwerty_set_text2
================
*/
void qwerty_set_text2(char *set_text1, char *set_text2)
{
    qwerty_set_text(set_text1);
    qwerty_max_lines = 2;

    if (g_QwertyButton[3].nIdx > 0) {
        BF_IconEditRGBA(g_QwertyButton[3].nIdx, 0x80FFFFFF);
    }
    if (*set_text2) {
        g_nCurLine = 1;
        strcpy(g_EnteredString[1], set_text2);
        g_nCurChar = strlen(set_text2);
    }
}

/*
================
qwerty_set_confirm_callback
================
*/
void qwerty_set_confirm_callback(pQwertyFunc the_qwerty_confirm_callback)
{
    qwerty_confirm_callback = the_qwerty_confirm_callback;
}

/*
================
qwerty_set_confirm_callback2
================
*/
void qwerty_set_confirm_callback2(pQwertyFunc2 the_qwerty_confirm_callback2)
{
    qwerty_confirm_callback2 = the_qwerty_confirm_callback2;
}

/*
================
qwerty_set_max_chars
================
*/
void qwerty_set_max_chars(int max_chars)
{
    qwerty_max_chars[0] = MIN(26, max_chars);
}

/*
================
qwerty_set_max_chars2
================
*/
void qwerty_set_max_chars2(int max_chars1, int max_chars2)
{
    qwerty_max_chars[0] = MIN(26, max_chars1);
    qwerty_max_chars[1] = MIN(26, max_chars2);
}

/*
================
QwertyClick

A key was pressed, and is held: it repeats after 30 frames. A key's data is its character. The pad's delete button calls
it with 1 in place of a button
================
*/
static void QwertyClick(struct _BUTTON_ *btn)
{
    unsigned char nChar = (unsigned char) ((int) btn >= 2 ? btn->data_store : 0);
    int bNewLine = 0;

    g_pLastButton = btn;

    if (tutorialmode == 0) {
        if (g_nQwertyRepeat == 0) {
            g_nQwertyRepeat = 1;
        } else if (++g_nQwertyRepeat < 30) {
            return;
        } else if ((frame_cnt & 7) != 7) {
            return;
        }
    }

    if (btn == (struct _BUTTON_ *) 0x1) {
        DoDeleteAction();
    } else {
        comms_play_vag(12);

        if (btn == g_QwertyButton[2].pButton) {
            nChar = ' ';
        }
        if (btn->data_store || nChar == ' ') {
            int nMax;
            int nLen;

            nMax = qwerty_max_chars[g_nCurLine];
            nLen = strlen(g_EnteredString[g_nCurLine]);

            if (nMax > MAX(nLen, g_nCurChar)) {
                memmove(&g_EnteredString[g_nCurLine][g_nCurChar + 1], &g_EnteredString[g_nCurLine][g_nCurChar],
                        strlen(&g_EnteredString[g_nCurLine][g_nCurChar]));

                g_EnteredString[g_nCurLine][g_nCurChar++] = nChar;

                if (g_nCurChar == nLen && g_nCurChar == nMax) {
                    bNewLine = 1;
                }
            }
        } else if (btn == g_QwertyButton[0].pButton) {
            g_bShifted = !g_bShifted;
        } else if (btn == g_QwertyButton[1].pButton && qwerty_special_enabled) {
            g_bSpecials = !g_bSpecials;
        } else if (btn == g_QwertyButton[3].pButton) {
            bNewLine = 1;
        } else if (btn == g_QwertyButton[4].pButton) {
            if (qwerty_confirm_callback2) {
                qwerty_confirm_callback2(g_EnteredString[0], g_EnteredString[1]);
            } else if (qwerty_confirm_callback) {
                qwerty_confirm_callback(g_EnteredString[0]);
            }
            comms_play_vag(15);

            g_nState = QWERTY_STATE_SLIDING_OFF;
        }
        if (bNewLine) {
            if (qwerty_max_lines - 1 > g_nCurLine) {
                g_nCurLine++;
                g_nCurChar = 0;

                while (1) {
                    if (g_EnteredString[g_nCurLine][g_nCurChar] == 0) {
                        break;
                    }
                    g_nCurChar++;
                }
            }
        }

        BF_IconEditIcon(g_QwertyButton[0].nIdx, g_bShifted ? ICON_QWERTY_CAPS_ON : ICON_QWERTY_CAPS_OFF);
        BF_IconEditIcon(g_QwertyButton[1].nIdx, g_bSpecials ? ICON_QWERTY_SYMBOL_OFF : ICON_QWERTY_SYMBOL_ON);
    }
}

/*
================
QwertyClickOff
================
*/
static void QwertyClickOff(BUTTON *btn)
{
    g_nQwertyRepeat = 0;
    g_pLastButton = NULL;
}

/*
================
BuildConfirmSprite

The window behind the keyboard
================
*/
static void BuildConfirmSprite(void)
{
    static const unsigned int nSpriteData[4][5] = { { 146, 162, 387, 149, 0x60050505 },
            { 533, 195, 21, 81, 0x60050505 }, { 146, 158, 387, 3, 0x60FFFFFF }, { 146, 312, 387, 3, 0x60FFFFFF } };
    int i;

    if (!g_pConfirm) {
        return;
    }
    for (i = 0; i < 4; i++) {
        int nXOffs = (((int) g_fCurOffset[17][0] + nSpriteData[i][0]) << 4) + 27648;
        int nYOffs = (((int) g_fCurOffset[17][1] + nSpriteData[i][1]) << 4) + 28672;

        g_pConfirm->sprite_set->sprite_list[i].xyz1.x = nXOffs;
        g_pConfirm->sprite_set->sprite_list[i].xyz1.y = nYOffs;

        g_pConfirm->sprite_set->sprite_list[i].xyz2.x = nXOffs + (nSpriteData[i][2] << 4);
        g_pConfirm->sprite_set->sprite_list[i].xyz2.y = nYOffs + (nSpriteData[i][3] << 4);
        g_pConfirm->sprite_set->sprite_list[i].xyz2.z = 2000;

        // stores what it has read, in the original as well
        g_pConfirm->sprite_set->sprite_list[i].xyz2.y = g_pConfirm->sprite_set->sprite_list[i].xyz2.y;
        *(int *) &g_pConfirm->sprite_set->sprite_list[i].rgb = nSpriteData[i][4];
    }
}

/*
================
InitQwerty
================
*/
static void InitQwerty(void)
{
    int i;
    int j;
    int nCurX;
    int nCurY;

    comms_play_vag(14);

    memset(g_nIcons, 255, sizeof(g_nIcons));
    memset(g_pButtons, 0, sizeof(g_pButtons));
    memset(g_EnteredString, 0, sizeof(g_EnteredString));

    qwerty_confirm_callback = NULL;
    qwerty_confirm_callback2 = NULL;

    qwerty_special_enabled = 1;

    BF_IconGetSize(ICON_RHYTHM, g_nKeyDims, &g_nKeyDims[1]);

    g_pConfirm = create_sprite_list(5, 0, 0);
    BuildConfirmSprite();

    nCurY = 211;
    g_nQwertyRepeat = 0;
    g_nCount = 0;
    g_nCurChar = 0;
    g_nCurLine = 0;
    g_bShifted = 0;
    g_bSpecials = 0;

    for (i = 0; i < 4; i++) {
        nCurX = 224;
        for (j = 0; j < 11; j++) {
            g_nIcons[i][j] = BF_IconPrint(ICON_QWERTY_KEY, 0, 0, 2100, 0x40FFDF28, 0);
            g_pButtons[i][j] = Create_Button(nCurX, nCurY, g_nKeyDims[0], g_nKeyDims[1], QwertyClick, QwertyClickOff,
                    NULL, QwertyClickOff, 1, NULL, NO_MESSAGE);

            nCurX += 26;
        }

        nCurY += 17;
    }

    for (i = 0; i < 38; i++) {
        g_QwertyIcons[i].nIconId = BF_IconPrint(g_QwertyIcons[i].nIcon, 0, 0, 2100, 0x40FFDF28, 0);
    }

    for (i = 0; i < 5; i++) {
        if (g_QwertyButton[i].nIconOn) {
            unsigned int nColour = i == 3 && qwerty_max_lines == 1 ? 0x80808080 : 0x80FFFFFF;

            g_QwertyButton[i].nIdx = BF_IconPrint(g_QwertyButton[i].nIconOn, 0, 0, 2100, nColour, 0);
        }

        g_QwertyButton[i].pButton = Create_Button(g_QwertyButton[i].nXPos, g_QwertyButton[i].nYPos,
                g_QwertyButton[i].nXSize, g_QwertyButton[i].nYSize, QwertyClick, QwertyClickOff, NULL, NULL, 1, NULL,
                g_QwertyButton[i].nToolTip);

        g_QwertyButton[i].pButton->data_store = NULL;
    }
}

/*
================
IsQwertyActive

0, or how far the keyboard has slid in: 125 when it is there
================
*/
int IsQwertyActive(void)
{
    if (g_nState) {
        return g_nCount * 5;
    } else {
        return 0;
    }
}

/*
================
DoDeleteAction

Deletes the character in front of the cursor, or goes to the end of the line before
================
*/
static void DoDeleteAction(void)
{
    comms_play_vag(12);
    if (g_nCurChar > 0) {
        int nLen;

        nLen = strlen(&g_EnteredString[g_nCurLine][g_nCurChar - 1]);
        if (nLen) {
            memmove(&g_EnteredString[g_nCurLine][g_nCurChar - 1], &g_EnteredString[g_nCurLine][g_nCurChar], nLen);

            g_nCurChar--;
        }
    } else if (g_nCurLine > 0) {
        g_nCurLine--;
        g_nCurChar = 0;
        while (g_EnteredString[g_nCurLine][g_nCurChar]) {
            g_nCurChar++;
        }
    }
    callback_deleteletter();
    *controller1.OFFdelete_btn = 0;
}

/*
================
DoQwerty

One frame of the keyboard: slides it, moves the cursor, handles the buttons and draws the text
================
*/
void DoQwerty(void)
{
    char Str[2];
    int i;
    int j;
    int nCurX;
    int nCurY;
    int nOffX;
    int bPutCursorToEnd;

    memset(Str, 0, sizeof(Str));

    if (qwerty_special_enabled) {
        BF_IconEditRGBA(g_QwertyButton[1].nIdx, 0x80FFFFFF);
    } else {
        BF_IconEditRGBA(g_QwertyButton[1].nIdx, 0x80808080);
    }
    if (g_nState == QWERTY_STATE_OFF) {
        return;
    } else if (g_nState == QWERTY_STATE_ON) {
        if (*controller1.OFFcancel_btn) {
            comms_play_vag(15);
            g_nState = QWERTY_STATE_SLIDING_OFF;
            *controller1.OFFcancel_btn = 0;
        }

        if (*controller1.ONdelete_btn) {
            QwertyClick((struct _BUTTON_ *) 0x1);
        }
        if (*controller1.OFFdelete_btn) {
            QwertyClickOff((BUTTON *) 0x1);
        }
        if (controller1.OFFSelect) {
            comms_play_vag(12);
            QwertyClick(g_QwertyButton[0].pButton);

            controller1.OFFSelect = 0;
            QwertyClickOff(g_QwertyButton[0].pButton);
        }

        if (controller1.OFFStart) {
            comms_play_vag(12);
            QwertyClick(g_QwertyButton[1].pButton);

            controller1.OFFStart = 0;
            QwertyClickOff(g_QwertyButton[1].pButton);
        }

        if (*controller1.OFFaccept_btn) {
            comms_play_vag(15);
            QwertyClick(g_QwertyButton[4].pButton);

            *controller1.OFFaccept_btn = 0;
            QwertyClickOff(g_QwertyButton[4].pButton);
        }
    }
    if (g_nState == QWERTY_STATE_SLIDING_ON || g_nState == QWERTY_STATE_SLIDING_OFF) {
        float fTheta;
        float fSin;

        fTheta = g_nCount * 0.02f * 3.1415927f;
        fSin = sinf(fTheta);

        g_fCurOffset[17][0] = (1.0f - fSin) * -360.0f;
        nOffX = (int) g_fCurOffset[17][0];

        if (g_nState == QWERTY_STATE_SLIDING_ON) {
            if (++g_nCount >= 25) {
                g_nState = QWERTY_STATE_ON;
            }
        } else if (QWERTY_STATE_SLIDING_OFF) {    // BUG: always true. g_nState isn't compared
            if (g_nCount-- == 0) {
                CloseQwerty();
                g_nState = QWERTY_STATE_OFF;
                return;
            }
        } else {
            ASSERT(0);
        }
        *controller1.ONcancel_btn = 0;
    } else {
        nOffX = 0;
    }

    bPutCursorToEnd = 0;
    if (controller1.ONLeft) {
        if (g_nCurChar > 0) {
            g_nCurChar--;
        } else if (g_nCurLine > 0) {
            g_nCurLine--;
            bPutCursorToEnd = 1;
        }
    } else if (controller1.ONRight) {
        g_nCurChar++;
        if (g_EnteredString[g_nCurLine][g_nCurChar] == 0) {
            if (g_nCurChar == 0 || g_EnteredString[g_nCurLine][g_nCurChar - 1] == 0) {
                if (qwerty_max_lines - 1 > g_nCurLine) {
                    g_nCurLine++;
                    g_nCurChar = 0;
                } else {
                    g_nCurChar--;
                }
            }
        }
    } else if (controller1.ONUp) {
        if (g_nCurLine > 0) {
            g_nCurLine--;
            bPutCursorToEnd = 1;
        }
    } else if (controller1.ONDown) {
        if (qwerty_max_lines - 1 > g_nCurLine) {
            g_nCurLine++;
            bPutCursorToEnd = 1;
        }
    }
    if (bPutCursorToEnd) {
        g_nCurChar = 0;
        while (g_EnteredString[g_nCurLine][g_nCurChar]) {
            g_nCurChar++;
        }
    }

    if (g_nQwertyRepeat && g_pLastButton && g_nState == QWERTY_STATE_ON) {
        if (g_pLastButton != g_QwertyButton[0].pButton && g_pLastButton != g_QwertyButton[1].pButton
                && g_pLastButton != g_QwertyButton[3].pButton && g_pLastButton != g_QwertyButton[4].pButton) {
            QwertyClick(g_pLastButton);
        }
    }

    for (i = 0, nCurY = 211; i < 4; i++) {
        nCurX = nOffX + 224;
        for (j = 0; j < 11; j++) {
            unsigned char *pMap;
            unsigned char nChar;

            pMap = g_nCharMap[g_bSpecials][i];

            nChar = g_bShifted && g_bSpecials == 0 ? tolower(pMap[j]) : pMap[j];

            if (g_nState != QWERTY_STATE_ON) {
                BF_IconEditXYZ(g_nIcons[i][j], nCurX, nCurY, 2100, 0);
            }
            g_pButtons[i][j]->data_store = (void *) nChar;

            if (g_nState == QWERTY_STATE_ON) {
                Process_Button(g_pButtons[i][j]);
            }
            Str[0] = nChar;

            if (nChar == '(' || nChar == ')' || nChar == '/') {
                nCurY++;
            }
            BF_FntPrintCentre(Str, nCurX, nCurX + 26, nCurY - 2, 2105, 0x80FFFFFF, FONT_SIZE_NORM);

            if (nChar == '(' || nChar == ')' || nChar == '/') {
                nCurY--;
            }
            nCurX += 26;
        }

        nCurY += 17;
    }

    for (i = 0; i < 38; i++) {
        if (g_nState != QWERTY_STATE_ON) {
            BF_IconEditXYZ(g_QwertyIcons[i].nIconId, g_QwertyIcons[i].nXPos + nOffX, g_QwertyIcons[i].nYPos, 2100, 0);
        }
    }

    for (i = 0; i < 5; i++) {
        if (g_QwertyButton[i].pText) {
            BF_FntPrintCentre(g_QwertyButton[i].pText, g_QwertyButton[i].nXPos + nOffX,
                    g_QwertyButton[i].nXPos + nOffX + g_QwertyButton[i].nXSize, g_QwertyButton[i].nYPos + 1, 2105,
                    0x80FFFFFF, FONT_SIZE_SMALLER);
        }

        if (g_QwertyButton[i].nIdx >= 0) {
            int nOffX2;

            nOffX2 = nOffX + (i == 4 ? 12 : 8);

            if (g_nState != QWERTY_STATE_ON) {
                BF_IconEditXYZ(g_QwertyButton[i].nIdx, g_QwertyButton[i].nXPos + nOffX2,
                        g_QwertyButton[i].nYPos + 3, 2105, 0);
            }
        }

        if (g_nState == QWERTY_STATE_ON) {
            Process_Button(g_QwertyButton[i].pButton);
        }
    }

    for (i = 0; i < qwerty_max_lines; i++) {
        if (i == g_nCurLine && (frame_cnt & 0x20)) {
            int nOffset;

            if (g_EnteredString[i][0]) {
                char Buffer[27];

                memcpy(Buffer, g_EnteredString[i], g_nCurChar);
                Buffer[g_nCurChar] = '\0';

                nOffset = BF_FntWidth(Buffer, FONT_SIZE_NORM, 2);
            } else {
                nOffset = 0;
            }
            BF_FntPrintWide("|", nOffX + 232 + nOffset - 2, i * 18 + 162, 2106, 0x80FFFFFF, FONT_SIZE_LARGER);
        }

        if (g_EnteredString[i][0]) {
            BF_FntPrintWide(g_EnteredString[i], nOffX + 232, i * 18 + 168, 2105, 0x80FFFFFF, FONT_SIZE_NORM);
        }
    }

    BuildConfirmSprite();
    render_sprite_list(g_pConfirm);
}

/*
================
CloseQwerty
================
*/
static void CloseQwerty(void)
{
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 11; j++) {
            BF_IconUnPrint(&g_nIcons[i][j]);
            Destroy_Button(g_pButtons[i][j]);
            g_pButtons[i][j] = NULL;
        }
    }

    for (i = 0; i < 38; i++) {
        BF_IconUnPrint(&g_QwertyIcons[i].nIconId);
    }
    for (i = 0; i < 5; i++) {
        BF_IconUnPrint(&g_QwertyButton[i].nIdx);
        Destroy_Button(g_QwertyButton[i].pButton);
        g_QwertyButton[i].pButton = NULL;
    }

    free_sprite_list(g_pConfirm);
    g_pConfirm = NULL;
}
