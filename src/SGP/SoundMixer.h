#ifndef __SOUNDMIXER_
#define __SOUNDMIXER_

#include "Types.h"

//*********************************************************************************
// Small software mixer on top of SDL audio. It takes the place of the Miles Sound
// System below the Sound Manager (soundman.c) and the video player (Cinematics.c).
//
// Value ranges are the ones Miles used:
//	volume	0 - 127
//	pan			0 (left) - 64 (center) - 127 (right)
//	loops		number of times a voice is played, 0 = endless
//
// All functions must be called from the main thread.
//*********************************************************************************

typedef struct TAG_MIXERVOICE *HMIXERVOICE;

BOOLEAN			MixerStartup( void );
void				MixerShutdown( void );

void				MixerSetMasterVolume( UINT32 uiVolume );
UINT32			MixerGetMasterVolume( void );

// Creates a stopped voice from a complete WAV file in memory (PCM or IMA ADPCM). The
// memory must stay valid until the voice is closed. With fOwnsMemory it must come from
// MemAlloc and is freed by MixerCloseVoice; if the function fails, it is not freed.
// Returns NULL if the data is not usable or if all voices are taken.
HMIXERVOICE	MixerOpenWave( UINT8 *pWave, UINT32 uiSize, BOOLEAN fOwnsMemory );

// The same for plain samples without a header, 8 bit unsigned or 16 bit signed
HMIXERVOICE	MixerOpenPCM( UINT8 *pData, UINT32 uiSize, UINT32 uiRate, UINT32 uiChannels, UINT32 uiBits, BOOLEAN fOwnsMemory );

void				MixerStartVoice( HMIXERVOICE hVoice );
void				MixerCloseVoice( HMIXERVOICE hVoice );
BOOLEAN			MixerVoiceIsPlaying( HMIXERVOICE hVoice );

void				MixerSetVolume( HMIXERVOICE hVoice, UINT32 uiVolume );
UINT32			MixerGetVolume( HMIXERVOICE hVoice );
void				MixerSetPan( HMIXERVOICE hVoice, UINT32 uiPan );
UINT32			MixerGetPan( HMIXERVOICE hVoice );
void				MixerSetPlaybackRate( HMIXERVOICE hVoice, UINT32 uiRate );
UINT32			MixerGetPlaybackRate( HMIXERVOICE hVoice );
void				MixerSetLoopCount( HMIXERVOICE hVoice, UINT32 uiLoops );
UINT32			MixerGetLoopCount( HMIXERVOICE hVoice );
void				MixerGetMilliSecondPosition( HMIXERVOICE hVoice, UINT32 *puiTotal, UINT32 *puiCurrent );

#endif
