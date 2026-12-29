#include "StoredStructs.h"

#include <stddef.h>
#include <string.h>

#include "MemMan.h"
#include "worlddef.h"
#include "Soldier_Control.h"
#include "Soldier_Create.h"
#include "Vehicles.h"
#include "Bullets.h"
#include "physics.h"
#include "Arms_Dealer_Init.h"
#include "LaptopSave.h"
#include "Strategic_Movement.h"
#include "Campaign_Types.h"
#include "Game_Events.h"
#include "Scheduling.h"
#include "Map_Screen_Interface.h"

// Fields First to Last of Type, which have no pointers between them and start
// at FileOffset in files
#define FIELDS( Type, First, Last, FileOffset ) \
	{ offsetof( Type, First ), FileOffset, offsetof( Type, Last ) + sizeof( ( (Type *)0 )->Last ) - offsetof( Type, First ), FALSE }

// A pointer or an array of pointers
#define POINTERS( Type, Field, FileOffset ) \
	{ offsetof( Type, Field ), FileOffset, sizeof( ( (Type *)0 )->Field ), TRUE }

#define STORED( Type, Fields, FileSize ) \
	{ Fields, lengthof( Fields ), sizeof( Type ), FileSize }

// Pointers are stored as this value, which cannot be mistaken for an ID
#define STORED_POINTER				0xffffffff
#define MAX_ID_IN_POINTER			0xffff


static const STORED_FIELDS gSoldierFields[] =
{
	FIELDS( SOLDIERTYPE, ubID, inv, 0 ),
	POINTERS( SOLDIERTYPE, pTempObject, 696 ),
	POINTERS( SOLDIERTYPE, pKeyRing, 700 ),
	FIELDS( SOLDIERTYPE, bOldLife, fContinueMoveAfterStanceChange, 704 ),
	POINTERS( SOLDIERTYPE, AnimCache.usCachedSurfaces, 856 ),
	POINTERS( SOLDIERTYPE, AnimCache.sCacheHits, 860 ),
	FIELDS( SOLDIERTYPE, AnimCache.ubCacheSize, AnimCache.ubCacheSize, 864 ),
	FIELDS( SOLDIERTYPE, bLife, usFrontArcFullTileGridNos, 868 ),
	POINTERS( SOLDIERTYPE, p8BPPPalette, 1088 ),
	POINTERS( SOLDIERTYPE, p16BPPPalette, 1092 ),
	POINTERS( SOLDIERTYPE, pShades, 1096 ),
	POINTERS( SOLDIERTYPE, pGlowShades, 1288 ),
	POINTERS( SOLDIERTYPE, pCurrentShade, 1368 ),
	FIELDS( SOLDIERTYPE, bMedical, bExplosive, 1372 ),
	POINTERS( SOLDIERTYPE, pThrowParams, 1380 ),
	FIELDS( SOLDIERTYPE, fTurningFromPronePosition, bReverse, 1384 ),
	POINTERS( SOLDIERTYPE, pLevelNode, 1388 ),
	POINTERS( SOLDIERTYPE, pExternShadowLevelNode, 1392 ),
	POINTERS( SOLDIERTYPE, pRoofUILevelNode, 1396 ),
	FIELDS( SOLDIERTYPE, bDesiredDirection, bHasKeys, 1400 ),
	POINTERS( SOLDIERTYPE, pBackGround, 1488 ),
	POINTERS( SOLDIERTYPE, pZBackground, 1492 ),
	FIELDS( SOLDIERTYPE, usUnblitX, fForceShade, 1496 ),
	POINTERS( SOLDIERTYPE, pForcedShade, 1796 ),
	FIELDS( SOLDIERTYPE, bDisplayDamageCount, ubHitLocation, 1800 ),
	POINTERS( SOLDIERTYPE, pEffectShades, 1860 ),
	FIELDS( SOLDIERTYPE, ubPlannedUIAPCost, iVehicleId, 1868 ),
	POINTERS( SOLDIERTYPE, pMercPath, 1932 ),
	FIELDS( SOLDIERTYPE, fHitByGasFlags, sOffWorldGridNo, 1936 ),
	POINTERS( SOLDIERTYPE, pAniTile, 2100 ),
	FIELDS( SOLDIERTYPE, bCamo, ubDoorOpeningNoise, 2104 ),
	POINTERS( SOLDIERTYPE, pGroup, 2236 ),
	FIELDS( SOLDIERTYPE, ubLeaveHistoryCode, bFiller, 2240 ),
};
const STORED_STRUCT gStoredSoldier = STORED( SOLDIERTYPE, gSoldierFields, 2328 );


static const STORED_FIELDS gSoldierCreateFields[] =
{
	FIELDS( SOLDIERCREATE_STRUCT, fStatic, bSectorZ, 0 ),
	POINTERS( SOLDIERCREATE_STRUCT, pExistingSoldier, 912 ),
	FIELDS( SOLDIERCREATE_STRUCT, fUseExistingSoldier, bPadding, 916 ),
};
const STORED_STRUCT gStoredSoldierCreate = STORED( SOLDIERCREATE_STRUCT, gSoldierCreateFields, 1040 );


