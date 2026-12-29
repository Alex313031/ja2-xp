//*********************************************************************************
// Small software mixer on top of SDL audio, see SoundMixer.h
//
// SDL calls MixerCallback from its audio thread. Everything that thread uses is only
// changed between SDL_LockAudioDevice and SDL_UnlockAudioDevice.
//*********************************************************************************
#include <string.h>
#include <stdint.h>
#include <SDL.h>

#include "SoundMixer.h"
#include "DEBUG.H"
#include "MemMan.h"

#define		MIXER_RATE						44100
#define		MIXER_BUFFER_FRAMES		1024
#define		MIXER_MAX_VOICES			20		// 16 of the Sound Manager and up to 4 videos

#define		MIXER_MAX_VOLUME			127
#define		MIXER_CENTER_PAN			64

#define		WAVE_TAG_PCM					1
#define		WAVE_TAG_IMA_ADPCM		17

struct TAG_MIXERVOICE
{
	BOOLEAN		fUsed;
	BOOLEAN		fPlaying;

	const UINT8		*pSamples;				// PCM, 8 bit unsigned or 16 bit signed little endian
	UINT32		uiFrames;							// a frame has one sample for every channel
	UINT32		uiChannels;						// 1 or 2
	UINT32		uiBits;								// 8 or 16
	UINT8			*pOwnedMemory;				// freed with the voice, may be NULL

	UINT32		uiRate;
	UINT32		uiVolume;
	UINT32		uiPan;
	UINT32		uiLoops;							// remaining number of times to play, 0 = endless

	uint64_t		uiPosition;						// frame in the upper, fraction in the lower 32 bits
};

typedef struct
{
	UINT32		uiFormatTag;
	UINT32		uiChannels;
	UINT32		uiRate;
	UINT32		uiBlockSize;
	UINT32		uiBits;
	UINT32		uiFactFrames;					// from the "fact" chunk, 0 if there is none
	UINT8			*pData;
	UINT32		uiDataSize;
} WAVEINFO;

static SDL_AudioDeviceID				gMixerDevice = 0;
static struct TAG_MIXERVOICE		gMixerVoices[ MIXER_MAX_VOICES ];
static UINT32										guiMasterVolume = MIXER_MAX_VOLUME;


//*********************************************************************************
// Mixing
//*********************************************************************************

static INT32 ReadSample( const struct TAG_MIXERVOICE *pVoice, UINT32 uiFrame, UINT32 uiChannel )
{
	UINT32 uiIndex = uiFrame * pVoice->uiChannels + uiChannel;

	if ( pVoice->uiBits == 8 )
		return( ( (INT32)pVoice->pSamples[ uiIndex ] - 128 ) * 256 );

	return( (INT16)( pVoice->pSamples[ uiIndex * 2 ] | ( pVoice->pSamples[ uiIndex * 2 + 1 ] << 8 ) ) );
}

// Moves a voice on. Returns FALSE when it has been played to its end.
static BOOLEAN AdvanceVoice( struct TAG_MIXERVOICE *pVoice, uint64_t uiStep )
{
	uint64_t uiEnd = (uint64_t)pVoice->uiFrames << 32;

	pVoice->uiPosition += uiStep;

	while ( pVoice->uiPosition >= uiEnd )
	{
		if ( pVoice->uiLoops == 1 )
			return( FALSE );

		if ( pVoice->uiLoops > 1 )
			pVoice->uiLoops--;

		pVoice->uiPosition -= uiEnd;
	}

	return( TRUE );
}

