// jml_load.c -- loads a file of the model library JML. It holds offsets from its start, which become pointers here

#include "common.h"

/*
================
JML_LoadFile

Loads a file from the disc. *pFile is NULL when it can't be opened
================
*/
void JML_LoadFile(jmlfile_t **pFile, char *pFilename)
{
    int nFile;
    int nSize;
    char *pCurrIndex;

    nFile = sceOpen(pFilename, 1);

    if (nFile < 0) {
        scePrintf("Unable to open '%s'\n", pFilename);
        *pFile = NULL;
    } else {
        nSize = sceLseek(nFile, 0, 2);
        sceLseek(nFile, 0, 0);

        pCurrIndex = LMalloc(nSize);

        sceRead(nFile, pCurrIndex, nSize);
        sceClose(nFile);

        *pFile = (jmlfile_t *) pCurrIndex;

        JML_FixupLoadFile(*pFile, -(unsigned int) pCurrIndex);
    }
}

/*
================
JML_FixupLoadFile

Turns the offsets into pointers. nStart is taken off each, so it is the negative address of the file
================
*/
void JML_FixupLoadFile(jmlfile_t *pCurr, unsigned int nStart)
{
    if (pCurr->pTexList) {
        JML_ReduceByOffset((unsigned int *) &pCurr->pTexList, nStart);
        JML_FixupLoadTexList(pCurr->pTexList, nStart);
    }

    if (pCurr->pObject) {
        JML_ReduceByOffset((unsigned int *) &pCurr->pObject, nStart);
        JML_FixupLoadObject(pCurr->pObject, nStart);
    }

    if (pCurr->pMotion) {
        JML_ReduceByOffset((unsigned int *) &pCurr->pMotion, nStart);
        JML_FixupLoadMotion(pCurr->pMotion, nStart);
    }

    if (pCurr->pMotion2) {
        JML_ReduceByOffset((unsigned int *) &pCurr->pMotion2, nStart);
        JML_FixupLoadMotion2(pCurr->pMotion2, nStart);
    }
}

/*
================
JML_FixupLoadTexList
================
*/
void JML_FixupLoadTexList(texlist_t *pTexList, unsigned int nStart)
{
    int i;
    int nNumTex = pTexList->nTextures;

    JML_ReduceByOffset((unsigned int *) &pTexList->ppTextures, nStart);
    for (i = 0; i < nNumTex; i++) {
        JML_ReduceByOffset((unsigned int *) &pTexList->ppTextures[i], nStart);
    }
}

/*
================
JML_FixupLoadObject
================
*/
void JML_FixupLoadObject(object_t *pCurr, unsigned int nStart)
{
    int i;

    if (pCurr->pModel) {
        strip_t *pStrip;

        JML_ReduceByOffset((unsigned int *) &pCurr->pModel, nStart);
        JML_ReduceByOffset((unsigned int *) &pCurr->pModel->pStrips, nStart);
        JML_ReduceByOffset((unsigned int *) &pCurr->pModel->pColours, nStart);
        JML_ReduceByOffset((unsigned int *) &pCurr->pModel->pSVerts, nStart);
        JML_ReduceByOffset((unsigned int *) &pCurr->pModel->pVerts, nStart);
        JML_ReduceByOffset((unsigned int *) &pCurr->pModel->pNorms, nStart);

        pStrip = pCurr->pModel->pStrips;
        for (i = pCurr->pModel->nStrips; i > 0; i--, pStrip++) {
            JML_ReduceByOffset((unsigned int *) &pStrip->pVerts, nStart);
            JML_ReduceByOffset((unsigned int *) &pStrip->pUV, nStart);
        }
    }

    if (pCurr) {
        JML_ReduceByOffset((unsigned int *) pCurr, nStart);
    }
}

/*
================
JML_FixupLoadMotion
================
*/
void JML_FixupLoadMotion(motion_t *pCurr, unsigned int nStart)
{
    if (pCurr) {
        int i;

        JML_ReduceByOffset((unsigned int *) pCurr, nStart);

        for (i = 0; i < pCurr->nDataFrames; i++) {
            JML_ReduceByOffset((unsigned int *) &pCurr->ppData[i], nStart);
        }
    }
}

/*
================
JML_FixupLoadMotion2
================
*/
void JML_FixupLoadMotion2(eanim_t *pCurr, unsigned int nStart)
{
    if (pCurr) {
        JML_ReduceByOffset((unsigned int *) &pCurr->pEAnim, nStart);
    }
}
