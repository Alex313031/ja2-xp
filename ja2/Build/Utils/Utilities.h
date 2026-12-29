#ifndef _UTILITIES_H_
#define _UTILITIES_H_

#include "Overhead_Types.h"
#include "sgp.h"

#define GETPIXELDEPTH( )	( gbPixelDepth )

BOOLEAN CreateSGPPaletteFromCOLFile( SGPPaletteEntry *pPalette, SGPFILENAME ColFile );
BOOLEAN DisplayPaletteRep( PaletteRepID aPalRep, UINT8 ubXPos, UINT8 ubYPos, UINT32 uiDestSurface );

void FilenameForBPP(STR pFilename, STR pDestination);

BOOLEAN	 WrapString( INT16 *pStr, INT16 *pStr2, UINT32 uiLength, UINT16 usWidth, INT32 uiFont );





#endif