// Adds a voice to the output, uiFrames stereo frames
static void MixVoice( struct TAG_MIXERVOICE *pVoice, INT32 *pOutput, UINT32 uiFrames )
{
	uint64_t	uiStep = ( (uint64_t)pVoice->uiRate << 32 ) / MIXER_RATE;
	UINT32	uiRightChannel = pVoice->uiChannels - 1;
	INT32		iVolume = (INT32)( pVoice->uiVolume * guiMasterVolume );
	// Both sides are at full volume in the center, the far side fades out from there
	INT32		iLeftPan = ( pVoice->uiPan <= MIXER_CENTER_PAN ) ? MIXER_MAX_VOLUME : (INT32)( MIXER_MAX_VOLUME - pVoice->uiPan ) * 2;
	INT32		iRightPan = ( pVoice->uiPan >= MIXER_CENTER_PAN ) ? MIXER_MAX_VOLUME : (INT32)pVoice->uiPan * 2;
	// 0 - 32768
	INT32		iLeftGain = (INT32)( (int64_t)iVolume * iLeftPan * 32768 / ( MIXER_MAX_VOLUME * MIXER_MAX_VOLUME * MIXER_MAX_VOLUME ) );
	INT32		iRightGain = (INT32)( (int64_t)iVolume * iRightPan * 32768 / ( MIXER_MAX_VOLUME * MIXER_MAX_VOLUME * MIXER_MAX_VOLUME ) );
	UINT32	uiCount;

	for ( uiCount = 0; uiCount < uiFrames; uiCount++ )
	{
		UINT32	uiFrame = (UINT32)( pVoice->uiPosition >> 32 );
		UINT32	uiNextFrame = uiFrame + 1;
		INT32		iFraction = (INT32)( ( pVoice->uiPosition >> 17 ) & 0x7fff );	// 15 bits
		INT32		iLeft, iRight;

		if ( uiNextFrame >= pVoice->uiFrames )
			uiNextFrame = ( pVoice->uiLoops == 1 ) ? uiFrame : 0;

		iLeft = ReadSample( pVoice, uiFrame, 0 );
		iLeft += ( ReadSample( pVoice, uiNextFrame, 0 ) - iLeft ) * iFraction / 32768;

		iRight = ReadSample( pVoice, uiFrame, uiRightChannel );
		iRight += ( ReadSample( pVoice, uiNextFrame, uiRightChannel ) - iRight ) * iFraction / 32768;

		pOutput[ uiCount * 2 ] += iLeft * iLeftGain / 32768;
		pOutput[ uiCount * 2 + 1 ] += iRight * iRightGain / 32768;

		if ( !AdvanceVoice( pVoice, uiStep ) )
		{
			pVoice->fPlaying = FALSE;
			return;
		}
	}
}

static void SDLCALL MixerCallback( void *pUserData, Uint8 *pStream, int iLength )
{
	static INT32	iMixBuffer[ MIXER_BUFFER_FRAMES * 2 ];
	INT16					*pOutput = (INT16 *)pStream;
	UINT32				uiFramesLeft = (UINT32)iLength / ( 2 * sizeof( INT16 ) );

	(void)pUserData;

	while ( uiFramesLeft > 0 )
	{
		UINT32 uiFrames = __min( uiFramesLeft, MIXER_BUFFER_FRAMES );
		UINT32 uiCount;

		memset( iMixBuffer, 0, uiFrames * 2 * sizeof( INT32 ) );

		for ( uiCount = 0; uiCount < MIXER_MAX_VOICES; uiCount++ )
		{
			if ( gMixerVoices[ uiCount ].fPlaying )
				MixVoice( &gMixerVoices[ uiCount ], iMixBuffer, uiFrames );
		}

		for ( uiCount = 0; uiCount < uiFrames * 2; uiCount++ )
			pOutput[ uiCount ] = (INT16)__max( -32768, __min( 32767, iMixBuffer[ uiCount ] ) );

		pOutput += uiFrames * 2;
		uiFramesLeft -= uiFrames;
	}
}


//*********************************************************************************
// WAV files
//*********************************************************************************

static UINT32 ReadLE16( const UINT8 *pData )
{
	return( (UINT32)pData[ 0 ] | ( (UINT32)pData[ 1 ] << 8 ) );
}

static UINT32 ReadLE32( const UINT8 *pData )
{
	return( ReadLE16( pData ) | ( ReadLE16( pData + 2 ) << 16 ) );
}