static const STORED_FIELDS gVehicleFields[] =
{
	POINTERS( VEHICLETYPE, pMercPath, 0 ),
	FIELDS( VEHICLETYPE, ubMovementGroup, sGridNo, 4 ),
	POINTERS( VEHICLETYPE, pPassengers, 16 ),
	FIELDS( VEHICLETYPE, ubDriver, fValid, 56 ),
};
const STORED_STRUCT gStoredVehicle = STORED( VEHICLETYPE, gVehicleFields, 128 );


static const STORED_FIELDS gBulletFields[] =
{
	FIELDS( BULLET, iBullet, usClockTicksPerUpdate, 0 ),
	POINTERS( BULLET, pFirer, 84 ),
	FIELDS( BULLET, sTargetGridNo, usFlags, 88 ),
	POINTERS( BULLET, pAniTile, 116 ),
	POINTERS( BULLET, pShadowAniTile, 120 ),
	FIELDS( BULLET, ubItemStatus, ubItemStatus, 124 ),
};
const STORED_STRUCT gStoredBullet = STORED( BULLET, gBulletFields, 128 );


static const STORED_FIELDS gRealObjectFields[] =
{
	FIELDS( REAL_OBJECT, fAllocated, iID, 0 ),
	POINTERS( REAL_OBJECT, pNode, 144 ),
	POINTERS( REAL_OBJECT, pShadow, 148 ),
	FIELDS( REAL_OBJECT, sConsecutiveCollisions, ubPadding, 152 ),
};
const STORED_STRUCT gStoredRealObject = STORED( REAL_OBJECT, gRealObjectFields, 256 );


static const STORED_FIELDS gDealerItemHeaderFields[] =
{
	FIELDS( DEALER_ITEM_HEADER, ubTotalItems, ubElementsAlloced, 0 ),
	POINTERS( DEALER_ITEM_HEADER, SpecialItem, 4 ),
	FIELDS( DEALER_ITEM_HEADER, uiOrderArrivalTime, ubPadding, 8 ),
};
const STORED_STRUCT gStoredDealerItemHeader = STORED( DEALER_ITEM_HEADER, gDealerItemHeaderFields, 16 );


static const STORED_FIELDS gLaptopSaveInfoFields[] =
{
	FIELDS( LaptopSaveInfoStruct, gfNewGameLaptop, BobbyRayUsedInventory, 0 ),
	POINTERS( LaptopSaveInfoStruct, BobbyRayOrdersOnDeliveryArray, 7272 ),
	FIELDS( LaptopSaveInfoStruct, usNumberOfBobbyRayOrderItems, usNumberOfBobbyRayOrderUsed, 7276 ),
	POINTERS( LaptopSaveInfoStruct, pLifeInsurancePayouts, 7280 ),
	FIELDS( LaptopSaveInfoStruct, ubNumberLifeInsurancePayouts, bPadding, 7284 ),
};
const STORED_STRUCT gStoredLaptopSaveInfo = STORED( LaptopSaveInfoStruct, gLaptopSaveInfoFields, 7440 );


static const STORED_FIELDS gPathFields[] =
{
	FIELDS( PathSt, uiSectorId, fSpeed, 0 ),
	POINTERS( PathSt, pNext, 12 ),
	POINTERS( PathSt, pPrev, 16 ),
};
const STORED_STRUCT gStoredPath = STORED( PathSt, gPathFields, 20 );


static const STORED_FIELDS gGroupFields[] =
{
	FIELDS( GROUP, fDebugGroup, fWaypointsCancelled, 0 ),
	POINTERS( GROUP, pWaypoints, 32 ),
	FIELDS( GROUP, ubTransportationMask, bPadding, 36 ),
	POINTERS( GROUP, pPlayerList, 76 ),
	POINTERS( GROUP, next, 80 ),
};
const STORED_STRUCT gStoredGroup = STORED( GROUP, gGroupFields, 84 );


static const STORED_FIELDS gWaypointFields[] =
{
	FIELDS( WAYPOINT, x, y, 0 ),
	POINTERS( WAYPOINT, next, 4 ),
};
const STORED_STRUCT gStoredWaypoint = STORED( WAYPOINT, gWaypointFields, 8 );


static const STORED_FIELDS gUndergroundSectorFields[] =
{
	FIELDS( UNDERGROUND_SECTORINFO, uiFlags, uiTimeCurrentSectorWasLastLoaded, 0 ),
	POINTERS( UNDERGROUND_SECTORINFO, next, 20 ),
	FIELDS( UNDERGROUND_SECTORINFO, ubAdjacentSectors, bPadding, 24 ),
};
const STORED_STRUCT gStoredUndergroundSector = STORED( UNDERGROUND_SECTORINFO, gUndergroundSectorFields, 72 );


