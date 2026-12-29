#ifndef _WIN32
	#define _POSIX_C_SOURCE 200809L
#endif

#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#ifdef _WIN32
	#include <direct.h>
	// Compat.h and FileMan.h have their own versions of these names
	#define WIN32_LEAN_AND_MEAN
	#define NOGDI
	#define NOUSER
	#define NOMINMAX
	#define POINT			WIN32_POINT
	#define RECT			WIN32_RECT
	#define FILETIME	WIN32_FILETIME
	#include <windows.h>
	#undef POINT
	#undef RECT
	#undef FILETIME
	#undef OutputDebugString
	#undef FILE_ATTRIBUTE_READONLY
	#undef FILE_ATTRIBUTE_HIDDEN
	#undef FILE_ATTRIBUTE_SYSTEM
	#undef FILE_ATTRIBUTE_DIRECTORY
	#undef FILE_ATTRIBUTE_ARCHIVE
	#undef FILE_ATTRIBUTE_NORMAL
	#undef FILE_ATTRIBUTE_TEMPORARY
	#undef FILE_ATTRIBUTE_COMPRESSED
	#undef FILE_ATTRIBUTE_OFFLINE
#else
	#include <sys/statvfs.h>
	#include <unistd.h>
#endif

#include "FileMan.h"
#include "RealFile.h"

#define HOST_PATH_LEN			4096
#define VIRTUAL_PATH_LEN	512

// Virtual folders which are only looked up in the user folder
#define REALFILE_USER_FOLDERS		{ "Data/Temp", "Data/ShadeTables", "SavedGames" }

static char	gzGameDir[ HOST_PATH_LEN ];
static char	gzUserDir[ HOST_PATH_LEN ];
static char	gzCurrentDir[ VIRTUAL_PATH_LEN ];		// Normalized, see NormalizePath()


///////////////////////////////////////////////////////////////////////////////
// Functions of the operating system, with real paths in UTF-8
///////////////////////////////////////////////////////////////////////////////

#ifdef _WIN32

typedef struct _stat64 HOST_STAT;

static BOOLEAN ToWide( const char *pPath, WCHAR *pWide )
{
	return MultiByteToWideChar( CP_UTF8, 0, pPath, -1, pWide, HOST_PATH_LEN ) != 0;
}

static BOOLEAN HostStat( const char *pPath, HOST_STAT *pStat )
{
	WCHAR wzPath[ HOST_PATH_LEN ];
	size_t uiLen;

	if ( !ToWide( pPath, wzPath ) )
		return FALSE;

	// A folder is not found with a slash at the end, except for "\\" and "C:\\"
	for ( uiLen = wcslen( wzPath ); uiLen > 1 && ( wzPath[ uiLen - 1 ] == '\\' || wzPath[ uiLen - 1 ] == '/' ) &&
																	wzPath[ uiLen - 2 ] != ':'; uiLen-- )
		wzPath[ uiLen - 1 ] = '\0';
	return _wstat64( wzPath, pStat ) == 0;
}

static FILE *HostOpen( const char *pPath, const char *pMode )
{
	WCHAR wzPath[ HOST_PATH_LEN ], wzMode[ HOST_PATH_LEN ];
	return ToWide( pPath, wzPath ) && ToWide( pMode, wzMode ) ? _wfopen( wzPath, wzMode ) : NULL;
}

static BOOLEAN HostMakeDir( const char *pPath )
{
	WCHAR wzPath[ HOST_PATH_LEN ];
	return ToWide( pPath, wzPath ) && _wmkdir( wzPath ) == 0;
}

static BOOLEAN HostRemoveDir( const char *pPath )
{
	WCHAR wzPath[ HOST_PATH_LEN ];
	return ToWide( pPath, wzPath ) && _wrmdir( wzPath ) == 0;
}

static BOOLEAN HostDelete( const char *pPath )
{
	WCHAR wzPath[ HOST_PATH_LEN ];
	return ToWide( pPath, wzPath ) && _wremove( wzPath ) == 0;
}

