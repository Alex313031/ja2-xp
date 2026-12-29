//----------------------------------------------------------------------------------
// Cinematics Module
//
//
//	Stolen from Nemesis by Derek Beland.
//	Originally by Derek Beland and Bret Rowden.
//
//----------------------------------------------------------------------------------
//#include "LocalCodeAll.h"

#include "Types.h"
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <stdlib.h>

#include "Debug.h"
#include "FileMan.h"
#include "DirectDraw_Calls.h"
#include "Cinematics.h"
#include "SoundMan.h"

#ifdef JA2
	#include "Video.h"
#else
	#include "video2.h"
#endif

#include "VSurface_Private.h"
#include "MemMan.h"

#include "Intro.h"



//-Structures----------------------------------------------------------------------

//-Flags-and-Symbols---------------------------------------------------------------

#define SMK_NUM_FLICS				4										// Maximum number of flics open

// SMKFLIC uiFlags
#define SMK_FLIC_OPEN				0x00000001							// Flic is open
#define SMK_FLIC_PLAYING		0x00000002							// Flic is playing
#define SMK_FLIC_LOOP				0x00000004							// Play flic in a loop
#define SMK_FLIC_AUTOCLOSE	0x00000008							// Close when done
#define SMK_FLIC_STARTED		0x00000010							// Clock and sound are running

//-Globals-------------------------------------------------------------------------
SMKFLIC SmkList[SMK_NUM_FLICS];					

UINT32			uiDisplayHeight, uiDisplayWidth;
BOOLEAN			fSuspendFlics=FALSE;
UINT32			uiFlicsPlaying=0;

//-Function-Prototypes-------------------------------------------------------------
void				SmkInitialize(UINT32 uiWidth, UINT32 uiHeight);
void				SmkShutdown(void);
SMKFLIC			*SmkPlayFlic(CHAR8 *cFilename, UINT32 uiLeft, UINT32 uiTop, BOOLEAN fAutoClose);
BOOLEAN			SmkPollFlics(void);
SMKFLIC			*SmkOpenFlic(CHAR8 *cFilename);
void				SmkSetBlitPosition(SMKFLIC *pSmack, UINT32 uiLeft, UINT32 uiTop);
void				SmkCloseFlic(SMKFLIC *pSmack);
SMKFLIC			*SmkGetFreeFlic(void);
static void	SmkStartFlic(SMKFLIC *pSmack);
static void	SmkBlitFrame(SMKFLIC *pSmack);
static HMIXERVOICE SmkOpenSound(smk SmackHandle);
void SmkSetupVideo(void);
void SmkShutdownVideo(void);


// Starts the clock and the sound of a flic with its first frame
static void SmkStartFlic(SMKFLIC *pSmack)
{
	pSmack->uiFrame=0;
	pSmack->uiStartTime=GetTickCount();

	if(pSmack->hSound!=NULL)
		MixerStartVoice(pSmack->hSound);
}

// Draws the current frame to the frame buffer, clipped to the screen
static void SmkBlitFrame(SMKFLIC *pSmack)
{
UINT16	usPalette[256];
UINT32	uiCount, uiPitch, uiWidth, uiHeight, uiX, uiY;
UINT8		*pDest;
const UINT8 *pPalette, *pSrc;

	pPalette=smk_get_palette(pSmack->SmackHandle);
	pSrc=smk_get_video(pSmack->SmackHandle);

	if((pPalette==NULL) || (pSrc==NULL) || (pSmack->uiLeft >= uiDisplayWidth) || (pSmack->uiTop >= uiDisplayHeight))
		return;

	for(uiCount=0; uiCount < 256; uiCount++)
		usPalette[uiCount]=(UINT16)(((pPalette[uiCount*3] >> 3) << 11) | ((pPalette[uiCount*3+1] >> 2) << 5) | (pPalette[uiCount*3+2] >> 3));

	uiWidth=__min(pSmack->uiWidth, uiDisplayWidth-pSmack->uiLeft);
	uiHeight=__min(pSmack->uiHeight, uiDisplayHeight-pSmack->uiTop);

	pDest=LockVideoSurface(FRAME_BUFFER, &uiPitch);
	if(pDest==NULL)
		return;

	for(uiY=0; uiY < uiHeight; uiY++)
	{
		UINT16 *pDestLine=(UINT16 *)(pDest+(pSmack->uiTop+uiY)*uiPitch)+pSmack->uiLeft;

		for(uiX=0; uiX < uiWidth; uiX++)
			pDestLine[uiX]=usPalette[pSrc[uiY*pSmack->uiWidth+uiX]];
	}

	UnLockVideoSurface(FRAME_BUFFER);
}