static BOOLEAN ParseWave( UINT8 *pWave, UINT32 uiSize, WAVEINFO *pInfo )
{
	UINT32 uiOffset = 12;

	memset( pInfo, 0, sizeof( WAVEINFO ) );

	if ( pWave == NULL || uiSize < 12 || memcmp( pWave, "RIFF", 4 ) != 0 || memcmp( pWave + 8, "WAVE", 4 ) != 0 )
		return( FALSE );

	while ( uiSize - uiOffset >= 8 )
	{
		UINT8		*pChunk = pWave + uiOffset + 8;
		UINT32	uiAvailable = uiSize - uiOffset - 8;
		UINT32	uiChunkSize = __min( ReadLE32( pWave + uiOffset + 4 ), uiAvailable );

		if ( memcmp( pWave + uiOffset, "fmt ", 4 ) == 0 && uiChunkSize >= 16 )
		{
			pInfo->uiFormatTag = ReadLE16( pChunk );
			pInfo->uiChannels = ReadLE16( pChunk + 2 );
			pInfo->uiRate = ReadLE32( pChunk + 4 );
			pInfo->uiBlockSize = ReadLE16( pChunk + 12 );
			pInfo->uiBits = ReadLE16( pChunk + 14 );
		}
		else if ( memcmp( pWave + uiOffset, "fact", 4 ) == 0 && uiChunkSize >= 4 )
		{
			pInfo->uiFactFrames = ReadLE32( pChunk );
		}
		else if ( memcmp( pWave + uiOffset, "data", 4 ) == 0 )
		{
			pInfo->pData = pChunk;
			pInfo->uiDataSize = uiChunkSize;
			// The format has to come first
			return( pInfo->uiFormatTag != 0 );
		}

		// Chunks start at even offsets
		uiChunkSize += uiChunkSize & 1;
		if ( uiChunkSize >= uiAvailable )
			break;

		uiOffset += 8 + uiChunkSize;
	}

	return( FALSE );
}

static INT32 DecodeIMANibble( UINT32 uiNibble, INT32 *piPredictor, INT32 *piStepIndex )
{
	static const INT32 iIndexTable[ 8 ] = { -1, -1, -1, -1, 2, 4, 6, 8 };
	static const INT32 iStepTable[ 89 ] =
	{
		7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
		50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
		337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
		2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
		15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
	};
	INT32 iStep = iStepTable[ *piStepIndex ];
	INT32 iDifference = iStep >> 3;

	if ( uiNibble & 1 )
		iDifference += iStep >> 2;
	if ( uiNibble & 2 )
		iDifference += iStep >> 1;
	if ( uiNibble & 4 )
		iDifference += iStep;
	if ( uiNibble & 8 )
		iDifference = -iDifference;

	*piPredictor = __max( -32768, __min( 32767, *piPredictor + iDifference ) );
	*piStepIndex = __max( 0, __min( 88, *piStepIndex + iIndexTable[ uiNibble & 7 ] ) );

	return( *piPredictor );
}

static void WriteSample16( UINT8 *pSamples, UINT32 uiIndex, INT32 iSample )
{
	pSamples[ uiIndex * 2 ] = (UINT8)( iSample & 0xff );
	pSamples[ uiIndex * 2 + 1 ] = (UINT8)( ( iSample >> 8 ) & 0xff );
}

