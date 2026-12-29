// Tests for the virtual file system in RealFile.c. Works in a new folder
// below the current one.

#include <stdlib.h>
#include <string.h>
#include "FileMan.h"
#include "RealFile.h"

static int giFailed = 0;
#define CHECK_TRUE( x ) do { if ( !( x ) ) { giFailed++; printf( "line %d: %s\n", __LINE__, #x ); } } while ( 0 )

static void WriteText( const char *pName, const char *pMode, const char *pText )
{
	FILE *pFile = RealFileOpen( pName, pMode );
	CHECK_TRUE( pFile != NULL );
	if ( pFile != NULL )
	{
		fputs( pText, pFile );
		fclose( pFile );
	}
}

static BOOLEAN HasText( const char *pName, const char *pText )
{
	char z[ 100 ] = "";
	FILE *pFile = RealFileOpen( pName, "r" );
	if ( pFile == NULL )
		return FALSE;
	z[ fread( z, 1, sizeof( z ) - 1, pFile ) ] = '\0';
	fclose( pFile );
	return strcmp( z, pText ) == 0;
}

int main( int argc, char **argv )
{
	const char *pBase = argc > 1 ? argv[ 1 ] : "test_realfile_data";
	char zGame[ 500 ], zUser[ 500 ], z[ 100 ];
	REALFILEINFO *pInfos;
	FILETIME Time;

	SGPsprintf( zGame, sizeof( zGame ), "%s/game", pBase );
	SGPsprintf( zUser, sizeof( zUser ), "%s/user", pBase );

	// Fill the game folder by using it as user folder
	InitializeRealFiles( zGame, zGame );
	RealFileCreateDirectory( "\\Data" );
	CHECK_TRUE( InitializeRealFiles( zGame, zGame ) );
	WriteText( "\\Data\\TileCache\\Abc.jsd", "w", "game" );
	WriteText( "\\Data\\TileCache\\b.txt", "w", "b" );
	WriteText( "\\Data\\Temp\\old.tmp", "w", "old" );
	WriteText( "\\test.ini", "w", "; x\r\n[a]\r\nkey=1\r\n[ B ]\r\n Key = two words \r\n" );

	// SDL returns folders with a slash at the end
	strcat( zGame, "/" );
	strcat( zUser, "/" );
	CHECK_TRUE( InitializeRealFiles( zGame, zUser ) );
	CHECK_TRUE( InitializeRealFiles( zGame, zUser ) );	// now the user folder exists
	CHECK_TRUE( RealFileSetCurrentDirectory( "\\" ) );
	CHECK_TRUE( RealFileSetCurrentDirectory( "\\data" ) );
	CHECK_TRUE( RealFileGetCurrentDirectory( z, sizeof( z ) ) && _stricmp( z, "\\Data" ) == 0 );
	CHECK_TRUE( !RealFileSetCurrentDirectory( "nothing" ) );

	// Upper and lower case, separators and ".."
	CHECK_TRUE( HasText( "TILECACHE\\ABC.JSD", "game" ) );
	CHECK_TRUE( HasText( "..\\DATA/tilecache\\.\\abc.jsd", "game" ) );
	CHECK_TRUE( HasText( "..\\..\\..\\data\\tilecache\\abc.jsd", "game" ) );
	CHECK_TRUE( RealFileExists( "tilecache\\abc.jsd" ) && !RealFileExists( "tilecache" ) && !RealFileExists( "x\\y" ) );
	CHECK_TRUE( RealFileOpen( "tilecache", "r" ) == NULL && RealFileOpen( "x", "r+" ) == NULL );
	CHECK_TRUE( RealFileGetAttributes( "TILECACHE" ) == FILE_ATTRIBUTE_DIRECTORY );
	CHECK_TRUE( RealFileGetAttributes( "TILECACHE\\B.TXT" ) == FILE_ATTRIBUTE_NORMAL );
	CHECK_TRUE( RealFileGetAttributes( "nothing" ) == REALFILE_NOT_FOUND );

	// Leftovers in the folders of the running game are not visible
	CHECK_TRUE( RealFileGetAttributes( "TEMP" ) == REALFILE_NOT_FOUND && !RealFileExists( "temp\\old.tmp" ) );
	CHECK_TRUE( RealFileCreateDirectory( "Temp" ) && !RealFileCreateDirectory( "TEMP" ) );
	CHECK_TRUE( RealFileFind( "Temp\\*.*", &pInfos ) == 0 );

	// Changes never reach the game folder
	CHECK_TRUE( !RealFileDelete( "tilecache\\abc.jsd" ) );
	WriteText( "tilecache\\ABC.jsd", "a", "+user" );
	CHECK_TRUE( HasText( "tilecache\\abc.jsd", "game+user" ) );
	WriteText( "TILECACHE\\abc.JSD", "r+", "GA" );
	CHECK_TRUE( HasText( "tilecache\\abc.jsd", "GAme+user" ) );
	CHECK_TRUE( RealFileFind( "tilecache\\*.*", &pInfos ) == 2 && _stricmp( pInfos[ 0 ].zName, "abc.jsd" ) == 0 && pInfos[ 0 ].uiSize == 9 );
	free( pInfos );
	CHECK_TRUE( RealFileFind( "tilecache\\*.JSD", &pInfos ) == 1 );
	free( pInfos );
	CHECK_TRUE( RealFileFind( "TILE*", &pInfos ) == 1 && pInfos[ 0 ].uiAttributes == FILE_ATTRIBUTE_DIRECTORY );
	free( pInfos );
	CHECK_TRUE( RealFileDelete( "tilecache\\abc.jsd" ) && HasText( "tilecache\\abc.jsd", "game" ) );

	// Move, copy, time, folders
	WriteText( "..\\SavedGames\\a.sav", "w", "save" );
	CHECK_TRUE( RealFileCopy( "..\\savedgames\\A.SAV", "..\\savedgames\\b.sav", TRUE ) );
	CHECK_TRUE( !RealFileCopy( "..\\savedgames\\A.SAV", "..\\savedgames\\b.sav", TRUE ) );
	CHECK_TRUE( !RealFileMove( "..\\savedgames\\a.sav", "..\\savedgames\\b.sav" ) );
	CHECK_TRUE( RealFileMove( "..\\savedgames\\a.sav", "..\\savedgames\\c.sav" ) && HasText( "\\savedgames\\c.sav", "save" ) );
	CHECK_TRUE( RealFileGetTime( "\\savedgames\\c.sav", &Time ) && Time.dwHighDateTime > 0x01D00000 );
	CHECK_TRUE( !RealFileRemoveDirectory( "\\savedgames" ) );
	CHECK_TRUE( RealFileDelete( "\\savedgames\\b.sav" ) && RealFileDelete( "\\savedgames\\c.sav" ) && RealFileRemoveDirectory( "\\savedgames" ) );
	CHECK_TRUE( RealFileRemoveDirectory( "temp" ) );
	CHECK_TRUE( RealFileGetFreeSpace() > 0 );

	CHECK_TRUE( RealFileGetProfileString( "b", "KEY", "", z, sizeof( z ), "\\TEST.INI" ) == 9 && strcmp( z, "two words" ) == 0 );
	CHECK_TRUE( RealFileGetProfileString( "b", "KEY", "", z, 4, "\\TEST.INI" ) == 3 && strcmp( z, "two" ) == 0 );
	CHECK_TRUE( RealFileGetProfileString( "b", "x", "def", z, sizeof( z ), "\\TEST.INI" ) == 3 && strcmp( z, "def" ) == 0 );
	CHECK_TRUE( RealFileGetProfileString( "b", "x", "def", z, sizeof( z ), "\\none.ini" ) == 3 );

	printf( "%d checks failed\n", giFailed );
	return giFailed != 0;
}
