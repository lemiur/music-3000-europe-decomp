// listbox.c -- lists of text that scroll, and their boxes on the screen The bits of nOptions: 1 has its own list, 2
// runs across, 8 starts again after the end, 0x10 is clipped, 0x40 centred, 0x80 has a second size for all but the item
// in the middle, 0x100 hides the file extensions, 0x200 scrolls until the ends are in the middle, 0x400 uses wide
// letters for short texts, 0x800 greys out library items that don't fit in memory, 0x1000 marks the item that is in
// use.

#include "common.h"

int LB_print_count = 0;
char LB_print_t[64][64];
int LB_print_x[64];
int LB_print_y[64];
int LB_print_i[64];
char actualPrintMe[128];

/*
================
TL_Create

A list of text that grows in steps of nGranularity
================
*/
textlist_t *TL_Create(int nGranularity)
{
    textlist_t *pCur = memalign(64, sizeof(textlist_t));

    memset(pCur, 0, sizeof(*pCur));

    pCur->nAlloc = pCur->nStep = nGranularity;
    pCur->pAllText = memalign(64, nGranularity * sizeof(onetext_t));
    memset(pCur->pAllText, 0, nGranularity * sizeof(onetext_t));

    return pCur;
}

/*
================
TL_Destroy
================
*/
void TL_Destroy(textlist_t **ppBase)
{
    free((*ppBase)->pAllText);
    free(*ppBase);
    *ppBase = NULL;
}

/*
================
TL_Reset
================
*/
void TL_Reset(textlist_t *pBase)
{
    memset(pBase->pAllText, 0, pBase->nAlloc * sizeof(onetext_t));
    pBase->nSize = 0;
}

/*
================
TL_Add
================
*/
void TL_Add(textlist_t *pBase, char *pStr)
{
    char *pText;

    if (pBase->nSize == pBase->nAlloc) {
        onetext_t *pNew;

        pBase->nAlloc += pBase->nStep;

        pNew = memalign(64, pBase->nAlloc * sizeof(onetext_t));
        memset(pNew, 0, pBase->nAlloc * sizeof(onetext_t));
        memcpy(pNew, pBase->pAllText, pBase->nSize * sizeof(onetext_t));
        free(pBase->pAllText);
        pBase->pAllText = pNew;
    }

    pText = pBase->pAllText[pBase->nSize].Text;
    pBase->pAllText[pBase->nSize].nIdx = pBase->nSize;

    pBase->nSize++;

    strncpy(pText, pStr, 32);
    pText[31] = '\0';
}

/*
================
TL_Get
================
*/
onetext_t *TL_Get(textlist_t *pBase, int nNum)
{
    if (nNum < pBase->nSize && nNum >= 0) {
        return &pBase->pAllText[nNum];
    } else {
        return NULL;
    }
}

/*
================
TL_Size
================
*/
int TL_Size(textlist_t *pBase)
{
    return pBase->nSize;
}

/*
================
LB_TextBounds
================
*/
static void LB_TextBounds(listbox_t *pList, int *pLeft, int *pTop, int *pRight, int *pBottom)
{
    if (pLeft) {
        *pLeft = pList->nBaseX - (pList->nSize >> 1);
    }
    if (pTop) {
        *pTop = pList->nBaseY;
    }
    if (pRight) {
        *pRight = pList->nBaseX + pList->nWidth + (pList->nSize >> 1);
    }
    if (pBottom) {
        *pBottom = pList->nBaseY + pList->nSize + (pList->nSize >> 1);
    }
}

/*
================
LB_Create

A box with nDispNum lines, for a list or with one of its own
================
*/
listbox_t *LB_Create(textlist_t *pText, int nXPos, int nYPos, eFontSizes nSize, int nDispNum, int nYSpace, int nWidth,
        unsigned int nZVal)
{
    listbox_t *pList = memalign(64, sizeof(listbox_t));

    memset(pList, 0, sizeof(*pList));

    if (!pText) {
        pList->nOptions |= 1;
        pList->pText = TL_Create(32);
    } else {
        pList->pText = pText;
    }
    pList->nBaseX = nXPos;
    pList->nBaseY = nYPos;
    pList->nSize = nSize;
    pList->nDispNum = nDispNum;
    pList->nYSpace = nYSpace;
    pList->nWidth = nWidth;
    pList->nZVal = nZVal;
    pList->pText->pParent = pList;
    pList->nAlpha = 128;
    pList->nColour = 0xFFFFFF;
    pList->nColour2 = 255;

    return pList;
}

