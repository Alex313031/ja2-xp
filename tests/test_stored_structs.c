//
// Checks that structures in saved games and maps keep the layout of 1999
//

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Types.h"
#include "worlddef.h"
#include "StoredStructs.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Soldier_Profile.h"
#include "Vehicles.h"
#include "Bullets.h"
#include "physics.h"
#include "Ambient_Types.h"
#include "Arms_Dealer_Init.h"
#include "LaptopSave.h"
#include "Strategic_Movement.h"
#include "Strategic_Status.h"
#include "Strategic_Town_Loyalty.h"
#include "Strategic_Mines.h"
#include "strategic.h"
#include "strategicmap.h"
#include "Campaign_Types.h"
#include "Game_Events.h"
#include "Scheduling.h"
#include "Map_Screen_Interface.h"
#include "Map_Information.h"
#include "Meanwhile.h"
#include "BobbyRMailOrder.h"
#include "email.h"
#include "Strategic_AI.h"
#include "Keys.h"
#include "Rotting_Corpses.h"
#include "Explosion_Control.h"
#include "SmokeEffects.h"
#include "LightEffects.h"
#include "lighting.h"
#include "GameSettings.h"
#include "SaveLoadGame.h"
#include "SaveLoadMap.h"
#include "GameSettings.h"
#include "Structure_Internals.h"
#include "World_Items.h"
#include "NPC.h"
#include "imgfmt.h"
#include "himage.h"
#include "LibraryDataBase.h"
#include "Overhead.h"
#include "Tactical_Save.h"

static int giErrors;
static int giChecks;

static void Check( int fCondition, const char *pText, int iLine )
{
	giChecks++;
	if ( !fCondition )
	{
		giErrors++;
		printf( "stored_structs_1999.h:%d: %s\n", iLine, pText );
	}
}


// In-memory file instead of FileMan.c

static UINT8	gFile[ 3 * MAX_STORED_STRUCT_SIZE ];
static UINT32	guiFilePos;
static UINT32	guiFileSize;

BOOLEAN FileWrite( HWFILE hFile, PTR pDest, UINT32 uiBytesToWrite, UINT32 *puiBytesWritten )
{
	memcpy( gFile + guiFilePos, pDest, uiBytesToWrite );
	guiFilePos += uiBytesToWrite;
	guiFileSize = guiFilePos;
	*puiBytesWritten = uiBytesToWrite;
	return( TRUE );
}

BOOLEAN FileRead( HWFILE hFile, PTR pDest, UINT32 uiBytesToRead, UINT32 *puiBytesRead )
{
	*puiBytesRead = min( uiBytesToRead, guiFileSize - guiFilePos );
	memcpy( pDest, gFile + guiFilePos, *puiBytesRead );
	guiFilePos += *puiBytesRead;
	return( *puiBytesRead == uiBytesToRead );
}


static const STORED_STRUCT *FindStored( const char *pName )
{
	static const struct { const char *pName; const STORED_STRUCT *pStored; } Table[] =
	{
		{ "SOLDIERTYPE",						&gStoredSoldier },
		{ "SOLDIERCREATE_STRUCT",		&gStoredSoldierCreate },
		{ "VEHICLETYPE",						&gStoredVehicle },
		{ "BULLET",									&gStoredBullet },
		{ "REAL_OBJECT",						&gStoredRealObject },
		{ "DEALER_ITEM_HEADER",			&gStoredDealerItemHeader },
		{ "LaptopSaveInfoStruct",		&gStoredLaptopSaveInfo },
		{ "PathSt",									&gStoredPath },
		{ "GROUP",									&gStoredGroup },
		{ "WAYPOINT",								&gStoredWaypoint },
		{ "UNDERGROUND_SECTORINFO",	&gStoredUndergroundSector },
		{ "STRATEGICEVENT",					&gStoredStrategicEvent },
		{ "SCHEDULENODE",						&gStoredSchedule },
		{ "MERC_LEAVE_ITEM",				&gStoredMercLeaveItem },
	};
	size_t cnt;

	for ( cnt = 0; cnt < lengthof( Table ); cnt++ )
	{
		if ( strcmp( Table[ cnt ].pName, pName ) == 0 )
			return( Table[ cnt ].pStored );
	}
	printf( "no description of %s\n", pName );
	exit( 1 );
}


// Byte uiPos of the test file; never 0 and different for neighbouring bytes
static UINT8 Pattern( UINT32 uiPos )
{
	return( (UINT8)( uiPos * 7 % 251 + 1 ) );
}