static BOOLEAN HostRename( const char *pOld, const char *pNew )
{
	WCHAR wzOld[ HOST_PATH_LEN ], wzNew[ HOST_PATH_LEN ];
	return ToWide( pOld, wzOld ) && ToWide( pNew, wzNew ) && _wrename( wzOld, wzNew ) == 0;
}

typedef struct
{
	_WDIR	*pDir;
	char	zName[ HOST_PATH_LEN ];
} HOST_DIR;

static BOOLEAN HostOpenDir( HOST_DIR *pHostDir, const char *pPath )
{
	WCHAR wzPath[ HOST_PATH_LEN ];
	pHostDir->pDir = ToWide( pPath, wzPath ) ? _wopendir( wzPath ) : NULL;
	return pHostDir->pDir != NULL;
}

// Returns NULL at the end
static const char *HostReadDir( HOST_DIR *pHostDir )
{
	struct _wdirent *pEntry = _wreaddir( pHostDir->pDir );

	if ( pEntry == NULL )
		return NULL;
	WideCharToMultiByte( CP_UTF8, 0, pEntry->d_name, -1, pHostDir->zName, HOST_PATH_LEN, NULL, NULL );
	return pHostDir->zName;
}

static void HostCloseDir( HOST_DIR *pHostDir )
{
	_wclosedir( pHostDir->pDir );
}

static uint64_t HostGetFreeSpace( const char *pPath )
{
	WCHAR wzPath[ HOST_PATH_LEN ];
	ULARGE_INTEGER Free;
	return ToWide( pPath, wzPath ) && GetDiskFreeSpaceExW( wzPath, &Free, NULL, NULL ) ? Free.QuadPart : 0;
}

#else

typedef struct stat HOST_STAT;

typedef struct
{
	DIR	*pDir;
} HOST_DIR;

static BOOLEAN HostStat( const char *pPath, HOST_STAT *pStat )
{
	return stat( pPath, pStat ) == 0;
}

static FILE *HostOpen( const char *pPath, const char *pMode )
{
	return fopen( pPath, pMode );
}

static BOOLEAN HostMakeDir( const char *pPath )
{
	return mkdir( pPath, 0777 ) == 0;
}

static BOOLEAN HostRemoveDir( const char *pPath )
{
	return rmdir( pPath ) == 0;
}

static BOOLEAN HostDelete( const char *pPath )
{
	return unlink( pPath ) == 0;
}

static BOOLEAN HostRename( const char *pOld, const char *pNew )
{
	return rename( pOld, pNew ) == 0;
}

static BOOLEAN HostOpenDir( HOST_DIR *pHostDir, const char *pPath )
{
	pHostDir->pDir = opendir( pPath );
	return pHostDir->pDir != NULL;
}

// Returns NULL at the end
static const char *HostReadDir( HOST_DIR *pHostDir )
{
	struct dirent *pEntry = readdir( pHostDir->pDir );
	return pEntry != NULL ? pEntry->d_name : NULL;
}

static void HostCloseDir( HOST_DIR *pHostDir )
{
	closedir( pHostDir->pDir );
}

static uint64_t HostGetFreeSpace( const char *pPath )
{
	struct statvfs Info;
	return statvfs( pPath, &Info ) == 0 ? (uint64_t)Info.f_bavail * Info.f_frsize : 0;
}

#endif


static BOOLEAN HostExists( const char *pPath )
{
	HOST_STAT Stat;
	return HostStat( pPath, &Stat );
}


static BOOLEAN HostIsDir( const char *pPath )
{
	HOST_STAT Stat;
	return HostStat( pPath, &Stat ) && S_ISDIR( Stat.st_mode );
}


static BOOLEAN HostIsFile( const char *pPath )
{
	HOST_STAT Stat;
	return HostStat( pPath, &Stat ) && S_ISREG( Stat.st_mode );
}


///////////////////////////////////////////////////////////////////////////////
// Virtual paths
///////////////////////////////////////////////////////////////////////////////

