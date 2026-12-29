#ifndef __QUANTIZE_H_
#define __QUANTIZE_H_

#include "Types.h"

typedef struct _NODE {
    BOOLEAN bIsLeaf;               // TRUE if node has no children
    UINT32 nPixelCount;           // Number of pixels represented by this leaf
    UINT32 nRedSum;               // Sum of red components
    UINT32 nGreenSum;             // Sum of green components
    UINT32 nBlueSum;              // Sum of blue components
    struct _NODE* pChild[8];    // Pointers to child nodes
    struct _NODE* pNext;        // Pointer to next reducible node
} NODE;

// The palette entry has the same byte order as the pixels of the image that is quantized
typedef struct
{
    UINT8 rgbBlue;
    UINT8 rgbGreen;
    UINT8 rgbRed;
    UINT8 rgbReserved;
} QuantizerColor;

// This was the C++ class CQuantizer
typedef struct
{
    NODE* m_pTree;
    UINT32 m_nLeafCount;
    NODE* m_pReducibleNodes[9];
    UINT32 m_nMaxColors;
    UINT32 m_nColorBits;
} QUANTIZER;

void QuantizerInit (QUANTIZER* pQuantizer, UINT32 nMaxColors, UINT32 nColorBits);
void QuantizerFree (QUANTIZER* pQuantizer);
BOOLEAN QuantizerProcessImage (QUANTIZER* pQuantizer, UINT8 *pData, INT32 iWidth, INT32 iHeight );
UINT32 QuantizerGetColorCount (QUANTIZER* pQuantizer);
void QuantizerGetColorTable (QUANTIZER* pQuantizer, QuantizerColor* prgb);

#endif