/*
================
LB_Destroy
================
*/
void LB_Destroy(listbox_t **ppList)
{
    if ((*ppList)->nOptions & 1) {
        TL_Destroy(&(*ppList)->pText);
    }
    free(*ppList);
    *ppList = NULL;
}

/*
================
LB_AddText
================
*/
void LB_AddText(listbox_t *pList, char *pStr)
{
    TL_Add(pList->pText, pStr);
}

/*
================
LB_AddTextList
================
*/
void LB_AddTextList(listbox_t *pList, textlist_t *pText)
{
    if ((pList->nOptions & 1) && pList->pText) {
        scePrintf("Error - memory leaked @ %s, %d", "listbox.c", 190);
    }
    pList->pText = pText;
    pList->nOptions &= ~1;
    pList->pText->pParent = pList;
    pList->nDispBase = 0;
}

/*
================
LB_EditOffset

Moves a line of the box sideways, so that the box can be curved
================
*/
void LB_EditOffset(listbox_t *pList, int nDispLine, signed char nOffset)
{
    if (nDispLine < 0 || nDispLine >= pList->nDispNum) {
        scePrintf("Array overrun @ %s, %d\n", "listbox.c", 205);
    } else {
        pList->DispOffs[nDispLine] = nOffset;
    }
}

/*
================
LB_GetDispOffset

The sideways offset of a line while the box scrolls: between those of two lines
================
*/
static int LB_GetDispOffset(listbox_t *pList, int nWhich, float fTween)
{
    int nDispOffs;
    int Offs[3];

    if (nWhich <= 0) {
        Offs[0] = pList->DispOffs[0] * 3 - pList->DispOffs[1] * 2;
    } else {
        Offs[0] = pList->DispOffs[nWhich - 1];
    }
    if (pList->nDispNum - 1 <= nWhich) {
        Offs[2] = pList->DispOffs[pList->nDispNum - 1] * 3 - pList->DispOffs[pList->nDispNum - 2] * 2;
    } else {
        Offs[2] = pList->DispOffs[nWhich + 1];
    }
    if (nWhich < 0) {
        Offs[1] = Offs[0];
    } else if (nWhich > pList->nDispNum - 1) {
        Offs[1] = Offs[2];
    } else {
        Offs[1] = pList->DispOffs[nWhich];
    }

    if (fTween < 0.0f) {
        nDispOffs = (int) (Offs[1] * (fTween + 1.0f) + Offs[0] * -fTween);
    } else if (fTween > 0.0f) {
        nDispOffs = (int) (Offs[1] * (1.0f - fTween) + Offs[2] * fTween);
    } else {
        nDispOffs = Offs[1];
    }
    return nDispOffs;
}

