#include "Types.h"
#include "Quantize.h"
#include "HImage.h"
#include "MemMan.h"
#include <string.h>

static void AddColor (NODE** ppNode, UINT8 r, UINT8 g, UINT8 b, UINT32 nColorBits,
    UINT32 nLevel, UINT32* pLeafCount, NODE** pReducibleNodes);
static NODE* CreateNode (UINT32 nLevel, UINT32 nColorBits, UINT32* pLeafCount,
    NODE** pReducibleNodes);
static void ReduceTree (UINT32 nColorBits, UINT32* pLeafCount,
    NODE** pReducibleNodes);
static void DeleteTree (NODE** ppNode);
static void GetPaletteColors (NODE* pTree, QuantizerColor* prgb, UINT32* pIndex);

void QuantizerInit (QUANTIZER* pQuantizer, UINT32 nMaxColors, UINT32 nColorBits)
{
    INT32 i;

    pQuantizer->m_pTree = NULL;
    pQuantizer->m_nLeafCount = 0;
    for (i=0; i<=(INT32) nColorBits; i++)
        pQuantizer->m_pReducibleNodes[i] = NULL;
    pQuantizer->m_nMaxColors = nMaxColors;
    pQuantizer->m_nColorBits = nColorBits;
}

void QuantizerFree (QUANTIZER* pQuantizer)
{
    if (pQuantizer->m_pTree != NULL)
        DeleteTree (&pQuantizer->m_pTree);
}

BOOLEAN QuantizerProcessImage (QUANTIZER* pQuantizer, UINT8 *pData, INT32 iWidth, INT32 iHeight )
{
    UINT8* pbBits;
    UINT8 r, g, b;
    INT32 i, j;


    pbBits = pData;
    for (i=0; i<iHeight; i++) {
        for (j=0; j<iWidth; j++) {
            b = *pbBits++;
            g = *pbBits++;
            r = *pbBits++;
            AddColor (&pQuantizer->m_pTree, r, g, b, pQuantizer->m_nColorBits, 0, &pQuantizer->m_nLeafCount,
                pQuantizer->m_pReducibleNodes);
            while (pQuantizer->m_nLeafCount > pQuantizer->m_nMaxColors)
                ReduceTree (pQuantizer->m_nColorBits, &pQuantizer->m_nLeafCount, pQuantizer->m_pReducibleNodes);
        }
				//Padding
        //pbBits ++;
    }
    return TRUE;
}

static void AddColor (NODE** ppNode, UINT8 r, UINT8 g, UINT8 b,
    UINT32 nColorBits, UINT32 nLevel, UINT32* pLeafCount, NODE** pReducibleNodes)
{
    static UINT8 mask[8] = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };

    //
    // If the node doesn't exist, create it.
    //
    if (*ppNode == NULL)
        *ppNode = CreateNode (nLevel, nColorBits, pLeafCount,
            pReducibleNodes);

    //
    // Update color information if it's a leaf node.
    //
    if ((*ppNode)->bIsLeaf) {
        (*ppNode)->nPixelCount++;
        (*ppNode)->nRedSum += r;
        (*ppNode)->nGreenSum += g;
        (*ppNode)->nBlueSum += b;
    }

    //
    // Recurse a level deeper if the node is not a leaf.
    //
    else {
        INT32 shift = 7 - nLevel;
        INT32 nIndex = (((r & mask[nLevel]) >> shift) << 2) |
            (((g & mask[nLevel]) >> shift) << 1) |
            ((b & mask[nLevel]) >> shift);
        AddColor (&((*ppNode)->pChild[nIndex]), r, g, b, nColorBits,
            nLevel + 1, pLeafCount, pReducibleNodes);
    }
}

static NODE* CreateNode (UINT32 nLevel, UINT32 nColorBits, UINT32* pLeafCount,
    NODE** pReducibleNodes)
{
    NODE* pNode;

    if ((pNode = (NODE*) MemAlloc (sizeof (NODE))) == NULL)
        return NULL;
    memset (pNode, 0, sizeof (NODE));

    pNode->bIsLeaf = (nLevel == nColorBits) ? TRUE : FALSE;
    if (pNode->bIsLeaf)
        (*pLeafCount)++;
    else {
        pNode->pNext = pReducibleNodes[nLevel];
        pReducibleNodes[nLevel] = pNode;
    }
    return pNode;
}

static void ReduceTree (UINT32 nColorBits, UINT32* pLeafCount,
    NODE** pReducibleNodes)
{
    INT32 i;
    NODE* pNode;
    UINT32 nRedSum = 0;
    UINT32 nGreenSum = 0;
    UINT32 nBlueSum = 0;
    UINT32 nChildren = 0;

    //
    // Find the deepest level containing at least one reducible node.
    //
    for (i=nColorBits - 1; (i>0) && (pReducibleNodes[i] == NULL); i--);

    //
    // Reduce the node most recently added to the list at level i.
    //
    pNode = pReducibleNodes[i];
    pReducibleNodes[i] = pNode->pNext;

    for (i=0; i<8; i++) {
        if (pNode->pChild[i] != NULL) {
            nRedSum += pNode->pChild[i]->nRedSum;
            nGreenSum += pNode->pChild[i]->nGreenSum;
            nBlueSum += pNode->pChild[i]->nBlueSum;
            pNode->nPixelCount += pNode->pChild[i]->nPixelCount;
            MemFree (pNode->pChild[i]);
            pNode->pChild[i] = NULL;
            nChildren++;
        }
    }

    pNode->bIsLeaf = TRUE;
    pNode->nRedSum = nRedSum;
    pNode->nGreenSum = nGreenSum;
    pNode->nBlueSum = nBlueSum;
    *pLeafCount -= (nChildren - 1);
}

static void DeleteTree (NODE** ppNode)
{
    INT32 i;

    for (i=0; i<8; i++) {
        if ((*ppNode)->pChild[i] != NULL)
            DeleteTree (&((*ppNode)->pChild[i]));
    }
    MemFree (*ppNode);
    *ppNode = NULL;
}

static void GetPaletteColors (NODE* pTree, QuantizerColor* prgb, UINT32* pIndex)
{
    if (pTree->bIsLeaf) {
        prgb[*pIndex].rgbRed =
            (UINT8) ((pTree->nRedSum) / (pTree->nPixelCount));
        prgb[*pIndex].rgbGreen =
            (UINT8) ((pTree->nGreenSum) / (pTree->nPixelCount));
        prgb[*pIndex].rgbBlue =
            (UINT8) ((pTree->nBlueSum) / (pTree->nPixelCount));
        prgb[*pIndex].rgbReserved = 0;
        (*pIndex)++;
    }
    else {
        INT32 i;

        for (i=0; i<8; i++) {
            if (pTree->pChild[i] != NULL)
                GetPaletteColors (pTree->pChild[i], prgb, pIndex);
        }
    }
}

UINT32 QuantizerGetColorCount (QUANTIZER* pQuantizer)
{
    return pQuantizer->m_nLeafCount;
}

void QuantizerGetColorTable (QUANTIZER* pQuantizer, QuantizerColor* prgb)
{
    UINT32 nIndex = 0;
    GetPaletteColors (pQuantizer->m_pTree, prgb, &nIndex);
}
