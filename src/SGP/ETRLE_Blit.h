#ifndef __ETRLE_BLIT_H
#define __ETRLE_BLIT_H

// Shared inner part of all blitters for ETRLE compressed images. It replaces the inline assembler of the
// original blitters. For internal use by the blitters only (VObject_Blitters.c, RenderWorld.c).
//
// ETRLE data is a list of runs for every line of an image. The first byte of a run is its length in pixels.
// If bit 7 is set, the run is transparent and has no more data, otherwise the palette index of every pixel
// follows. A 0 byte ends the line.
//
// A blitter fills a ETRLEBlit, normally with SetupETRLEBlit() or SetupETRLEBlitClip(), and calls
// BlitETRLE() with a function that draws one pixel. The pixel function has to be a constant, so that the
// compiler can build one loop without any function calls for each blitter.

#include "Types.h"
#include "VObject.h"

#if defined( __GNUC__ )
	#define BLIT_INLINE static inline __attribute__(( always_inline ))
#else
	#define BLIT_INLINE static inline
#endif

typedef struct
{
	const UINT8		*pSrc;						// current position in the ETRLE data
	UINT16				*pDestLine;				// first visible pixel of the current line
	UINT16				*pZLine;					// the same in the Z-buffer, NULL if the blitter does not use it
	UINT32				uiPitchBYTES;			// of destination and Z-buffer

	INT32					iTopSkip;					// lines that are clipped at the top
	INT32					iLeftSkip;				// pixels that are clipped at the left side
	INT32					iBlitLength;			// visible pixels per line
	INT32					iBlitHeight;			// visible lines
	UINT32				uiLineFlag;				// 1 on every second line, for the pixelate pattern

	// Values for the pixel functions, not every blitter uses all of them
	const UINT16	*p16BPPPalette;
	UINT16				usZValue;
	const UINT16	*pusZLevels;			// Z value of every visible column, for multi-Z objects
	UINT16				usForeground;			// also the color of an outline
	UINT16				usBackground;
	UINT16				usShadow;
	BOOLEAN				fDoOutline;
} ETRLEBlit;

// Draws the pixel in the visible column iColumn of the current line
typedef void (*ETRLE_PIXEL_FUNC)( const ETRLEBlit *pBlit, UINT8 ubPixel, INT32 iColumn );

// Prepare a blit without clipping, returns FALSE if the position is not valid
BOOLEAN SetupETRLEBlit( ETRLEBlit *pBlit, UINT16 *pBuffer, UINT32 uiDestPitchBYTES, UINT16 *pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex );
// Prepare a blit with clipping (ClippingRect if clipregion is NULL), returns FALSE if nothing is visible
BOOLEAN SetupETRLEBlitClip( ETRLEBlit *pBlit, UINT16 *pBuffer, UINT32 uiDestPitchBYTES, UINT16 *pZBuffer, UINT16 usZValue, HVOBJECT hSrcVObject, INT32 iX, INT32 iY, UINT16 usIndex, SGPRect *clipregion );


// Skips the rest of a line, returns the start of the next one
BLIT_INLINE const UINT8 *SkipETRLELine( const UINT8 *pSrc )
{
	UINT8 ubRun;

	while( ( ubRun = *pSrc++ ) != 0 )
	{
		if ( !( ubRun & 0x80 ) )
		{
			pSrc += ubRun;
		}
	}

	return( pSrc );
}


// Blits all visible lines. Transparent pixels are left out. With fTransparentToo they are drawn like pixels with
// palette index 0.
BLIT_INLINE void BlitETRLEEx( const ETRLEBlit *pSetup, ETRLE_PIXEL_FUNC pDrawPixel, BOOLEAN fTransparentToo )
{
	ETRLEBlit			Blit = *pSetup;					// a local copy, which the compiler can keep in registers
	const UINT8		*pSrc = Blit.pSrc;
	const INT32		iLineEnd = Blit.iLeftSkip + Blit.iBlitLength;
	INT32					iLine;

	// Skip the number of lines clipped at the top
	for( iLine = 0; iLine < Blit.iTopSkip; iLine++ )
	{
		pSrc = SkipETRLELine( pSrc );
	}

	for( iLine = 0; iLine < Blit.iBlitHeight; iLine++ )
	{
		INT32		iPos = 0;							// position in the unclipped line
		UINT8		ubRun;

		while( iPos < iLineEnd && ( ubRun = *pSrc++ ) != 0 )
		{
			const BOOLEAN fTransparent = ( ubRun & 0x80 ) != 0;
			const INT32		iRunEnd = iPos + ( ubRun & 0x7f );

			if ( !fTransparent || fTransparentToo )
			{
				// clip the run
				const INT32 iFirst = __max( iPos, Blit.iLeftSkip );
				const INT32 iEnd = __min( iRunEnd, iLineEnd );
				INT32				iCurrent;

				for( iCurrent = iFirst; iCurrent < iEnd; iCurrent++ )
				{
					pDrawPixel( &Blit, (UINT8)( fTransparent ? 0 : pSrc[ iCurrent - iPos ] ), iCurrent - Blit.iLeftSkip );
				}
			}

			if ( !fTransparent )
			{
				pSrc += ubRun;
			}
			iPos = iRunEnd;
		}

		// skip along until we hit and end-of-line marker
		if ( iPos >= iLineEnd )
		{
			pSrc = SkipETRLELine( pSrc );
		}

		if ( iLine + 1 < Blit.iBlitHeight )
		{
			Blit.pDestLine = (UINT16 *)( (UINT8 *)Blit.pDestLine + Blit.uiPitchBYTES );
			if ( Blit.pZLine != NULL )
			{
				Blit.pZLine = (UINT16 *)( (UINT8 *)Blit.pZLine + Blit.uiPitchBYTES );
			}
			Blit.uiLineFlag ^= 1;
		}
	}
}

BLIT_INLINE void BlitETRLE( const ETRLEBlit *pSetup, ETRLE_PIXEL_FUNC pDrawPixel )
{
	BlitETRLEEx( pSetup, pDrawPixel, FALSE );
}


// The pixelate pattern is a checkerboard, the function tells if this pixel is a part of it
BLIT_INLINE BOOLEAN PixelIsInPattern( const ETRLEBlit *pBlit, INT32 iColumn )
{
	return( ( ( (uintptr_t)&pBlit->pDestLine[ iColumn ] >> 1 ) & 1 ) == pBlit->uiLineFlag );
}

#endif
