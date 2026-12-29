#include "DirectDraw_Calls.h"
#include "DEBUG.H"
#include "MemMan.h"

#include <string.h>


DDSURFACE *DDCreateSurface( UINT16 usWidth, UINT16 usHeight, UINT8 ubBitDepth )
{
	DDSURFACE *pSurface;

	Assert( ubBitDepth == 8 || ubBitDepth == 16 );

	pSurface = MemAlloc( sizeof( DDSURFACE ) );
	if ( pSurface == NULL )
		return( NULL );
	memset( pSurface, 0, sizeof( DDSURFACE ) );

	pSurface->usWidth = usWidth;
	pSurface->usHeight = usHeight;
	pSurface->ubBitDepth = ubBitDepth;
	pSurface->uiPitch = usWidth * ( ubBitDepth / 8 );
	pSurface->pData = MemAlloc( pSurface->uiPitch * usHeight );
	if ( pSurface->pData == NULL )
	{
		MemFree( pSurface );
		return( NULL );
	}
	memset( pSurface->pData, 0, pSurface->uiPitch * usHeight );
	return( pSurface );
}


void DDReleaseSurface( DDSURFACE **ppSurface )
{
	if ( *ppSurface != NULL )
	{
		MemFree( ( *ppSurface )->pData );
		MemFree( *ppSurface );
		*ppSurface = NULL;
	}
}


PTR DDLockSurface( DDSURFACE *pSurface, UINT32 *puiPitch )
{
	Assert( pSurface != NULL );

	*puiPitch = pSurface->uiPitch;
	return( pSurface->pData );
}


void DDUnlockSurface( DDSURFACE *pSurface )
{
	// Nothing to do for surfaces in memory
	Assert( pSurface != NULL );
}


void DDSetSurfaceColorKey( DDSURFACE *pSurface, UINT16 usColorKey )
{
	Assert( pSurface != NULL );

	pSurface->fColorKey = TRUE;
	pSurface->usColorKey = usColorKey;
}


static BOOLEAN RectInsideSurface( const DDSURFACE *pSurface, const RECT *pRect )
{
	return( pRect->left >= 0 && pRect->top >= 0 &&
		pRect->right <= pSurface->usWidth && pRect->bottom <= pSurface->usHeight &&
		pRect->left < pRect->right && pRect->top < pRect->bottom );
}


static UINT8 *SurfaceLine( const DDSURFACE *pSurface, INT32 iX, INT32 iY )
{
	return( pSurface->pData + iY * pSurface->uiPitch + iX * ( pSurface->ubBitDepth / 8 ) );
}


BOOLEAN DDBltFastSurface( DDSURFACE *pDestSurface, INT32 iX, INT32 iY, DDSURFACE *pSrcSurface, const RECT *pSrcRect, UINT32 uiFlags )
{
	RECT	DestRect;

	Assert( pSrcRect != NULL );

	DestRect.left = iX;
	DestRect.top = iY;
	DestRect.right = iX + pSrcRect->right - pSrcRect->left;
	DestRect.bottom = iY + pSrcRect->bottom - pSrcRect->top;
	return( DDBltSurface( pDestSurface, &DestRect, pSrcSurface, pSrcRect, uiFlags ) );
}


BOOLEAN DDBltSurface( DDSURFACE *pDestSurface, const RECT *pDestRect, DDSURFACE *pSrcSurface, const RECT *pSrcRect, UINT32 uiFlags )
{
	RECT		DestRect, SrcRect;
	INT32		iWidth, iHeight, iSrcWidth, iSrcHeight;
	INT32		iLine, iX;
	BOOLEAN	fColorKey, fStretch, fUpwards;

	Assert( pDestSurface != NULL );
	Assert( pSrcSurface != NULL );

	if ( pDestRect != NULL )
		DestRect = *pDestRect;
	else
		SetRect( &DestRect, 0, 0, pDestSurface->usWidth, pDestSurface->usHeight );
	if ( pSrcRect != NULL )
		SrcRect = *pSrcRect;
	else
		SetRect( &SrcRect, 0, 0, pSrcSurface->usWidth, pSrcSurface->usHeight );

	if ( !RectInsideSurface( pDestSurface, &DestRect ) || !RectInsideSurface( pSrcSurface, &SrcRect ) ||
			 pDestSurface->ubBitDepth != pSrcSurface->ubBitDepth )
	{
		return( FALSE );
	}

	iWidth = DestRect.right - DestRect.left;
	iHeight = DestRect.bottom - DestRect.top;
	iSrcWidth = SrcRect.right - SrcRect.left;
	iSrcHeight = SrcRect.bottom - SrcRect.top;

	fStretch = ( iWidth != iSrcWidth || iHeight != iSrcHeight );
	fColorKey = ( uiFlags & DDBLT_SRCCOLORKEY ) && pSrcSurface->fColorKey;

	// Copy from bottom to top if a line would be overwritten before it was read
	fUpwards = ( pDestSurface == pSrcSurface && DestRect.top > SrcRect.top );

	for ( iLine = 0; iLine < iHeight; iLine++ )
	{
		INT32 iDestY = fUpwards ? iHeight - 1 - iLine : iLine;
		INT32 iSrcY = fStretch ? iDestY * iSrcHeight / iHeight : iDestY;
		UINT8 *pDest = SurfaceLine( pDestSurface, DestRect.left, DestRect.top + iDestY );
		UINT8 *pSrc = SurfaceLine( pSrcSurface, SrcRect.left, SrcRect.top + iSrcY );

		if ( !fStretch && !fColorKey )
		{
			memmove( pDest, pSrc, iWidth * ( pSrcSurface->ubBitDepth / 8 ) );
		}
		else if ( pSrcSurface->ubBitDepth == 16 )
		{
			UINT16 *pDest16 = (UINT16 *)pDest;
			UINT16 *pSrc16 = (UINT16 *)pSrc;

			for ( iX = 0; iX < iWidth; iX++ )
			{
				UINT16 usPixel = pSrc16[ fStretch ? iX * iSrcWidth / iWidth : iX ];

				if ( !fColorKey || usPixel != pSrcSurface->usColorKey )
					pDest16[ iX ] = usPixel;
			}
		}
		else
		{
			for ( iX = 0; iX < iWidth; iX++ )
			{
				UINT8 ubPixel = pSrc[ fStretch ? iX * iSrcWidth / iWidth : iX ];

				if ( !fColorKey || ubPixel != pSrcSurface->usColorKey )
					pDest[ iX ] = ubPixel;
			}
		}
	}
	return( TRUE );
}


BOOLEAN DDFillSurface( DDSURFACE *pSurface, const RECT *pRect, UINT16 usColor )
{
	RECT	Rect;
	INT32	iX, iY;

	Assert( pSurface != NULL );

	if ( pRect != NULL )
		Rect = *pRect;
	else
		SetRect( &Rect, 0, 0, pSurface->usWidth, pSurface->usHeight );
	if ( !RectInsideSurface( pSurface, &Rect ) )
		return( FALSE );

	for ( iY = Rect.top; iY < Rect.bottom; iY++ )
	{
		UINT8 *pLine = SurfaceLine( pSurface, Rect.left, iY );

		if ( pSurface->ubBitDepth == 16 )
		{
			for ( iX = 0; iX < Rect.right - Rect.left; iX++ )
				( (UINT16 *)pLine )[ iX ] = usColor;
		}
		else
		{
			memset( pLine, usColor, Rect.right - Rect.left );
		}
	}
	return( TRUE );
}
