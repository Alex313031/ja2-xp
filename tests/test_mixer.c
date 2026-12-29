//
// Checks the sound mixer: IMA ADPCM decoder against the one of SDL, volume,
// pan, loops and playback rate. No sound device is needed.
//
#define SDL_MAIN_HANDLED		// main() is the one below, also on Windows
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The mixer itself, to reach its internal functions
#include "SoundMixer.c"

static int iErrors = 0;

#define CHECK( a ) if ( !( a ) ) { printf( "Line %d failed: %s\n", __LINE__, #a ); iErrors++; }

// Used by the mixer, normally part of the Standard Gaming Platform
PTR		MemAllocReal( UINT32 size, const char *pFile, INT32 iLine ) { (void)pFile; (void)iLine; return( malloc( size ) ); }
void		MemFreeReal( PTR ptr, const char *pFile, INT32 iLine ) { (void)pFile; (void)iLine; free( ptr ); }
UINT8		*String( const char *String, ... ) { return( (UINT8 *)String ); }
#ifdef SGP_DEBUG
void		_DebugMessage( UINT8 *pString, UINT32 uiLineNum, UINT8 *pSourceFile ) { (void)pString; (void)uiLineNum; (void)pSourceFile; }
#endif

static void Put( UINT8 **ppData, UINT32 uiValue, UINT32 uiBytes )
{
	while ( uiBytes-- > 0 )
	{
		*( *ppData )++ = (UINT8)uiValue;
		uiValue >>= 8;
	}
}

static UINT32 WriteWave( UINT8 *pWave, UINT32 uiFormat, UINT32 uiChannels, UINT32 uiBlockSize, UINT32 uiFrames, const UINT8 *pData, UINT32 uiDataSize )
{
	UINT8 *p = pWave;
	UINT32 uiFramesPerBlock = ( uiBlockSize / ( 4 * uiChannels ) - 1 ) * 8 + 1;

	memcpy( p, "RIFF", 4 ); p += 4;
	Put( &p, 4 + 28 + 12 + 8 + uiDataSize, 4 );
	memcpy( p, "WAVEfmt ", 8 ); p += 8;
	Put( &p, 20, 4 );
	Put( &p, uiFormat, 2 );
	Put( &p, uiChannels, 2 );
	Put( &p, 22050, 4 );
	Put( &p, 22050 * uiBlockSize / uiFramesPerBlock, 4 );
	Put( &p, uiBlockSize, 2 );
	Put( &p, 4, 2 );
	Put( &p, 2, 2 );
	Put( &p, uiFramesPerBlock, 2 );
	memcpy( p, "fact", 4 ); p += 4;
	Put( &p, 4, 4 );
	Put( &p, uiFrames, 4 );
	memcpy( p, "data", 4 ); p += 4;
	Put( &p, uiDataSize, 4 );
	memcpy( p, pData, uiDataSize );

	return( (UINT32)( p - pWave ) + uiDataSize );
}

static void TestADPCM( UINT32 uiChannels, UINT32 uiBlockSize, UINT32 uiBlocks )
{
	UINT32	uiDataSize = uiBlockSize * uiBlocks;
	UINT32	uiFrames = ( ( uiBlockSize / ( 4 * uiChannels ) - 1 ) * 8 + 1 ) * uiBlocks;
	UINT8		*pData = malloc( uiDataSize );
	UINT8		*pWave = malloc( uiDataSize + 100 );
	UINT32	uiSize, uiCount, uiChannel;
	SDL_AudioSpec Spec;
	Uint8		*pExpected = NULL;
	Uint32	uiExpected = 0;
	HMIXERVOICE hVoice;

	for ( uiCount = 0; uiCount < uiDataSize; uiCount++ )
		pData[ uiCount ] = (UINT8)rand();
	// step index and reserved byte of the block headers
	for ( uiCount = 0; uiCount < uiBlocks; uiCount++ )
	{
		for ( uiChannel = 0; uiChannel < uiChannels; uiChannel++ )
		{
			pData[ uiCount * uiBlockSize + uiChannel * 4 + 2 ] %= 89;
			pData[ uiCount * uiBlockSize + uiChannel * 4 + 3 ] = 0;
		}
	}

	uiSize = WriteWave( pWave, WAVE_TAG_IMA_ADPCM, uiChannels, uiBlockSize, uiFrames, pData, uiDataSize );

	CHECK( SDL_LoadWAV_RW( SDL_RWFromConstMem( pWave, (int)uiSize ), 1, &Spec, &pExpected, &uiExpected ) != NULL );
	hVoice = MixerOpenWave( pWave, uiSize, FALSE );
	CHECK( hVoice != NULL );

	if ( pExpected != NULL && hVoice != NULL )
	{
		CHECK( Spec.format == AUDIO_S16SYS && Spec.channels == uiChannels );
		CHECK( hVoice->uiFrames == uiFrames );
		CHECK( uiExpected == uiFrames * uiChannels * 2 );
		if ( uiExpected == uiFrames * uiChannels * 2 )
		{
			for ( uiCount = 0; uiCount < uiFrames * uiChannels; uiCount++ )
			{
				if ( ReadSample( hVoice, uiCount / uiChannels, uiCount % uiChannels ) != ( (Sint16 *)pExpected )[ uiCount ] )
				{
					printf( "ADPCM, %u channels, block %u: sample %u differs\n", uiChannels, uiBlockSize, uiCount );
					iErrors++;
					break;
				}
			}
		}
	}

	if ( hVoice != NULL )
		MixerCloseVoice( hVoice );
	SDL_FreeWAV( pExpected );
	free( pData );
	free( pWave );
}