static const STORED_FIELDS gStrategicEventFields[] =
{
	POINTERS( STRATEGICEVENT, next, 0 ),
	FIELDS( STRATEGICEVENT, uiTimeStamp, bPadding, 4 ),
};
const STORED_STRUCT gStoredStrategicEvent = STORED( STRATEGICEVENT, gStrategicEventFields, 28 );


static const STORED_FIELDS gScheduleFields[] =
{
	POINTERS( SCHEDULENODE, next, 0 ),
	FIELDS( SCHEDULENODE, usTime, usFlags, 4 ),
};
const STORED_STRUCT gStoredSchedule = STORED( SCHEDULENODE, gScheduleFields, 36 );


static const STORED_FIELDS gMercLeaveItemFields[] =
{
	FIELDS( MERC_LEAVE_ITEM, o, o, 0 ),
	POINTERS( MERC_LEAVE_ITEM, pNext, 36 ),
};
const STORED_STRUCT gStoredMercLeaveItem = STORED( MERC_LEAVE_ITEM, gMercLeaveItemFields, 40 );


void StructToFileLayout( UINT8 *pFileData, const void *pStruct, const STORED_STRUCT *pStored )
{
	const STORED_FIELDS		*pFields = pStored->pFields;
	const UINT8						*pSource;
	UINT8									*pDest;
	uintptr_t							uiPointer;
	UINT32								uiValue;
	UINT32								cnt;

	// Clear the unused bytes between fields
	memset( pFileData, 0, pStored->usFileSize );

	for ( ; pFields < pStored->pFields + pStored->usNumFields; pFields++ )
	{
		pSource = (const UINT8 *)pStruct + pFields->usOffset;
		pDest		= pFileData + pFields->usFileOffset;

		if ( !pFields->fPointers )
		{
			memcpy( pDest, pSource, pFields->usSize );
			continue;
		}

		for ( cnt = 0; cnt < pFields->usSize / sizeof( void * ); cnt++ )
		{
			memcpy( &uiPointer, pSource + cnt * sizeof( void * ), sizeof( uiPointer ) );
			uiValue = ( uiPointer <= MAX_ID_IN_POINTER ) ? (UINT32)uiPointer : STORED_POINTER;
			memcpy( pDest + cnt * sizeof( uiValue ), &uiValue, sizeof( uiValue ) );
		}
	}
}


void StructFromFileLayout( void *pStruct, const UINT8 *pFileData, const STORED_STRUCT *pStored )
{
	const STORED_FIELDS		*pFields = pStored->pFields;
	const UINT8						*pSource;
	UINT8									*pDest;
	uintptr_t							uiPointer;
	UINT32								uiValue;
	UINT32								cnt;

	memset( pStruct, 0, pStored->usSize );

	for ( ; pFields < pStored->pFields + pStored->usNumFields; pFields++ )
	{
		pSource = pFileData + pFields->usFileOffset;
		pDest		= (UINT8 *)pStruct + pFields->usOffset;

		if ( !pFields->fPointers )
		{
			memcpy( pDest, pSource, pFields->usSize );
			continue;
		}

		for ( cnt = 0; cnt < pFields->usSize / sizeof( void * ); cnt++ )
		{
			memcpy( &uiValue, pSource + cnt * sizeof( uiValue ), sizeof( uiValue ) );
			uiPointer = uiValue;
			memcpy( pDest + cnt * sizeof( void * ), &uiPointer, sizeof( uiPointer ) );
		}
	}
}


BOOLEAN FileWriteStructs( HWFILE hFile, const void *pStructs, UINT32 uiCount, const STORED_STRUCT *pStored )
{
	UINT8		FileData[ MAX_STORED_STRUCT_SIZE ];
	UINT32	uiNumBytesWritten;
	UINT32	cnt;

	for ( cnt = 0; cnt < uiCount; cnt++ )
	{
		StructToFileLayout( FileData, (const UINT8 *)pStructs + cnt * pStored->usSize, pStored );
		FileWrite( hFile, FileData, pStored->usFileSize, &uiNumBytesWritten );
		if ( uiNumBytesWritten != pStored->usFileSize )
		{
			return( FALSE );
		}
	}
	return( TRUE );
}


BOOLEAN FileReadStructs( HWFILE hFile, void *pStructs, UINT32 uiCount, const STORED_STRUCT *pStored )
{
	UINT8		FileData[ MAX_STORED_STRUCT_SIZE ];
	UINT32	uiNumBytesRead;
	UINT32	cnt;

	for ( cnt = 0; cnt < uiCount; cnt++ )
	{
		FileRead( hFile, FileData, pStored->usFileSize, &uiNumBytesRead );
		if ( uiNumBytesRead != pStored->usFileSize )
		{
			return( FALSE );
		}
		StructFromFileLayout( (UINT8 *)pStructs + cnt * pStored->usSize, FileData, pStored );
	}
	return( TRUE );
}