// Appends a folder or file name to a path. Returns FALSE if it does not fit.
static BOOLEAN AppendName( char *pPath, size_t uiSize, const char *pName, size_t uiNameLen )
{
	size_t uiLen = strlen( pPath );
	size_t uiSlash = uiLen != 0 && pPath[ uiLen - 1 ] != '/' ? 1 : 0;

	if ( uiLen + uiSlash + uiNameLen >= uiSize )
		return FALSE;
	if ( uiSlash != 0 )
		pPath[ uiLen++ ] = '/';
	memcpy( pPath + uiLen, pName, uiNameLen );
	pPath[ uiLen + uiNameLen ] = '\0';
	return TRUE;
}


// Changes a virtual path to one from the virtual root folder with '/' between
// the names and without "." and "..". The virtual root folder itself is "".
static BOOLEAN NormalizePath( const CHAR8 *pName, char *pPath )
{
	pPath[ 0 ] = '\0';

	// Ignore drive letters
	if ( pName[ 0 ] != '\0' && pName[ 1 ] == ':' )
		pName += 2;
	else if ( pName[ 0 ] != '\\' && pName[ 0 ] != '/' )
		strcpy( pPath, gzCurrentDir );

	for ( ;; )
	{
		size_t uiLen;

		pName += strspn( pName, "\\/" );
		uiLen = strcspn( pName, "\\/" );
		if ( uiLen == 0 )
			return TRUE;

		if ( uiLen == 2 && pName[ 0 ] == '.' && pName[ 1 ] == '.' )
		{
			// ".." in the root folder stays there
			char *pSlash = strrchr( pPath, '/' );
			*( pSlash != NULL ? pSlash : pPath ) = '\0';
		}
		else if ( !( uiLen == 1 && pName[ 0 ] == '.' ) && !AppendName( pPath, VIRTUAL_PATH_LEN, pName, uiLen ) )
		{
			return FALSE;
		}
		pName += uiLen;
	}
}


// Searches a normalized path in a real folder, ignoring upper and lower case.
// pHostPath gets the real path. If it does not exist, the missing names are
// appended as they are, so that it can be created.
static BOOLEAN FindHostPath( const char *pRoot, const char *pPath, char *pHostPath )
{
	BOOLEAN fExists = TRUE;

	strcpy( pHostPath, pRoot );
	while ( *pPath != '\0' )
	{
		size_t uiLen = strcspn( pPath, "/" );
		size_t uiParentLen = strlen( pHostPath );

		if ( !AppendName( pHostPath, HOST_PATH_LEN, pPath, uiLen ) )
			return FALSE;

		if ( fExists && !HostExists( pHostPath ) )
		{
			char zName[ VIRTUAL_PATH_LEN ];
			const char *pEntry = NULL;
			HOST_DIR Dir;

			memcpy( zName, pPath, uiLen );
			zName[ uiLen ] = '\0';
			pHostPath[ uiParentLen ] = '\0';
			if ( HostOpenDir( &Dir, pHostPath ) )
			{
				while ( ( pEntry = HostReadDir( &Dir ) ) != NULL && _stricmp( pEntry, zName ) != 0 )
					;
				// Same length, as only upper and lower case of ASCII letters differ
				AppendName( pHostPath, HOST_PATH_LEN, pEntry != NULL ? pEntry : zName, uiLen );
				HostCloseDir( &Dir );
			}
			else
			{
				AppendName( pHostPath, HOST_PATH_LEN, zName, uiLen );
			}
			fExists = ( pEntry != NULL );
		}

		pPath += uiLen;
		pPath += strspn( pPath, "/" );
	}
	return fExists;
}


// Is this a folder, or in a folder, which belongs to the running game?
static BOOLEAN IsUserPath( const char *pPath )
{
	static const char *const pFolders[] = REALFILE_USER_FOLDERS;
	size_t i;

	for ( i = 0; i < lengthof( pFolders ); i++ )
	{
		size_t uiLen = strlen( pFolders[ i ] );
		if ( _strnicmp( pPath, pFolders[ i ], uiLen ) == 0 && ( pPath[ uiLen ] == '\0' || pPath[ uiLen ] == '/' ) )
			return TRUE;
	}
	return FALSE;
}