/*
================
LB_Print

Draws the box, places the buttons over its lines, and keeps what it printed for the tutorial
================
*/
void LB_Print(listbox_t *pList)
{
    int i;
    int nCurX;
    int nCurY;
    int nDispNum;
    int nCurIdx;
    int nButton;
    int LB_free_mem;
    int enable_button;
    int id;
    onetext_t *pPrintMe;
    onetext_t *pCentral;

    pCentral = LB_GetCentral(pList);

    nCurX = pList->nBaseX;
    nCurY = pList->nBaseY;

    if (pList->nOptions & 0x800) {
        LB_free_mem = NM_get_free_ram_size();
    }

    if (pList->nOptions & 2) {
        nCurX = (int) (nCurX + pList->fScrAmt);
    } else {
        nCurY = (int) (nCurY + pList->fScrAmt);
    }

    if (pList->nOptions & 0x10) {
        int nBounds[4];

        BF_SetCachedPrint();
        LB_TextBounds(pList, nBounds, &nBounds[1], &nBounds[2], &nBounds[3]);
        SetScissor(nBounds[0], nBounds[1], nBounds[2], nBounds[3]);
    }

    if (pList->ppButtons) {
        nButton = 0;
        for (i = 0; i < pList->nDispNum + 2; i++) {
            pList->ppButtons[i]->x = pList->ppButtons[i]->y = -1;
        }
    }

    i = 0;
    nCurIdx = pList->nDispBase;
    nDispNum = pList->nDispNum;

    if (pList->fScrAmt < 0.0f) {
        nDispNum++;
    } else if (pList->fScrAmt > 0.0f) {
        nCurIdx--;
        i--;
        if (pList->nOptions & 2) {
            nCurX = (int) (nCurX - pList->fScrTarg);
        } else {
            nCurY = (int) (nCurY - pList->fScrTarg);
        }
    }
    pPrintMe = TL_Get(pList->pText, nCurIdx);
    LB_print_count = 0;

    for (; (i < nDispNum && pPrintMe) || nCurIdx < 0; i++) {
        eFontSizes nCurSize;
        int nCurX2;
        int nCurY2;
        int nDispOffs;
        int nCurColour;
        int nWidth;

        if (pPrintMe) {
            if (pPrintMe->Text[0] == '\0') {
                break;
            }
        }

        if (pList->fScrAmt != 0.0f) {
            nDispOffs = LB_GetDispOffset(pList, i, pList->fScrAmt / pList->fScrTarg);
        } else {
            nDispOffs = LB_GetDispOffset(pList, i, 0.0f);
        }
        if (pPrintMe) {
            nCurColour = pPrintMe->bSelected ? pList->nColour2 : pList->nColour;
        }
        nCurSize = (pList->nOptions & 0x80) && pPrintMe != pCentral ? pList->nSize2 : pList->nSize;
        nCurColour |= pList->nAlpha << 24;
        nCurX2 = !(pList->nOptions & 2) ? nCurX + nDispOffs : nCurX;
        nCurY2 = pList->nOptions & 2 ? nCurY + nDispOffs : nCurY;

        if (pPrintMe) {
            if (LB_print_count < 64) {
                LB_print_x[LB_print_count] = nCurX2;
                LB_print_y[LB_print_count] = nCurY2;
                LB_print_i[LB_print_count] = nCurIdx;
                strcpy(LB_print_t[LB_print_count], pPrintMe->Text);
                LB_print_count++;
            }

            strcpy(actualPrintMe, pPrintMe->Text);
            if (pList->nOptions & 0x100) {
                char *pExt;

                pExt = strrchr(actualPrintMe, '.');
                if (pExt) {
                    *pExt = '\0';
                }
            }

            enable_button = 1;
            if (pList->nOptions & 0x800) {
                if (pList->nAlpha != 128) {
                    enable_button = 0;
                }
                nCurColour = (pList->nAlpha << 24) | (pPrintMe->bSelected ? pList->nColour2 : pList->nColour);
                if (LIB_VARS[current_library].library_mode == 0) {
                    if ((LIB_VARS[current_library].itemlist.top[nCurIdx].loadsize > 0
                            && LIB_VARS[current_library].itemlist.top[nCurIdx].loadsize > LB_free_mem)
                            || (current_library == 5 && g_EnvParams.fTime1 < 0.5f
                            && (strstr(pPrintMe->Text, "Sine") || strstr(pPrintMe->Text, "sine")))) {
                        nCurColour = (pPrintMe->bSelected ? pList->nColour2 : pList->nColour) | 0x30000000;
                        enable_button = 0;
                    }
                }
            }

            if ((pList->nOptions & 0x1000) && LIB_VARS[current_library].library_mode == 1) {
                if (current_library == 0 && riff_palette) {
                    id = (int) riff_palette->items[nCurIdx].data;
                    if (id == pasting_riff_nr) {
                        nCurColour = (pList->nAlpha << 24) | 0xFFDF28;
                    }
                }
                if (current_library == 3 && Video_riff_palette) {
                    id = (int) Video_riff_palette->items[nCurIdx].data;
                    if (id == video_paste_riff) {
                        nCurColour = (pList->nAlpha << 24) | 0xFFDF28;
                    }
                }
                if (current_library == 1 && instrument_palette) {
                    id = (int) instrument_palette->items[nCurIdx].data;
                    if (id == current_instrument_nr) {
                        nCurColour = (pList->nAlpha << 24) | 0xFFDF28;
                    }
                }
                if (current_library == 2 && sample_palette) {
                    id = (int) sample_palette->items[nCurIdx].data;
                    if (library_previewing) {
                        if (id == library_preview_old_sample_nr) {
                            nCurColour = (pList->nAlpha << 24) | 0xFFDF28;
                        }
                    } else if (id == instrument_ptr[current_instrument_nr]->key_assign.sample_nr) {
                        nCurColour = (pList->nAlpha << 24) | 0xFFDF28;
                    }
                }
                if (current_library == 4 && video_palette) {
                    id = (int) video_palette->items[nCurIdx].data;
                    if (id == vid_riff_ptr[edit_riff]->video_index) {
                        nCurColour = (pList->nAlpha << 24) | 0xFFDF28;
                    }
                }
            }

            if (pList->nOptions & 0x40) {
                nWidth = BF_FntPrintCentre(actualPrintMe, nCurX2, nCurX2 + pList->nWidth, nCurY2, pList->nZVal,
                        nCurColour, nCurSize);
            } else if (pList->nOptions & 0x400) {
                nWidth = BF_FntWidth(actualPrintMe, nCurSize, 2);
                if (nWidth >= 111) {
                    nWidth = BF_FntPrint(actualPrintMe, nCurX2, nCurY2, pList->nZVal, nCurColour, nCurSize);
                } else {
                    nWidth = BF_FntPrintWide(actualPrintMe, nCurX2, nCurY2, pList->nZVal, nCurColour, nCurSize);
                }
            } else {
                nWidth = BF_FntPrint(actualPrintMe, nCurX2, nCurY2, pList->nZVal, nCurColour, nCurSize);
            }
            pPrintMe->nPosX = nCurX2;
            pPrintMe->nPosY = nCurY2;

            if (pList->ppButtons && enable_button) {
                pList->ppButtons[nButton]->x = nCurX2 << 4;
                pList->ppButtons[nButton]->y = (nCurY2 << 4) - (pList->nYSpace << 3);
                pList->ppButtons[nButton]->width = nWidth << 4;
                pList->ppButtons[nButton]->data_store = pPrintMe;
                nButton++;
            }
        }

        if (pList->nOptions & 0x80) {
            nCurSize += ((nCurSize * 10) >> 3) - 10;
        }
        if (pList->nOptions & 2) {
            ASSERT(pPrintMe);
            nCurX += (strlen(pPrintMe->Text) + 1) * pList->nSize;
        } else {
            nCurY += nCurSize + pList->nYSpace;
        }
        nCurIdx++;
        if ((pList->nOptions & 8) && nCurIdx >= TL_Size(pList->pText)) {
            nCurIdx = 0;
        }
        pPrintMe = TL_Get(pList->pText, nCurIdx);
    }

    if (pList->nOptions & 0x10) {
        BF_PrintCached();
        SetScissor(0, 0, 640, 512);
    }
}

