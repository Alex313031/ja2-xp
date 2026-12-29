#ifndef __STORED_STRUCTS_H
#define __STORED_STRUCTS_H

//
// Saved games and maps contain structures exactly as the compiler of 1999 laid
// them out in memory, with pointers of 4 bytes. Structures without pointers
// still have that layout and are read and written directly. The structures
// below contain pointers, which take 8 bytes in 64-bit programs, so they are
// converted here. tests/test_stored_structs.c checks all of them.
//
// Not part of the original source.
//

#include "Types.h"
#include "FileMan.h"

// A range of fields without pointers, or one pointer (or array of pointers)
typedef struct
{
	UINT16		usOffset;				// in memory
	UINT16		usFileOffset;		// in files
	UINT16		usSize;					// in memory
	BOOLEAN		fPointers;

} STORED_FIELDS;

typedef struct
{
	const STORED_FIELDS		*pFields;
	UINT16								usNumFields;
	UINT16								usSize;				// of the structure in memory
	UINT16								usFileSize;		// of the structure in files

} STORED_STRUCT;

extern const STORED_STRUCT gStoredSoldier;						// SOLDIERTYPE
extern const STORED_STRUCT gStoredSoldierCreate;			// SOLDIERCREATE_STRUCT
extern const STORED_STRUCT gStoredVehicle;						// VEHICLETYPE
extern const STORED_STRUCT gStoredBullet;							// BULLET
extern const STORED_STRUCT gStoredRealObject;					// REAL_OBJECT
extern const STORED_STRUCT gStoredDealerItemHeader;		// DEALER_ITEM_HEADER
extern const STORED_STRUCT gStoredLaptopSaveInfo;			// LaptopSaveInfoStruct
extern const STORED_STRUCT gStoredPath;								// PathSt
extern const STORED_STRUCT gStoredGroup;							// GROUP
extern const STORED_STRUCT gStoredWaypoint;						// WAYPOINT
extern const STORED_STRUCT gStoredUndergroundSector;	// UNDERGROUND_SECTORINFO
extern const STORED_STRUCT gStoredStrategicEvent;			// STRATEGICEVENT
extern const STORED_STRUCT gStoredSchedule;						// SCHEDULENODE
extern const STORED_STRUCT gStoredMercLeaveItem;			// MERC_LEAVE_ITEM

// The size of the largest structure in files
#define MAX_STORED_STRUCT_SIZE		7440

// Convert one structure. A pointer in a file only tells whether there was
// something. Small numbers are kept, because some code stores IDs in pointers.
void StructToFileLayout( UINT8 *pFileData, const void *pStruct, const STORED_STRUCT *pStored );
void StructFromFileLayout( void *pStruct, const UINT8 *pFileData, const STORED_STRUCT *pStored );

// Write or read an array of structures. Fails if not all of it could be written or read.
BOOLEAN FileWriteStructs( HWFILE hFile, const void *pStructs, UINT32 uiCount, const STORED_STRUCT *pStored );
BOOLEAN FileReadStructs( HWFILE hFile, void *pStructs, UINT32 uiCount, const STORED_STRUCT *pStored );

// Like LOADDATA(): read one structure from a buffer and advance the buffer
#define LOADSTRUCT( pStruct, pBuffer, pStored ) \
	( StructFromFileLayout( (pStruct), (const UINT8 *)(pBuffer), (pStored) ), (void)( (pBuffer) += (pStored)->usFileSize ) )

#endif