// Real path of an existing file or folder. Returns FALSE if it does not exist.
static BOOLEAN FindExisting( const CHAR8 *pName, char *pHostPath )
{
	char zPath[ VIRTUAL_PATH_LEN ];

	if ( !NormalizePath( pName, zPath ) )
		return FALSE;
	if ( FindHostPath( gzUserDir, zPath, pHostPath ) )
		return TRUE;
	return !IsUserPath( zPath ) && FindHostPath( gzGameDir, zPath, pHostPath );
}


// Real path in the user folder, no matter if it exists
static BOOLEAN GetUserPath( const CHAR8 *pName, char *pHostPath )
{
	char zPath[ VIRTUAL_PATH_LEN ];

	if ( !NormalizePath( pName, zPath ) || strlen( gzUserDir ) + strlen( zPath ) + 2 > HOST_PATH_LEN )
		return FALSE;
	FindHostPath( gzUserDir, zPath, pHostPath );
	return TRUE;
}


// Creates all missing folders of a real path. The part after the last '/' is
// only created if fLast is set.
static BOOLEAN MakeDirs( const char *pHostPath, BOOLEAN fLast )
{
	char zPath[ HOST_PATH_LEN ];
	char *p;

	if ( strlen( pHostPath ) >= sizeof( zPath ) )
		return FALSE;
	strcpy( zPath, pHostPath );

	for ( p = zPath + 1; *p != '\0'; p++ )
	{
		if ( *p == '/' || *p == '\\' )
		{
			char Separator = *p;
			*p = '\0';
			if ( !HostIsDir( zPath ) )
				HostMakeDir( zPath );
			*p = Separator;
		}
	}
	return !fLast || HostIsDir( zPath ) || HostMakeDir( zPath );
}


BOOLEAN InitializeRealFiles( const char *pGameDir, const char *pUserDir )
{
	char zHostPath[ HOST_PATH_LEN ];

	if ( pGameDir[ 0 ] == '\0' || strlen( pGameDir ) >= sizeof( gzGameDir ) ||
			 pUserDir[ 0 ] == '\0' || strlen( pUserDir ) >= sizeof( gzUserDir ) )
		return FALSE;

	strcpy( gzGameDir, pGameDir );
	strcpy( gzUserDir, pUserDir );
	gzCurrentDir[ 0 ] = '\0';

	return FindHostPath( gzGameDir, "Data", zHostPath ) && HostIsDir( zHostPath ) && MakeDirs( gzUserDir, TRUE );
}


///////////////////////////////////////////////////////////////////////////////
// Files
///////////////////////////////////////////////////////////////////////////////

static BOOLEAN CopyHostFile( const char *pSource, const char *pDest )
{
	FILE *pIn = HostOpen( pSource, "rb" );
	FILE *pOut = pIn != NULL ? HostOpen( pDest, "wb" ) : NULL;
	BOOLEAN fOk = ( pOut != NULL );

	if ( fOk )
	{
		UINT8 ubBuffer[ 16384 ];
		size_t uiRead;

		while ( fOk && ( uiRead = fread( ubBuffer, 1, sizeof( ubBuffer ), pIn ) ) != 0 )
			fOk = ( fwrite( ubBuffer, 1, uiRead, pOut ) == uiRead );
		fOk = fOk && !ferror( pIn );
	}
	if ( pOut != NULL && fclose( pOut ) != 0 )
		fOk = FALSE;
	if ( pIn != NULL )
		fclose( pIn );
	if ( !fOk && pOut != NULL )
		HostDelete( pDest );
	return fOk;
}