/*
================
LB_ScrollPrev
================
*/
void LB_ScrollPrev(listbox_t *pList)
{
    if (pList->nDispBase > 0) {
        pList->nDispBase--;
    } else if (pList->nOptions & 8) {
        pList->nDispBase = TL_Size(pList->pText) - 1;
    }
}

/*
================
LB_ScrollNext
================
*/
void LB_ScrollNext(listbox_t *pList)
{
    int nSize = TL_Size(pList->pText);

    if (nSize > pList->nDispBase + pList->nDispNum) {
        pList->nDispBase++;
    } else if (pList->nOptions & 8) {
        pList->nDispBase++;
        if (pList->nDispBase >= nSize) {
            pList->nDispBase = 0;
        }
    }
}

/*
================
LB_SmoothScrollPrev

Starts scrolling by one line. fAmt is the part of a line for each frame
================
*/
void LB_SmoothScrollPrev(listbox_t *pList, float fAmt)
{
    if (pList->fScrOffs == 0.0f) {
        int nBase;

        nBase = pList->nOptions & 0x200 ? -(pList->nDispNum / 2) + 1 : 0;

        if (pList->nDispBase > nBase || (pList->nOptions & 8)) {
            if (pList->nOptions & 2) {
                onetext_t *pText;

                ASSERT(0);
                pText = TL_Get(pList->pText, (pList->nDispBase ? pList->nDispBase : TL_Size(pList->pText)) - 1);
                pList->fScrTarg = (strlen(pText->Text) + 1) * pList->nSize;
            } else {
                pList->fScrTarg = pList->nSize + pList->nYSpace;
            }
            pList->fScrOffs = fAmt * pList->fScrTarg;
        }
    }
}

/*
================
LB_SmoothScrollNext
================
*/
void LB_SmoothScrollNext(listbox_t *pList, float fAmt)
{
    if (pList->fScrOffs == 0.0f) {
        int nSize;

        nSize = TL_Size(pList->pText) + (pList->nOptions & 0x200 ? pList->nDispNum / 2 - 1 : 0);

        if (nSize > pList->nDispBase + pList->nDispNum || (pList->nOptions & 8)) {
            if (pList->nOptions & 2) {
                int nNext;
                onetext_t *pText;

                nNext = nSize > pList->nDispBase + 1 ? pList->nDispBase + 1 : 0;

                ASSERT(0);
                pText = TL_Get(pList->pText, nNext);
                pList->fScrTarg = (strlen(pText->Text) + 1) * pList->nSize;
            } else {
                pList->fScrTarg = pList->nSize + pList->nYSpace;
            }
            pList->fScrOffs = -fAmt * pList->fScrTarg;
        }
    }
}