static void TestMixing( void )
{
	static INT16	sSamples[ 100 ];
	static INT16	sOutput[ 2000 ];
	HMIXERVOICE		hVoice;
	UINT32				uiCount, uiTotal, uiCurrent;

	for ( uiCount = 0; uiCount < 100; uiCount++ )
		sSamples[ uiCount ] = (INT16)( 10000 + uiCount );

	hVoice = MixerOpenPCM( (UINT8 *)sSamples, sizeof( sSamples ), MIXER_RATE, 1, 16, FALSE );
	CHECK( hVoice != NULL );

	// Once with full volume, then silence
	hVoice->fPlaying = TRUE;
	MixerCallback( NULL, (Uint8 *)sOutput, sizeof( sOutput ) );
	for ( uiCount = 0; uiCount < 100; uiCount++ )
		CHECK( sOutput[ uiCount * 2 ] == sSamples[ uiCount ] && sOutput[ uiCount * 2 + 1 ] == sSamples[ uiCount ] );
	CHECK( sOutput[ 200 ] == 0 && sOutput[ 1999 ] == 0 );
	CHECK( !hVoice->fPlaying );

	// Three times
	MixerSetLoopCount( hVoice, 3 );
	MixerStartVoice( hVoice );
	MixerCallback( NULL, (Uint8 *)sOutput, sizeof( sOutput ) );
	CHECK( sOutput[ 2 * 299 ] == sSamples[ 99 ] && sOutput[ 2 * 300 ] == 0 && sOutput[ 2 * 200 ] == sSamples[ 0 ] );

	// Endless
	MixerSetLoopCount( hVoice, 0 );
	MixerStartVoice( hVoice );
	MixerCallback( NULL, (Uint8 *)sOutput, sizeof( sOutput ) );
	CHECK( hVoice->fPlaying && sOutput[ 1998 ] == sSamples[ 99 ] );

	// Pan
	MixerSetPan( hVoice, 0 );
	MixerStartVoice( hVoice );
	MixerCallback( NULL, (Uint8 *)sOutput, sizeof( sOutput ) );
	CHECK( sOutput[ 0 ] == sSamples[ 0 ] && sOutput[ 1 ] == 0 );
	MixerSetPan( hVoice, 127 );
	MixerStartVoice( hVoice );
	MixerCallback( NULL, (Uint8 *)sOutput, sizeof( sOutput ) );
	CHECK( sOutput[ 0 ] == 0 && sOutput[ 1 ] == sSamples[ 0 ] );

	// Volume
	MixerSetPan( hVoice, 64 );
	MixerSetVolume( hVoice, 0 );
	MixerStartVoice( hVoice );
	MixerCallback( NULL, (Uint8 *)sOutput, sizeof( sOutput ) );
	CHECK( sOutput[ 0 ] == 0 && sOutput[ 1 ] == 0 );

	// Half rate takes twice as long, values between the samples are interpolated
	MixerSetVolume( hVoice, 127 );
	MixerSetLoopCount( hVoice, 1 );
	MixerSetPlaybackRate( hVoice, MIXER_RATE / 2 );
	MixerStartVoice( hVoice );
	MixerCallback( NULL, (Uint8 *)sOutput, sizeof( sOutput ) );
	CHECK( sOutput[ 2 * 2 ] == sSamples[ 1 ] && sOutput[ 2 * 199 ] != 0 && sOutput[ 2 * 200 ] == 0 );

	MixerGetMilliSecondPosition( hVoice, &uiTotal, &uiCurrent );
	CHECK( uiTotal == 100 * 1000 / ( MIXER_RATE / 2 ) );
	MixerCloseVoice( hVoice );

	// Broken data
	CHECK( MixerOpenWave( (UINT8 *)"RIFF", 4, FALSE ) == NULL );
	CHECK( MixerOpenWave( (UINT8 *)"RIFF1234WAVEdata\377\377\377\377", 20, FALSE ) == NULL );
}

int main( void )
{
	// The voices do not need a device, the audio functions of SDL ignore this number
	gMixerDevice = 1000;

	srand( 1 );
	TestADPCM( 1, 256, 5 );
	TestADPCM( 1, 512, 20 );
	TestADPCM( 1, 1024, 3 );
	TestADPCM( 2, 1024, 7 );
	TestADPCM( 2, 2048, 1 );
	TestMixing();

	printf( "%d errors\n", iErrors );
	return( iErrors != 0 );
}
