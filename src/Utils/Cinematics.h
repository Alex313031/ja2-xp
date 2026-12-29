#ifndef _CINEMATICS_H_
#define _CINEMATICS_H_


#include "smacker.h"
#include "SoundMixer.h"

typedef struct {

		CHAR8										*cFilename;
		smk											SmackHandle;
		HMIXERVOICE							hSound;									// NULL if there is no sound
		UINT32									uiFlags;
		UINT32									uiFrame;								// Next frame to show
		UINT32									uiNumFrames;
		double									dFrameTime;							// Milliseconds per frame
		UINT32									uiStartTime;
		UINT32									uiWidth, uiHeight;
		UINT32									uiLeft, uiTop;
//		LPDIRECTDRAW2						lpDD;
//		UINT32									uiNumFrames;
//		UINT8										*pAudioData;
//		UINT8										*pCueData;
							}	SMKFLIC;

void				SmkInitialize(UINT32 uiWidth, UINT32 uiHeight);
void				SmkShutdown(void);
SMKFLIC			*SmkPlayFlic(CHAR8 *cFilename, UINT32 uiLeft, UINT32 uiTop, BOOLEAN fAutoClose);
BOOLEAN			SmkPollFlics(void);
SMKFLIC			*SmkOpenFlic(CHAR8 *cFilename);
void				SmkSetBlitPosition(SMKFLIC *pSmack, UINT32 uiLeft, UINT32 uiTop);
void				SmkCloseFlic(SMKFLIC *pSmack);
SMKFLIC			*SmkGetFreeFlic(void);

/*
//--------------------------------------------------------------------------
// Prototypes etc. for our functions that make use of the Smacker library.
//
// Written by Derek Beland, Jan 11, 1995

#define FLICSOUNDID		"BLAH"	// ID for smack flic w/ sound :)

typedef struct {
	unsigned long offset;
	unsigned long length;
} SMPLARRAY;

extern SmackBuf *sbuf;
extern Smack *smk;
extern int smktag;
extern HANDLE smkhandle;
extern int SmackFlicIsOpened;
extern int SmackFlicIsPlaying;


HANDLE OpenSmackFlic(char *fname,Smack **s,u32);
int GetNextCue(void);
void PlayCueSamples(void);
void InitFlicSamples(HANDLE fhandle);
void FreeFlicSamples(void);

int SmackPlayFlic(char *,u32);
void SmackShowNextFrame(void);
void CloseSmackFlic(void);
void InitPal(HWND wh);
*/
#endif