// Decodes IMA ADPCM to 16 bit samples. A block begins with a 4 byte header for every
// channel (first sample, step index), then the channels take turns with 4 bytes each.
// Returns memory from MemAlloc or NULL.
static UINT8 *DecodeIMA( const WAVEINFO *pInfo, UINT32 *puiFrames )
{
	UINT32	uiChannels = pInfo->uiChannels;
	UINT32	uiHeaderSize = 4 * uiChannels;
	UINT32	uiFramesPerBlock, uiBlocks, uiRest, uiFrames, uiBlock;
	UINT8		*pSamples;

	if ( pInfo->uiBits != 4 || pInfo->uiBlockSize <= uiHeaderSize || pInfo->uiBlockSize % uiHeaderSize != 0 )
		return( NULL );

	uiFramesPerBlock = ( pInfo->uiBlockSize / uiHeaderSize - 1 ) * 8 + 1;
	uiBlocks = pInfo->uiDataSize / pInfo->uiBlockSize;
	uiFrames = uiBlocks * uiFramesPerBlock;

	// The last block may be shorter
	uiRest = pInfo->uiDataSize % pInfo->uiBlockSize;
	if ( uiRest >= uiHeaderSize )
	{
		uiBlocks++;
		uiFrames += ( uiRest / uiHeaderSize - 1 ) * 8 + 1;
	}

	if ( uiFrames == 0 || ( pSamples = (UINT8 *)MemAlloc( uiFrames * uiChannels * 2 ) ) == NULL )
		return( NULL );

	for ( uiBlock = 0; uiBlock < uiBlocks; uiBlock++ )
	{
		const UINT8	*pBlock = pInfo->pData + uiBlock * pInfo->uiBlockSize;
		UINT32			uiFirstFrame = uiBlock * uiFramesPerBlock;
		UINT32			uiBlockFrames = __min( uiFramesPerBlock, uiFrames - uiFirstFrame );
		UINT32			uiChannel, uiFrame;

		for ( uiChannel = 0; uiChannel < uiChannels; uiChannel++ )
		{
			INT32 iPredictor = (INT16)ReadLE16( pBlock + uiChannel * 4 );
			INT32 iStepIndex = __min( pBlock[ uiChannel * 4 + 2 ], 88 );

			WriteSample16( pSamples, uiFirstFrame * uiChannels + uiChannel, iPredictor );

			for ( uiFrame = 1; uiFrame < uiBlockFrames; uiFrame++ )
			{
				UINT32 uiNibbleIndex = uiFrame - 1;
				UINT8  ubByte = pBlock[ uiHeaderSize + ( uiNibbleIndex / 8 ) * uiHeaderSize + uiChannel * 4 + ( uiNibbleIndex % 8 ) / 2 ];
				UINT32 uiNibble = ( uiNibbleIndex & 1 ) ? ( ubByte >> 4 ) : ( ubByte & 0x0f );

				WriteSample16( pSamples, ( uiFirstFrame + uiFrame ) * uiChannels + uiChannel, DecodeIMANibble( uiNibble, &iPredictor, &iStepIndex ) );
			}
		}
	}

	// The "fact" chunk has the length without the padding of the last block
	if ( pInfo->uiFactFrames != 0 && pInfo->uiFactFrames < uiFrames )
		uiFrames = pInfo->uiFactFrames;

	*puiFrames = uiFrames;
	return( pSamples );
}


//*********************************************************************************
// Interface
//*********************************************************************************

BOOLEAN MixerStartup( void )
{
	SDL_AudioSpec Wanted;

	if ( gMixerDevice != 0 )
		return( TRUE );

	if ( SDL_InitSubSystem( SDL_INIT_AUDIO ) != 0 )
	{
		FastDebugMsg( String( "MixerStartup: %s\n", SDL_GetError() ) );
		return( FALSE );
	}

	memset( gMixerVoices, 0, sizeof( gMixerVoices ) );
	guiMasterVolume = MIXER_MAX_VOLUME;

	memset( &Wanted, 0, sizeof( Wanted ) );
	Wanted.freq = MIXER_RATE;
	Wanted.format = AUDIO_S16SYS;
	Wanted.channels = 2;
	Wanted.samples = MIXER_BUFFER_FRAMES;
	Wanted.callback = MixerCallback;

	// No changes allowed, SDL converts if the hardware needs another format
	gMixerDevice = SDL_OpenAudioDevice( NULL, 0, &Wanted, NULL, 0 );
	if ( gMixerDevice == 0 )
	{
		FastDebugMsg( String( "MixerStartup: %s\n", SDL_GetError() ) );
		SDL_QuitSubSystem( SDL_INIT_AUDIO );
		return( FALSE );
	}

	SDL_PauseAudioDevice( gMixerDevice, 0 );
	return( TRUE );
}