FILE *RealFileOpen( const CHAR8 *pName, const char *pMode )
{
	char zPath[ HOST_PATH_LEN ];
	char zUserPath[ HOST_PATH_LEN ];
	BOOLEAN fUpdate = ( strchr( pMode, '+' ) != NULL );
	BOOLEAN fExists = FindExisting( pName, zPath );

	if ( fExists && !HostIsFile( zPath ) )
		return NULL;

	if ( pMode[ 0 ] == 'r' && !fUpdate )
		return fExists ? HostOpen( zPath, "rb" ) : NULL;

	if ( ( pMode[ 0 ] == 'r' && !fExists ) || !GetUserPath( pName, zUserPath ) )
		return NULL;
	MakeDirs( zUserPath, FALSE );

	if ( pMode[ 0 ] == 'w' )
		return HostOpen( zUserPath, fUpdate ? "w+b" : "wb" );

	// The old content is kept, so a file of the game folder has to be copied
	if ( fExists && strcmp( zPath, zUserPath ) != 0 && !CopyHostFile( zPath, zUserPath ) )
		return NULL;
	if ( pMode[ 0 ] == 'r' )
		return HostOpen( zUserPath, "r+b" );
	return HostOpen( zUserPath, fUpdate ? "a+b" : "ab" );
}


UINT32 RealFileGetPos( FILE *pFile )
{
	return (UINT32)ftell( pFile );
}


UINT32 RealFileGetSize( FILE *pFile )
{
	long lPos = ftell( pFile );
	long lSize;

	if ( lPos < 0 || fseek( pFile, 0, SEEK_END ) != 0 )
		return 0;
	lSize = ftell( pFile );
	fseek( pFile, lPos, SEEK_SET );
	return lSize < 0 ? 0 : (UINT32)lSize;
}


BOOLEAN RealFileGetTime( const CHAR8 *pName, FILETIME *pLastWriteTime )
{
	char zPath[ HOST_PATH_LEN ];
	HOST_STAT Stat;
	uint64_t ullTime;

	if ( !FindExisting( pName, zPath ) || !HostStat( zPath, &Stat ) )
		return FALSE;

	// 100 ns steps since 1601
	ullTime = ( (uint64_t)Stat.st_mtime + 11644473600ULL ) * 10000000ULL;
	pLastWriteTime->dwLowDateTime = (UINT32)ullTime;
	pLastWriteTime->dwHighDateTime = (UINT32)( ullTime >> 32 );
	return TRUE;
}


static UINT32 GetHostAttributes( const char *pHostPath )
{
	return HostIsDir( pHostPath ) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}


UINT32 RealFileGetAttributes( const CHAR8 *pName )
{
	char zPath[ HOST_PATH_LEN ];

	return FindExisting( pName, zPath ) ? GetHostAttributes( zPath ) : REALFILE_NOT_FOUND;
}


BOOLEAN RealFileExists( const CHAR8 *pName )
{
	char zPath[ HOST_PATH_LEN ];

	return FindExisting( pName, zPath ) && HostIsFile( zPath );
}


BOOLEAN RealFileDelete( const CHAR8 *pName )
{
	char zPath[ HOST_PATH_LEN ];

	return GetUserPath( pName, zPath ) && HostIsFile( zPath ) && HostDelete( zPath );
}


BOOLEAN RealFileMove( const CHAR8 *pOldName, const CHAR8 *pNewName )
{
	char zOld[ HOST_PATH_LEN ];
	char zNew[ HOST_PATH_LEN ];

	if ( !GetUserPath( pOldName, zOld ) || !HostExists( zOld ) ||
			 RealFileGetAttributes( pNewName ) != REALFILE_NOT_FOUND || !GetUserPath( pNewName, zNew ) )
		return FALSE;
	MakeDirs( zNew, FALSE );
	return HostRename( zOld, zNew );
}


BOOLEAN RealFileCopy( const CHAR8 *pSource, const CHAR8 *pDest, BOOLEAN fFailIfExists )
{
	char zSource[ HOST_PATH_LEN ];
	char zDest[ HOST_PATH_LEN ];

	if ( !FindExisting( pSource, zSource ) || !HostIsFile( zSource ) || !GetUserPath( pDest, zDest ) ||
			 strcmp( zSource, zDest ) == 0 || ( fFailIfExists && RealFileExists( pDest ) ) )
		return FALSE;
	MakeDirs( zDest, FALSE );
	return CopyHostFile( zSource, zDest );
}


