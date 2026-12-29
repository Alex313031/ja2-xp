#ifndef __REALFILE_H
#define __REALFILE_H

//
// Access to files on the disk. Replaces the Win32 file functions the original
// source used. Not part of the original source.
//
// The game works with virtual paths: '\' and '/' separate folders, upper and
// lower case are the same. The virtual root folder is the folder the original
// executable was in, it contains the folder "Data". It is composed of two real
// folders:
//
//  - the game folder with the original game data. It is never changed.
//  - the user folder. All changes are made there: savegames, settings,
//    temporary files. A file in the user folder hides the one with the same
//    name in the game folder.
//
// Folders which belong to the running game (see REALFILE_USER_FOLDERS in
// RealFile.c) are only looked up in the user folder. Old installations can
// contain leftovers there, which the game could not delete.
//

#include <stdio.h>
#include "Types.h"

typedef struct
{
	CHAR8		zName[ 260 ];
	UINT32	uiSize;
	UINT32	uiAttributes;			// FILE_ATTRIBUTE_xxx
} REALFILEINFO;

#define REALFILE_NOT_FOUND		0xFFFFFFFF

// Both are real paths in UTF-8. Returns FALSE if the game folder has no "Data"
// folder or the user folder cannot be created.
BOOLEAN	InitializeRealFiles( const char *pGameDir, const char *pUserDir );

// pMode is like in fopen(). Files are always opened in binary mode. Missing
// folders are created if the file is opened for writing.
FILE		*RealFileOpen( const CHAR8 *pName, const char *pMode );
UINT32	RealFileGetSize( FILE *pFile );
UINT32	RealFileGetPos( FILE *pFile );
BOOLEAN	RealFileGetTime( const CHAR8 *pName, FILETIME *pLastWriteTime );

UINT32	RealFileGetAttributes( const CHAR8 *pName );		// REALFILE_NOT_FOUND if it does not exist
BOOLEAN	RealFileExists( const CHAR8 *pName );						// FALSE for folders
BOOLEAN	RealFileDelete( const CHAR8 *pName );
BOOLEAN	RealFileMove( const CHAR8 *pOldName, const CHAR8 *pNewName );
BOOLEAN	RealFileCopy( const CHAR8 *pSource, const CHAR8 *pDest, BOOLEAN fFailIfExists );

BOOLEAN	RealFileSetCurrentDirectory( const CHAR8 *pName );
BOOLEAN	RealFileGetCurrentDirectory( CHAR8 *pName, UINT32 uiSize );
BOOLEAN	RealFileCreateDirectory( const CHAR8 *pName );
BOOLEAN	RealFileRemoveDirectory( const CHAR8 *pName );	// It must be empty

// Finds all files and folders matching a name with wildcards, without "." and
// "..". Returns their number and an array to be freed with free().
UINT32	RealFileFind( const CHAR8 *pSpec, REALFILEINFO **ppInfos );

// Free bytes for the user folder, at most 0x7FFFFFFF
UINT32	RealFileGetFreeSpace( void );

// Reads a text from an .ini file. Returns its length.
UINT32	RealFileGetProfileString( const CHAR8 *pSection, const CHAR8 *pKey, const CHAR8 *pDefault,
				CHAR8 *pText, UINT32 uiSize, const CHAR8 *pName );

#endif