BOOLEAN SmkPollFlics(void)
{
UINT32 uiCount;
BOOLEAN fFlicStatus=FALSE;

	for(uiCount=0; uiCount < SMK_NUM_FLICS; uiCount++)
	{
		SMKFLIC *pSmack=&SmkList[uiCount];

		if(pSmack->uiFlags & SMK_FLIC_PLAYING)
		{
			fFlicStatus=TRUE;			
			if(!fSuspendFlics)
			{
				if(!(pSmack->uiFlags & SMK_FLIC_STARTED))
				{
					SmkStartFlic(pSmack);
					pSmack->uiFlags|=SMK_FLIC_STARTED;
				}

				// Is it time for the next frame?
				if((GetTickCount()-pSmack->uiStartTime) >= (UINT32)(pSmack->uiFrame*pSmack->dFrameTime))
				{
					SmkBlitFrame(pSmack);
					// temp til I figure out what to do with it
					//InvalidateRegion(0,0, 640, 480, FALSE);

					// Check to see if the flic is done the last frame
					if(pSmack->uiFrame >= (pSmack->uiNumFrames-1))
					{
						// If flic is looping, reset frame to 0
						if(pSmack->uiFlags & SMK_FLIC_LOOP)
						{
							smk_first(pSmack->SmackHandle);
							SmkStartFlic(pSmack);
						}
						else if(pSmack->uiFlags & SMK_FLIC_AUTOCLOSE)
							SmkCloseFlic(pSmack);
					}
					else
					{
						smk_next(pSmack->SmackHandle);
						pSmack->uiFrame++;
					}
				}
			}
		}
	}
	if(!fFlicStatus)
		SmkShutdownVideo();
					
	return(fFlicStatus);
}

void SmkInitialize(UINT32 uiWidth, UINT32 uiHeight)
{
	// Wipe the flic list clean
	memset(SmkList, 0, sizeof(SMKFLIC)*SMK_NUM_FLICS);

	// Set playback window properties
	uiDisplayWidth=uiWidth;
	uiDisplayHeight=uiHeight;
}

void SmkShutdown(void)
{
UINT32 uiCount;

	// Close and deallocate any open flics
	for(uiCount=0; uiCount < SMK_NUM_FLICS; uiCount++)
	{
		if(SmkList[uiCount].uiFlags & SMK_FLIC_OPEN)
			SmkCloseFlic(&SmkList[uiCount]);
	}
}

SMKFLIC *SmkPlayFlic(CHAR8 *cFilename, UINT32 uiLeft, UINT32 uiTop, BOOLEAN fClose)
{
SMKFLIC *pSmack;

	// Open the flic
	if((pSmack=SmkOpenFlic(cFilename))==NULL)
		return(NULL);

	// Set the blitting position on the screen
	SmkSetBlitPosition(pSmack, uiLeft, uiTop);

	// We're now playing, flag the flic for the poller to update
	pSmack->uiFlags|=SMK_FLIC_PLAYING;
	if(fClose)
		pSmack->uiFlags|=SMK_FLIC_AUTOCLOSE;

	return(pSmack);
}

// Decodes the whole sound track of a flic, so sound and pictures do not depend on each
// other during playback. Returns NULL if there is no sound.
static HMIXERVOICE SmkOpenSound(smk SmackHandle)
{
UINT8		ubTracks, ubChannels[7], ubBits[7];
unsigned long ulRates[7];
UINT8		*pSound=NULL, *pNewSound;
UINT32	uiSize=0, uiAllocated=0, uiChunk;
CHAR8		bStatus;
HMIXERVOICE hSound;

	if(smk_info_audio(SmackHandle, &ubTracks, ubChannels, ubBits, ulRates) < 0)
		return(NULL);

	if(!(ubTracks & SMK_AUDIO_TRACK_0))
		return(NULL);

	smk_enable_all(SmackHandle, SMK_AUDIO_TRACK_0);

	for(bStatus=smk_first(SmackHandle); (bStatus==SMK_MORE) || (bStatus==SMK_LAST); bStatus=smk_next(SmackHandle))
	{
		uiChunk=(UINT32)smk_get_audio_size(SmackHandle, 0);

		if((uiSize+uiChunk) > uiAllocated)
		{
			uiAllocated=(uiSize+uiChunk)*2;
			if((pNewSound=(UINT8 *)MemRealloc(pSound, uiAllocated))==NULL)
				break;

			pSound=pNewSound;
		}

		if(uiChunk > 0)
			memcpy(pSound+uiSize, smk_get_audio(SmackHandle, 0), uiChunk);
		uiSize+=uiChunk;

		if(bStatus==SMK_LAST)
			break;
	}

	hSound=MixerOpenPCM(pSound, uiSize, (UINT32)ulRates[0], ubChannels[0], ubBits[0], TRUE);
	if((hSound==NULL) && (pSound!=NULL))
		MemFree(pSound);

	return(hSound);
}