///////////////////////////////////////////////////////////////////////////////
// Folders
///////////////////////////////////////////////////////////////////////////////

BOOLEAN RealFileSetCurrentDirectory( const CHAR8 *pName )
{
	char zPath[ VIRTUAL_PATH_LEN ];
	char zHostPath[ HOST_PATH_LEN ];

	// "" is the virtual root folder, see GetExecutableDirectory()
	if ( pName[ 0 ] == '\0' )
		pName = "\\";

	if ( !NormalizePath( pName, zPath ) || !FindExisting( pName, zHostPath ) || !HostIsDir( zHostPath ) )
		return FALSE;
	strcpy( gzCurrentDir, zPath );
	return TRUE;
}


BOOLEAN RealFileGetCurrentDirectory( CHAR8 *pName, UINT32 uiSize )
{
	char *p;

	if ( strlen( gzCurrentDir ) + 2 > uiSize )
		return FALSE;

	pName[ 0 ] = '\\';
	strcpy( pName + 1, gzCurrentDir );
	for ( p = pName; *p != '\0'; p++ )
	{
		if ( *p == '/' )
			*p = '\\';
	}
	return TRUE;
}


BOOLEAN RealFileCreateDirectory( const CHAR8 *pName )
{
	char zPath[ HOST_PATH_LEN ];

	if ( RealFileGetAttributes( pName ) != REALFILE_NOT_FOUND || !GetUserPath( pName, zPath ) )
		return FALSE;
	return MakeDirs( zPath, TRUE );
}


BOOLEAN RealFileRemoveDirectory( const CHAR8 *pName )
{
	char zPath[ HOST_PATH_LEN ];

	return GetUserPath( pName, zPath ) && HostIsDir( zPath ) && HostRemoveDir( zPath );
}


// '*' matches any number of characters, '?' exactly one
static BOOLEAN MatchName( const char *pName, const char *pPattern )
{
	for ( ; *pPattern != '\0'; pName++, pPattern++ )
	{
		if ( *pPattern == '*' )
		{
			do
			{
				if ( MatchName( pName, pPattern + 1 ) )
					return TRUE;
			} while ( *pName++ != '\0' );
			return FALSE;
		}
		if ( *pName == '\0' || ( *pPattern != '?' && _strnicmp( pName, pPattern, 1 ) != 0 ) )
			return FALSE;
	}
	return *pName == '\0';
}


static int CompareFileInfos( const void *p1, const void *p2 )
{
	return _stricmp( ( (const REALFILEINFO *)p1 )->zName, ( (const REALFILEINFO *)p2 )->zName );
}


// Adds the matching files of one real folder, except those already found
static UINT32 FindInHostDir( const char *pHostDir, const char *pPattern, REALFILEINFO **ppInfos, UINT32 uiCount )
{
	UINT32 uiOldCount = uiCount;
	const char *pName;
	HOST_DIR Dir;

	if ( !HostOpenDir( &Dir, pHostDir ) )
		return uiCount;

	while ( ( pName = HostReadDir( &Dir ) ) != NULL )
	{
		char zPath[ HOST_PATH_LEN ];
		HOST_STAT Stat;
		REALFILEINFO *pNew;
		UINT32 i;

		if ( strcmp( pName, "." ) == 0 || strcmp( pName, ".." ) == 0 || strlen( pName ) >= sizeof( pNew->zName ) ||
				 !MatchName( pName, pPattern ) )
			continue;

		for ( i = 0; i < uiOldCount && _stricmp( ( *ppInfos )[ i ].zName, pName ) != 0; i++ )
			;
		strcpy( zPath, pHostDir );
		if ( i < uiOldCount || !AppendName( zPath, sizeof( zPath ), pName, strlen( pName ) ) || !HostStat( zPath, &Stat ) )
			continue;

		pNew = realloc( *ppInfos, ( uiCount + 1 ) * sizeof( REALFILEINFO ) );
		if ( pNew == NULL )
			break;
		*ppInfos = pNew;
		strcpy( pNew[ uiCount ].zName, pName );
		pNew[ uiCount ].uiSize = (UINT32)__min( (uint64_t)Stat.st_size, 0xFFFFFFFFu );
		pNew[ uiCount ].uiAttributes = GetHostAttributes( zPath );
		uiCount++;
	}
	HostCloseDir( &Dir );
	return uiCount;
}


