#ifndef	__DirectDraw_Calls_H__
#define	__DirectDraw_Calls_H__

//
// The original wraps all DirectDraw functions here. In this port the same
// operations work on plain memory, SDL only shows the finished picture
// (see RefreshScreen() in video.c).
//

#include "Types.h"

typedef struct
{
	UINT16	usWidth;
	UINT16	usHeight;
	UINT8		ubBitDepth;				// 8 or 16
	UINT32	uiPitch;					// Bytes per line
	UINT8		*pData;
	BOOLEAN	fColorKey;				// TRUE if a transparent color is set
	UINT16	usColorKey;

} DDSURFACE;

// Flags for DDBltFastSurface() and DDBltSurface()
#define DDBLT_NOCOLORKEY		0x00
#define DDBLT_SRCCOLORKEY		0x01

// The contents of new surfaces are cleared
DDSURFACE *DDCreateSurface( UINT16 usWidth, UINT16 usHeight, UINT8 ubBitDepth );
void DDReleaseSurface( DDSURFACE **ppSurface );

PTR DDLockSurface( DDSURFACE *pSurface, UINT32 *puiPitch );
void DDUnlockSurface( DDSURFACE *pSurface );

void DDSetSurfaceColorKey( DDSURFACE *pSurface, UINT16 usColorKey );

// Copies pSrcRect to the given position. Source and destination may overlap.
// Like DirectDraw, nothing is copied and FALSE is returned if a rectangle
// is not completely inside of its surface.
BOOLEAN DDBltFastSurface( DDSURFACE *pDestSurface, INT32 iX, INT32 iY, DDSURFACE *pSrcSurface, const RECT *pSrcRect, UINT32 uiFlags );

// Same, but stretches the source if the rectangles differ in size.
// NULL means the whole surface.
BOOLEAN DDBltSurface( DDSURFACE *pDestSurface, const RECT *pDestRect, DDSURFACE *pSrcSurface, const RECT *pSrcRect, UINT32 uiFlags );

BOOLEAN DDFillSurface( DDSURFACE *pSurface, const RECT *pRect, UINT16 usColor );

#endif	// __DirectDraw_Calls_H__