// Every field must be read from, and written to, its position of 1999
static BOOLEAN FieldIsConverted( const char *pName, UINT32 uiOffset, UINT32 uiSize, UINT32 uiFileOffset )
{
	const STORED_STRUCT *pStored = FindStored( pName );
	UINT8 FileData[ MAX_STORED_STRUCT_SIZE ];
	UINT8 *pStruct = malloc( pStored->usSize );
	BOOLEAN fOk = TRUE;
	UINT32 cnt;
	int iField;

	for ( cnt = 0; cnt < pStored->usFileSize; cnt++ )
		FileData[ cnt ] = Pattern( cnt );
	memset( pStruct, 0xcc, pStored->usSize );
	StructFromFileLayout( pStruct, FileData, pStored );

	for ( iField = 0; iField < pStored->usNumFields; iField++ )
	{
		if ( pStored->pFields[ iField ].fPointers && pStored->pFields[ iField ].usOffset == uiOffset )
			break;
	}

	if ( iField < pStored->usNumFields )
	{
		// pointers
		for ( cnt = 0; cnt < uiSize / sizeof( void * ); cnt++ )
		{
			uintptr_t uiPointer;
			UINT32 uiExpected;

			memcpy( &uiPointer, pStruct + uiOffset + cnt * sizeof( void * ), sizeof( uiPointer ) );
			memcpy( &uiExpected, FileData + uiFileOffset + cnt * 4, 4 );
			fOk = fOk && uiPointer == uiExpected;
		}
	}
	else
	{
		for ( cnt = 0; cnt < uiSize; cnt++ )
			fOk = fOk && pStruct[ uiOffset + cnt ] == Pattern( uiFileOffset + cnt );

		StructToFileLayout( FileData, pStruct, pStored );
		for ( cnt = 0; cnt < uiSize; cnt++ )
			fOk = fOk && FileData[ uiFileOffset + cnt ] == Pattern( uiFileOffset + cnt );
	}

	free( pStruct );
	return( fOk );
}


// Reading and writing again must not change a file, and pointers must not leak
// into it
static void TestRoundTrip( const STORED_STRUCT *pStored )
{
	UINT8 First[ 2 * MAX_STORED_STRUCT_SIZE ];
	UINT8 *pStructs = calloc( 2, pStored->usSize );
	UINT32 cnt;
	int iField;

	memset( pStructs, 0x5a, 2 * pStored->usSize );
	for ( iField = 0; iField < pStored->usNumFields; iField++ )
	{
		const STORED_FIELDS *pFields = &pStored->pFields[ iField ];
		uintptr_t uiId = 0;
		void *pPointer = pStructs;

		if ( pFields->fPointers )
		{
			// a real pointer in the first structure, an ID in the second one
			for ( cnt = 0; cnt < pFields->usSize / sizeof( void * ); cnt++ )
			{
				uiId = 57 + cnt;
				memcpy( pStructs + pFields->usOffset + cnt * sizeof( void * ), &pPointer, sizeof( void * ) );
				memcpy( pStructs + pStored->usSize + pFields->usOffset + cnt * sizeof( void * ), &uiId, sizeof( void * ) );
			}
		}
	}

	guiFilePos = 0;
	Check( FileWriteStructs( 1, pStructs, 2, pStored ), "write", 0 );
	Check( guiFileSize == 2u * pStored->usFileSize, "file size", 0 );
	memcpy( First, gFile, guiFileSize );

	for ( iField = 0; iField < pStored->usNumFields; iField++ )
	{
		const STORED_FIELDS *pFields = &pStored->pFields[ iField ];
		UINT32 uiValue;

		if ( pFields->fPointers )
		{
			memcpy( &uiValue, First + pFields->usFileOffset, 4 );
			Check( uiValue == 0xffffffff, "pointer", 0 );
			memcpy( &uiValue, First + pStored->usFileSize + pFields->usFileOffset, 4 );
			Check( uiValue == 57, "ID in pointer", 0 );
		}
	}

	guiFilePos = 0;
	memset( pStructs, 0, 2 * pStored->usSize );
	Check( FileReadStructs( 1, pStructs, 2, pStored ), "read", 0 );
	Check( !FileReadStructs( 1, pStructs + pStored->usSize, 1, pStored ), "read at the end of the file", 0 );
	guiFilePos = 0;
	Check( FileWriteStructs( 1, pStructs, 2, pStored ), "write again", 0 );
	Check( memcmp( First, gFile, guiFileSize ) == 0, "written again", 0 );
	free( pStructs );
}


int main( void )
{
#define SIZE( Kind, Type, FileSize )								SIZE_##Kind( Type, FileSize )
#define FIELD( Kind, Type, Field, FileOffset )			FIELD_##Kind( Type, Field, FileOffset )
#define SIZE_SAME( Type, FileSize )									Check( sizeof( Type ) == FileSize, "size of " #Type, __LINE__ );
#define FIELD_SAME( Type, Field, FileOffset )				Check( offsetof( Type, Field ) == FileOffset, #Type "." #Field, __LINE__ );
#define SIZE_CONVERTED( Type, FileSize )						Check( FindStored( #Type )->usFileSize == FileSize && FindStored( #Type )->usSize == sizeof( Type ), "size of " #Type, __LINE__ ); TestRoundTrip( FindStored( #Type ) );
#define FIELD_CONVERTED( Type, Field, FileOffset )	Check( FieldIsConverted( #Type, offsetof( Type, Field ), sizeof( ( (Type *)0 )->Field ), FileOffset ), #Type "." #Field, __LINE__ );

#include "stored_structs_1999.h"

	printf( "%d checks, %d errors\n", giChecks, giErrors );
	return( giErrors != 0 );
}