void MixerShutdown( void )
{
	UINT32 uiCount;

	if ( gMixerDevice == 0 )
		return;

	for ( uiCount = 0; uiCount < MIXER_MAX_VOICES; uiCount++ )
	{
		if ( gMixerVoices[ uiCount ].fUsed )
			MixerCloseVoice( &gMixerVoices[ uiCount ] );
	}

	SDL_CloseAudioDevice( gMixerDevice );
	gMixerDevice = 0;
	SDL_QuitSubSystem( SDL_INIT_AUDIO );
}

void MixerSetMasterVolume( UINT32 uiVolume )
{
	SDL_LockAudioDevice( gMixerDevice );
	guiMasterVolume = __min( uiVolume, MIXER_MAX_VOLUME );
	SDL_UnlockAudioDevice( gMixerDevice );
}

UINT32 MixerGetMasterVolume( void )
{
	return( guiMasterVolume );
}

HMIXERVOICE MixerOpenPCM( UINT8 *pData, UINT32 uiSize, UINT32 uiRate, UINT32 uiChannels, UINT32 uiBits, BOOLEAN fOwnsMemory )
{
	UINT32 uiCount, uiFrames;

	if ( gMixerDevice == 0 || pData == NULL || uiRate == 0 )
		return( NULL );

	if ( ( uiChannels != 1 && uiChannels != 2 ) || ( uiBits != 8 && uiBits != 16 ) )
		return( NULL );

	uiFrames = uiSize / ( uiChannels * uiBits / 8 );
	if ( uiFrames == 0 )
		return( NULL );

	for ( uiCount = 0; uiCount < MIXER_MAX_VOICES; uiCount++ )
	{
		struct TAG_MIXERVOICE *pVoice = &gMixerVoices[ uiCount ];

		// The audio thread does not touch voices that are not playing, no lock needed
		if ( !pVoice->fUsed )
		{
			memset( pVoice, 0, sizeof( *pVoice ) );
			pVoice->fUsed = TRUE;
			pVoice->pSamples = pData;
			pVoice->uiFrames = uiFrames;
			pVoice->uiChannels = uiChannels;
			pVoice->uiBits = uiBits;
			pVoice->pOwnedMemory = fOwnsMemory ? pData : NULL;
			pVoice->uiRate = uiRate;
			pVoice->uiVolume = MIXER_MAX_VOLUME;
			pVoice->uiPan = MIXER_CENTER_PAN;
			pVoice->uiLoops = 1;
			return( pVoice );
		}
	}

	return( NULL );
}

HMIXERVOICE MixerOpenWave( UINT8 *pWave, UINT32 uiSize, BOOLEAN fOwnsMemory )
{
	WAVEINFO		Info;
	HMIXERVOICE	hVoice;

	if ( gMixerDevice == 0 || !ParseWave( pWave, uiSize, &Info ) )
		return( NULL );

	if ( Info.uiChannels != 1 && Info.uiChannels != 2 )
		return( NULL );

	if ( Info.uiFormatTag == WAVE_TAG_PCM )
	{
		hVoice = MixerOpenPCM( Info.pData, Info.uiDataSize, Info.uiRate, Info.uiChannels, Info.uiBits, FALSE );
		if ( hVoice != NULL && fOwnsMemory )
			hVoice->pOwnedMemory = pWave;

		return( hVoice );
	}

	if ( Info.uiFormatTag == WAVE_TAG_IMA_ADPCM )
	{
		UINT32	uiFrames;
		UINT8		*pSamples = DecodeIMA( &Info, &uiFrames );

		if ( pSamples == NULL )
			return( NULL );

		hVoice = MixerOpenPCM( pSamples, uiFrames * Info.uiChannels * 2, Info.uiRate, Info.uiChannels, 16, TRUE );
		if ( hVoice == NULL )
			MemFree( pSamples );
		else if ( fOwnsMemory )
			MemFree( pWave );		// only the decoded samples are needed

		return( hVoice );
	}

	return( NULL );
}