/*
================
LB_SmoothScrollProc
================
*/
void LB_SmoothScrollProc(listbox_t *pList, int bStillScrolling)
{
    if (pList->fScrOffs != 0.0f) {
        pList->fScrAmt += pList->fScrOffs;

        if ((int) fabsf(pList->fScrAmt) > pList->fScrTarg) {
            int nSize;

            nSize = TL_Size(pList->pText);

            if (pList->fScrOffs < 0.0f) {
                if (nSize <= ++pList->nDispBase) {
                    pList->nDispBase = 0;
                }
            } else if (pList->fScrOffs > 0.0f) {
                int nBase;

                nBase = pList->nOptions & 0x200 ? -(pList->nDispNum / 2) + 1 : 0;

                if (nBase > --pList->nDispBase) {
                    pList->nDispBase = nSize + nBase;
                }
            } else {
                scePrintf("Shouldnt be here, %s, %d\n", "listbox.c", 579);
            }
            if (bStillScrolling) {
                pList->fScrAmt += pList->fScrAmt > 0.0f ? -pList->fScrTarg : pList->fScrTarg;
            } else {
                pList->fScrAmt = 0.0f;
            }
            pList->fScrOffs = 0.0f;
        }
    }
}

/*
================
LB_GetCentral
================
*/
onetext_t *LB_GetCentral(listbox_t *pList)
{
    int nNum = pList->nDispBase + (pList->nDispNum >> 1);

    if ((pList->nOptions & 8) && pList->pText->nSize) {
        nNum %= pList->pText->nSize;
    }
    return TL_Get(pList->pText, nNum);
}

/*
================
LB_ButtonInit
================
*/
void LB_ButtonInit(listbox_t *pList, pButtonFunc OnClick, pButtonFunc OnRelease, pButtonFunc OnOver, pButtonFunc OnOff,
        pButtonFunc OnAccept, int tool_tip)
{
    int i;

    pList->ppButtons = memalign(64, (pList->nDispNum + 2) * 4);

    for (i = 0; i < pList->nDispNum + 2; i++) {
        pList->ppButtons[i] = Create_Button(-1, 0, pList->nWidth, pList->nSize + pList->nYSpace, OnClick, OnRelease,
                OnOver, OnOff, 0, OnAccept, tool_tip);
    }
}

/*
================
LB_ButtonProc

Handles the buttons. They are as wide as the box for this, and don't attract the pointer while the list is being
scrolled
================
*/
void LB_ButtonProc(listbox_t *pList)
{
    int i;

    if (pList->ppButtons) {
        for (i = 0; i < pList->nDispNum + 2; i++) {
            if (controller1.Up || controller1.Down) {
                pList->ppButtons[i]->is_gravity = 0;
            } else if (pList->fScrOffs == 0.0f && pList->ppButtons[i]->x >= 0) {
                pList->ppButtons[i]->is_gravity = 1;
            } else {
                pList->ppButtons[i]->is_gravity = 0;
            }
            if (pList->ppButtons[i]->x >= 0) {
                int nTextSize = pList->ppButtons[i]->width;

                pList->ppButtons[i]->width = pList->nWidth << 4;
                Process_Button(pList->ppButtons[i]);
                pList->ppButtons[i]->width = nTextSize;
            }
        }
    }
}

/*
================
LB_ButtonGravity
================
*/
void LB_ButtonGravity(listbox_t *pList)
{
    if (pList->ppButtons && pList->fScrOffs == 0.0f) {
        int i;

        for (i = 0; i < pList->nDispNum + 2; i++) {
            if (pList->ppButtons[i]->x >= 0) {
                check_gravity_point_manual(pList->ppButtons[i]->x, pList->ppButtons[i]->y, pList->ppButtons[i]->width,
                        pList->ppButtons[i]->height);
            }
        }
    }
}

/*
================
LB_ProcAll
================
*/
void LB_ProcAll(listbox_t *pList)
{
    LB_ButtonProc(pList);
    LB_ButtonGravity(pList);
    LB_SmoothScrollProc(pList, 1);
    LB_Print(pList);
}