SMKFLIC *SmkOpenFlic(CHAR8 *cFilename)
{
	SMKFLIC *pSmack;
	HWFILE	hFile;
	UINT32	uiSize;
	UINT8		*pFileData;
	unsigned long ulWidth, ulHeight, ulFrames;
	double	dMicroSecsPerFrame;

	// Get an available flic slot from the list
	if(!(pSmack=SmkGetFreeFlic()))
	{
		ErrorMsg("SMK ERROR: Out of flic slots, cannot open another");
		return(NULL);
	}

	// Attempt opening the filename
	if(!(hFile=FileOpen(cFilename, FILE_OPEN_EXISTING | FILE_ACCESS_READ, FALSE)))
	{
		ErrorMsg("SMK ERROR: Can't open the SMK file");
		return(NULL);
	}

	uiSize=FileGetSize(hFile);
	pFileData=(UINT8 *)MemAlloc(uiSize);

	if((pFileData!=NULL) && FileRead(hFile, pFileData, uiSize, NULL))
		pSmack->SmackHandle=smk_open_memory(pFileData, uiSize);

	// libsmacker makes its own copy
	if(pFileData!=NULL)
		MemFree(pFileData);
	FileClose(hFile);

	if(pSmack->SmackHandle==NULL)
	{
		ErrorMsg("SMK ERROR: Smacker won't open the SMK file");
		return(NULL);
	}

	smk_info_all(pSmack->SmackHandle, NULL, &ulFrames, &dMicroSecsPerFrame);
	smk_info_video(pSmack->SmackHandle, &ulWidth, &ulHeight, NULL);
	pSmack->uiNumFrames=(UINT32)ulFrames;
	pSmack->dFrameTime=dMicroSecsPerFrame/1000;
	pSmack->uiWidth=(UINT32)ulWidth;
	pSmack->uiHeight=(UINT32)ulHeight;

	pSmack->hSound=SmkOpenSound(pSmack->SmackHandle);

	// Decode the first picture
	smk_enable_all(pSmack->SmackHandle, SMK_VIDEO_TRACK);
	smk_first(pSmack->SmackHandle);

	// Make sure we have a video surface
	SmkSetupVideo();

	pSmack->cFilename=cFilename;

	// Smack flic is now open and ready to go
	pSmack->uiFlags|=SMK_FLIC_OPEN;

	return(pSmack);
}

void SmkSetBlitPosition(SMKFLIC *pSmack, UINT32 uiLeft, UINT32 uiTop)
{
	pSmack->uiLeft=uiLeft;
	pSmack->uiTop=uiTop;
}
	
void SmkCloseFlic(SMKFLIC *pSmack)
{
	// The flic may have ended on its own or was never opened
	if((pSmack==NULL) || !(pSmack->uiFlags & SMK_FLIC_OPEN))
		return;

	if(pSmack->hSound!=NULL)
		MixerCloseVoice(pSmack->hSound);

	// Close the smack flic
	smk_close(pSmack->SmackHandle);

	// Zero the memory, flags, etc.
	memset(pSmack, 0, sizeof(SMKFLIC));
}

SMKFLIC *SmkGetFreeFlic(void)
{
UINT32 uiCount;

	for(uiCount=0; uiCount < SMK_NUM_FLICS; uiCount++)
		if(!(SmkList[uiCount].uiFlags & SMK_FLIC_OPEN))
			return(&SmkList[uiCount]);

	return(NULL);
}

void SmkSetupVideo(void)
{
// DEF:
//	lpVideoPlayback2=CinematicModeOn();
}

void SmkShutdownVideo(void)
{
//DEF:
//	CinematicModeOff();
}