void MixerStartVoice( HMIXERVOICE hVoice )
{
	SDL_LockAudioDevice( gMixerDevice );
	hVoice->uiPosition = 0;
	hVoice->fPlaying = TRUE;
	SDL_UnlockAudioDevice( gMixerDevice );
}

void MixerCloseVoice( HMIXERVOICE hVoice )
{
	UINT8 *pOwnedMemory = hVoice->pOwnedMemory;

	SDL_LockAudioDevice( gMixerDevice );
	memset( hVoice, 0, sizeof( *hVoice ) );
	SDL_UnlockAudioDevice( gMixerDevice );

	if ( pOwnedMemory != NULL )
		MemFree( pOwnedMemory );
}

BOOLEAN MixerVoiceIsPlaying( HMIXERVOICE hVoice )
{
	BOOLEAN fPlaying;

	SDL_LockAudioDevice( gMixerDevice );
	fPlaying = hVoice->fPlaying;
	SDL_UnlockAudioDevice( gMixerDevice );

	return( fPlaying );
}

void MixerSetVolume( HMIXERVOICE hVoice, UINT32 uiVolume )
{
	SDL_LockAudioDevice( gMixerDevice );
	hVoice->uiVolume = __min( uiVolume, MIXER_MAX_VOLUME );
	SDL_UnlockAudioDevice( gMixerDevice );
}

UINT32 MixerGetVolume( HMIXERVOICE hVoice )
{
	return( hVoice->uiVolume );
}

void MixerSetPan( HMIXERVOICE hVoice, UINT32 uiPan )
{
	SDL_LockAudioDevice( gMixerDevice );
	hVoice->uiPan = __min( uiPan, MIXER_MAX_VOLUME );
	SDL_UnlockAudioDevice( gMixerDevice );
}

UINT32 MixerGetPan( HMIXERVOICE hVoice )
{
	return( hVoice->uiPan );
}

void MixerSetPlaybackRate( HMIXERVOICE hVoice, UINT32 uiRate )
{
	SDL_LockAudioDevice( gMixerDevice );
	hVoice->uiRate = uiRate;
	SDL_UnlockAudioDevice( gMixerDevice );
}

UINT32 MixerGetPlaybackRate( HMIXERVOICE hVoice )
{
	return( hVoice->uiRate );
}

void MixerSetLoopCount( HMIXERVOICE hVoice, UINT32 uiLoops )
{
	SDL_LockAudioDevice( gMixerDevice );
	hVoice->uiLoops = uiLoops;
	SDL_UnlockAudioDevice( gMixerDevice );
}

UINT32 MixerGetLoopCount( HMIXERVOICE hVoice )
{
	UINT32 uiLoops;

	SDL_LockAudioDevice( gMixerDevice );
	uiLoops = hVoice->uiLoops;
	SDL_UnlockAudioDevice( gMixerDevice );

	return( uiLoops );
}

void MixerGetMilliSecondPosition( HMIXERVOICE hVoice, UINT32 *puiTotal, UINT32 *puiCurrent )
{
	UINT32 uiFrame, uiRate;

	SDL_LockAudioDevice( gMixerDevice );
	uiFrame = (UINT32)( hVoice->uiPosition >> 32 );
	uiRate = __max( hVoice->uiRate, 1 );
	SDL_UnlockAudioDevice( gMixerDevice );

	*puiTotal = (UINT32)( (uint64_t)hVoice->uiFrames * 1000 / uiRate );
	*puiCurrent = (UINT32)( (uint64_t)uiFrame * 1000 / uiRate );
}