UINT32 RealFileFind( const CHAR8 *pSpec, REALFILEINFO **ppInfos )
{
	char zPath[ VIRTUAL_PATH_LEN ];
	char zHostDir[ HOST_PATH_LEN ];
	char *pPattern;
	const char *pDir = zPath;
	UINT32 uiCount = 0;

	*ppInfos = NULL;
	if ( !NormalizePath( pSpec, zPath ) )
		return 0;

	pPattern = strrchr( zPath, '/' );
	if ( pPattern != NULL )
	{
		*pPattern++ = '\0';
	}
	else
	{
		pPattern = zPath;
		pDir = "";
	}
	// Like in Windows this includes names without a dot
	if ( strcmp( pPattern, "*.*" ) == 0 )
		pPattern[ 1 ] = '\0';

	if ( FindHostPath( gzUserDir, pDir, zHostDir ) )
		uiCount = FindInHostDir( zHostDir, pPattern, ppInfos, uiCount );
	if ( !IsUserPath( pDir ) && FindHostPath( gzGameDir, pDir, zHostDir ) )
		uiCount = FindInHostDir( zHostDir, pPattern, ppInfos, uiCount );

	if ( uiCount != 0 )
		qsort( *ppInfos, uiCount, sizeof( REALFILEINFO ), CompareFileInfos );
	return uiCount;
}


UINT32 RealFileGetFreeSpace( void )
{
	return (UINT32)__min( HostGetFreeSpace( gzUserDir ), (uint64_t)0x7FFFFFFF );
}


///////////////////////////////////////////////////////////////////////////////
// .ini files
///////////////////////////////////////////////////////////////////////////////

// Removes blanks at both ends
static char *TrimText( char *pText )
{
	size_t uiLen;

	pText += strspn( pText, " \t\r\n" );
	for ( uiLen = strlen( pText ); uiLen != 0 && strchr( " \t\r\n", pText[ uiLen - 1 ] ) != NULL; uiLen-- )
		;
	pText[ uiLen ] = '\0';
	return pText;
}


UINT32 RealFileGetProfileString( const CHAR8 *pSection, const CHAR8 *pKey, const CHAR8 *pDefault,
	CHAR8 *pText, UINT32 uiSize, const CHAR8 *pName )
{
	char zLine[ 512 ];
	const char *pValue = pDefault;
	BOOLEAN fInSection = FALSE;
	FILE *pFile = RealFileOpen( pName, "r" );
	size_t uiLen;

	while ( pFile != NULL && pValue == pDefault && fgets( zLine, sizeof( zLine ), pFile ) != NULL )
	{
		char *pLine = TrimText( zLine );
		char *pEnd;

		if ( pLine[ 0 ] == '[' && ( pEnd = strchr( pLine, ']' ) ) != NULL )
		{
			*pEnd = '\0';
			fInSection = ( _stricmp( TrimText( pLine + 1 ), pSection ) == 0 );
		}
		else if ( fInSection && ( pEnd = strchr( pLine, '=' ) ) != NULL )
		{
			*pEnd = '\0';
			if ( _stricmp( TrimText( pLine ), pKey ) == 0 )
				pValue = TrimText( pEnd + 1 );
		}
	}

	uiLen = __min( strlen( pValue ), (size_t)( uiSize - 1 ) );
	memcpy( pText, pValue, uiLen );
	pText[ uiLen ] = '\0';
	if ( pFile != NULL )
		fclose( pFile );
	return (UINT32)uiLen;
}
