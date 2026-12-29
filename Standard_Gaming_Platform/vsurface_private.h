#ifndef __VSURFACE_PRIVATE_
#define __VSURFACE_PRIVATE_

// ***********************************************************************
// 
// PRIVATE, INTERNAL Header used by other SGP Internal modules
//
// Allows direct access to underlying Direct Draw Implementation
//
// ***********************************************************************

DDSURFACE *GetVideoSurfaceDDSurface( HVSURFACE hVSurface );

HVSURFACE CreateVideoSurfaceFromDDSurface( DDSURFACE *pSurface );

#endif