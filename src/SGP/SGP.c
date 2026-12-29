#ifdef JA2_PRECOMPILED_HEADERS
	#include "JA2_SGP_All.h"
	#include "JA2_Splash.h"
	#include "Utilities.h"
#elif defined( WIZ8_PRECOMPILED_HEADERS )
	#include "WIZ8 SGP ALL.H"
#else
	#include "Types.h"
	#include <stdio.h>
	#include <stdarg.h>
	#include <string.h>
	#include "SGP.h"
	#include "VObject.h"
	#include "Font.h"
	#include "Local.h"
	#include "FileMan.h"
	#include "Input.h"
	#include "Random.h"
	#include "GameLoop.h"
	#include "SoundMan.h"
	#ifdef JA2
		#include "JA2_Splash.h"
		#include "Timer_Control.h"
	#endif
	#if !defined( JA2 ) && !defined( UTIL )
		#include "GameData.h"               // for MoveTimer() [Wizardry specific]
	#endif
#endif

	#include "Input.h"

#include <SDL.h>
#include "RealFile.h"




#ifdef JA2
	#include "BuildDefines.h"
	#include "Intro.h"
#endif

extern UINT32 MemDebugCounter;
#ifdef JA2
extern BOOLEAN gfPauseDueToPlayerGamePause;
#endif

extern  void    QueueEvent(UINT16 ubInputEvent, UINT32 usParam, UINT32 uiParam);

// Prototype Declarations

BOOLEAN          InitializeStandardGamingPlatform(void);
void             ShutdownStandardGamingPlatform(void);

#if !defined(JA2) && !defined(UTILS)
void							ProcessCommandLine(CHAR8 *pCommandLine);
BOOLEAN						RunSetup(void);

// Should the game immediately load the quick save at startup?
BOOLEAN						gfLoadAtStartup=FALSE;
BOOLEAN						gfUsingBoundsChecker=FALSE;
CHAR8						*gzStringDataOverride=NULL;
BOOLEAN						gfCapturingVideo = FALSE;

#endif

#ifdef JA2
	void ProcessJa2CommandLineBeforeInitialization(CHAR8 *pCommandLine);
#endif

// Global Variable Declarations
// moved from header file: 24mar98:HJH
UINT32		giStartMem;
UINT8			gbPixelDepth;					// GLOBAL RUN-TIME SETTINGS

BOOLEAN gfApplicationActive;
BOOLEAN gfProgramIsRunning;
BOOLEAN gfGameInitialized = FALSE;
UINT32	giStartMem;
BOOLEAN	gfDontUseDDBlits	= FALSE;

// There were TWO of them??!?! -- DB
//CHAR8		gzCommandLine[ 100 ];
CHAR8		gzCommandLine[100];		// Command line given

CHAR8		gzErrorMsg[2048]="";
BOOLEAN	gfIgnoreMessages=FALSE;

// GLOBAL VARIBLE, SET TO DEFAULT BUT CAN BE CHANGED BY THE GAME IF INIT FILE READ
UINT8		gbPixelDepth = PIXEL_DEPTH;

static void HandleWindowEvent(const SDL_WindowEvent *pEvent)
{
	static BOOLEAN fRestore = FALSE;

	switch(pEvent->event)
	{
		case SDL_WINDOWEVENT_FOCUS_GAINED: // We are restarting the video manager
			if (fRestore == TRUE)
			{
				RestoreVideoManager();

				// unpause the JA2 Global clock
				if ( !gfPauseDueToPlayerGamePause )
				{
					PauseTime( FALSE );
				}
				gfApplicationActive = TRUE;
				fRestore = FALSE;
			}
			break;

		case SDL_WINDOWEVENT_FOCUS_LOST: // We are suspending the video manager
			// pause the JA2 Global clock
			PauseTime( TRUE );
			SuspendVideoManager();
			gfApplicationActive = FALSE;
			fRestore = TRUE;
			break;

		case SDL_WINDOWEVENT_EXPOSED:
		case SDL_WINDOWEVENT_SIZE_CHANGED:
			ShowPrimarySurface();
			break;
	}
}


void HandleMessages(void)
{
	SDL_Event Event;
	BOOLEAN fEvent = SDL_PollEvent(&Event);

	for ( ;; )
	{
		if (!fEvent)
		{
			if (gfApplicationActive || !gfProgramIsRunning)
				break;
			// Well we got nothing to do but to wait for a message to activate
			if (!SDL_WaitEvent(&Event))
				break;
		}

		switch(Event.type)
		{
			case SDL_WINDOWEVENT:
				HandleWindowEvent(&Event.window);
				break;

			case SDL_QUIT:
				gfProgramIsRunning = FALSE;
				break;

			default:
				HandleInputEvent(&Event);
				break;
		}
		fEvent = SDL_PollEvent(&Event);
	}

	UpdateClockManager();
	UpdateJA2Clock();
}


BOOLEAN InitializeStandardGamingPlatform(void)
{
	FontTranslationTable *pFontTable;

	// now required by all (even JA2) in order to call ShutdownSGP
	atexit(SGPExit);

	// Initialize the Debug Manager - success doesn't matter
	InitializeDebugManager();

	// Now start up everything else.
	RegisterDebugTopic(TOPIC_SGP, "Standard Gaming Platform");

  // this one needs to go ahead of all others (except Debug), for MemDebugCounter to work right...
	FastDebugMsg("Initializing Memory Manager");
	// Initialize the Memory Manager
	if (InitializeMemoryManager() == FALSE)
	{ // We were unable to initialize the memory manager
		FastDebugMsg("FAILED : Initializing Memory Manager");
		return FALSE;
	}

	FastDebugMsg("Initializing File Manager");
	// Initialize the File Manager
	if (InitializeFileManager(NULL) == FALSE)
	{ // We were unable to initialize the file manager
		FastDebugMsg("FAILED : Initializing File Manager");
		return FALSE;
	}

	FastDebugMsg("Initializing Containers Manager");
  InitializeContainers();

	FastDebugMsg("Initializing Input Manager");
	// Initialize the Input Manager
	if (InitializeInputManager() == FALSE)
	{ // We were unable to initialize the input manager
		FastDebugMsg("FAILED : Initializing Input Manager");
		return FALSE;
	}

	FastDebugMsg("Initializing Video Manager");
	// Initialize DirectDraw (DirectX 2)
	if (InitializeVideoManager() == FALSE)
	{ // We were unable to initialize the video manager
		FastDebugMsg("FAILED : Initializing Video Manager");
		return FALSE;
	}

	// Initialize Video Object Manager
	FastDebugMsg("Initializing Video Object Manager");
	if ( !InitializeVideoObjectManager( ) )
	{ 
		FastDebugMsg("FAILED : Initializing Video Object Manager");
		return FALSE;
	}

	// Initialize Video Surface Manager
	FastDebugMsg("Initializing Video Surface Manager");
	if ( !InitializeVideoSurfaceManager( ) )
	{ 
		FastDebugMsg("FAILED : Initializing Video Surface Manager");
		return FALSE;
	}

	#ifdef JA2
		InitJA2SplashScreen();
	#endif

  // Make sure we start up our local clock (in milliseconds)
  // We don't need to check for a return value here since so far its always TRUE
  InitializeClockManager();  // must initialize after VideoManager, 'cause it uses ghWindow

	// Create font translation table (store in temp structure)
	pFontTable = CreateEnglishTransTable( );
	if ( pFontTable == NULL )
	{
		return( FALSE );
	}

	// Initialize Font Manager
	FastDebugMsg("Initializing the Font Manager");
	// Init the manager and copy the TransTable stuff into it.
	if ( !InitializeFontManager( 8, pFontTable ) )
	{ 
		FastDebugMsg("FAILED : Initializing Font Manager");
		return FALSE;
	}
	// Don't need this thing anymore, so get rid of it (but don't de-alloc the contents)
	MemFree( pFontTable );

	FastDebugMsg("Initializing Sound Manager");
	// Initialize the Sound Manager (DirectSound)
#ifndef UTIL
	if (InitializeSoundManager() == FALSE)
	{ // We were unable to initialize the sound manager
		FastDebugMsg("FAILED : Initializing Sound Manager");
		return FALSE;
	}  
#endif

	FastDebugMsg("Initializing Random");
  // Initialize random number generator
  InitializeRandom(); // no Shutdown

	FastDebugMsg("Initializing Game Manager");
	// Initialize the Game
	if (InitializeGame() == FALSE)
	{ // We were unable to initialize the game
		FastDebugMsg("FAILED : Initializing Game Manager");
		return FALSE;
	}

	gfGameInitialized = TRUE;
	
	return TRUE;
}


void ShutdownStandardGamingPlatform(void)
{
#ifndef JA2
	static BOOLEAN Reenter = FALSE;

	//
	// Prevent multiple reentry into this function
	//

	if (Reenter == FALSE)
	{
		Reenter = TRUE;
	}
	else
	{
		return;
	}
#endif

	//
	// Shut down the different components of the SGP
	//

	// TEST
	SoundServiceStreams();

	if (gfGameInitialized)
	{
		ShutdownGame();  
	}


	ShutdownButtonSystem();
	MSYS_Shutdown();

#ifndef UTIL
  ShutdownSoundManager();
#endif

	DestroyEnglishTransTable( );    // has to go before ShutdownFontManager()
  ShutdownFontManager();

  ShutdownClockManager();   // must shutdown before VideoManager, 'cause it uses ghWindow

#ifdef SGP_VIDEO_DEBUGGING
	PerformVideoInfoDumpIntoFile( "SGPVideoShutdownDump.txt", FALSE );
#endif

	ShutdownVideoSurfaceManager();
  ShutdownVideoObjectManager();
  ShutdownVideoManager();

  ShutdownInputManager();
  ShutdownContainers();
  ShutdownFileManager();

#ifdef EXTREME_MEMORY_DEBUGGING
	DumpMemoryInfoIntoFile( "ExtremeMemoryDump.txt", FALSE );
#endif

  ShutdownMemoryManager();  // must go last (except for Debug), for MemDebugCounter to work right...

	//
  // Make sure we unregister the last remaining debug topic before shutting
  // down the debugging layer
  UnRegisterDebugTopic(TOPIC_SGP, "Standard Gaming Platform");

  ShutdownDebugManager();
}


// Finds the folder with the game data: the one with the program or the current one
static BOOLEAN FindGameDir(const char *pGameDir, const char *pUserDir)
{
	char *pBasePath;
	BOOLEAN fFound;

	if (pGameDir != NULL)
	{
		return(InitializeRealFiles(pGameDir, pUserDir));
	}

	pBasePath = SDL_GetBasePath();
	fFound = (pBasePath != NULL && InitializeRealFiles(pBasePath, pUserDir));
	SDL_free(pBasePath);
	return(fFound || InitializeRealFiles(".", pUserDir));
}


static void ShowUsage(void)
{
	puts( "Options:\n"
				"  --datadir <folder>  Folder of the original game, it contains the folder \"Data\"\n"
				"  --userdir <folder>  Folder for savegames and settings\n"
				"  --fullscreen        Use the whole screen\n"
				"  --window            Run in a window (default)\n"
				"  /NOSOUND            No sound and music\n"
				"  --version           Show the version of this port\n"
				"  --help              Show this text" );
}


int main(int argc, char **argv)
{
	const char *pGameDir = NULL;
	const char *pUserDir = NULL;
	char *pPrefPath = NULL;
	BOOLEAN fFound;
	int iArg;

	// The options of the original are collected in gzCommandLine
	for (iArg = 1; iArg < argc; iArg++)
	{
		if (strcmp(argv[iArg], "--datadir") == 0 && iArg + 1 < argc)
		{
			pGameDir = argv[++iArg];
		}
		else if (strcmp(argv[iArg], "--userdir") == 0 && iArg + 1 < argc)
		{
			pUserDir = argv[++iArg];
		}
		else if (strcmp(argv[iArg], "--fullscreen") == 0)
		{
			gfFullScreen = TRUE;
		}
		else if (strcmp(argv[iArg], "--window") == 0)
		{
			gfFullScreen = FALSE;
		}
		else if (strcmp(argv[iArg], "--help") == 0)
		{
			ShowUsage();
			return( 0 );
		}
		else if (strcmp(argv[iArg], "--version") == 0)
		{
#ifdef JA2DEMO
			puts("ja2-cealed demo " JA2_VERSION);
#else
			puts("ja2-cealed " JA2_VERSION);
#endif
			return( 0 );
		}
		else
		{
			size_t uiLen = strlen(gzCommandLine);
			SGPsprintf(gzCommandLine + uiLen, sizeof(gzCommandLine) - uiLen, "%s%s", uiLen != 0 ? " " : "", argv[iArg]);
		}
	}

	if (pUserDir == NULL)
	{
#ifdef JA2DEMO
		pUserDir = pPrefPath = SDL_GetPrefPath("ja2-cealed", "demo");
#else
		pUserDir = pPrefPath = SDL_GetPrefPath("ja2-cealed", "full");
#endif
	}
	fFound = (pUserDir != NULL && FindGameDir(pGameDir, pUserDir));
	SDL_free(pPrefPath);
	if (!fFound)
	{
		ShowUsage();
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, APPLICATION_NAME, "Could not find the folder \"Data\" of the original game. Use --datadir <folder>.", NULL);
		return( 1 );
	}

	//Process the command line BEFORE initialization
	ProcessJa2CommandLineBeforeInitialization( gzCommandLine );

	// Mem Usage
	giStartMem = MemGetFree(  ) / 1024;

	// The window exists before the main loop starts
	gfApplicationActive = TRUE;

  // Inititialize the SGP
  if (InitializeStandardGamingPlatform() == FALSE)
  { // We failed to initialize the SGP
    return 0;
  }

#ifdef JA2
	#ifdef ENGLISH
		SetIntroType( INTRO_SPLASH );
	#endif
#endif

  gfProgramIsRunning = TRUE;

  FastDebugMsg("Running Game");

  // At this point the SGP is set up, which means all I/O, Memory, tools, etc... are available. All we need to do is 
  // attend to the gaming mechanics themselves
  while (gfProgramIsRunning)
  {
		UINT32 uiStartTime = GetTickCount();

		HandleMessages();
		if (!gfProgramIsRunning)
			break;

    GameLoop();        

		// After this frame, reset input given flag
	  gfSGPInputReceived  =  FALSE;			

		// Don't use all processor time if there was nothing to do
		if (GetTickCount() == uiStartTime)
			Sleep(1);
  }

  // This is the normal exit point
  FastDebugMsg("Exiting Game");

	// SGPExit() will be called next through the atexit() mechanism...  This way we correctly process both normal exits and
	// emergency aborts (such as those caused by a failed assertion).
	// Graphics drivers register their own atexit() functions, which run before ours, so shut down while they still work.
	SGPExit();

	return 0;
}



void SGPExit(void)
{
	static BOOLEAN fAlreadyExiting = FALSE;
	BOOLEAN fUnloadScreens = TRUE;


	// helps prevent heap crashes when multiple assertions occur and call us
	if ( fAlreadyExiting )
	{
		return;
	}

	fAlreadyExiting = TRUE;
	gfProgramIsRunning = FALSE;

// Wizardry only
#if !defined( JA2 ) && !defined( UTIL )
	if (gfGameInitialized)
	{
// ARM: if in DEBUG mode & we've ShutdownWithErrorBox, don't unload screens and release data structs to permit easier debugging
#ifdef _DEBUG
		if (gfIgnoreMessages)
		{
			fUnloadScreens = FALSE;
		}
#endif
		GameloopExit(fUnloadScreens);
	}
#endif

	ShutdownStandardGamingPlatform();
	if(strlen(gzErrorMsg))
  {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", gzErrorMsg, NULL);
  }
	SDL_Quit();

#ifndef JA2
	VideoDumpMemoryLeaks();
#endif

}



void ShutdownWithErrorBox(CHAR8 *pcMessage)
{
	strncpy(gzErrorMsg, pcMessage, 255);
	gzErrorMsg[255]='\0';
	gfIgnoreMessages=TRUE;

	SGPExit();
	exit(0);
}

#if !defined(JA2) && !defined(UTILS)

void ProcessCommandLine(CHAR8 *pCommandLine)
{
CHAR8 cSeparators[]="\t =";
CHAR8	*pCopy=NULL, *pToken;

	pCopy=(CHAR8 *)MemAlloc(strlen(pCommandLine) + 1);

	Assert(pCopy);
	if(!pCopy)
		return;

	memcpy(pCopy, pCommandLine, strlen(pCommandLine)+1);

	pToken=strtok(pCopy, cSeparators);
	while(pToken)													
	{
		if(!_strnicmp(pToken, "/NOSOUND", 8))
		{
			SoundEnableSound(FALSE);
		}
		else if(!_strnicmp(pToken, "/INSPECTOR", 10))
		{
			VideoInspectorEnable();
		}
		else if(!_strnicmp(pToken, "/VIDEOCFG", 9))
		{
			pToken=strtok(NULL, cSeparators);
			VideoSetConfigFile(pToken);
		}
		else if(!_strnicmp(pToken, "/LOAD", 5))
		{
			gfLoadAtStartup=TRUE;
		}
		else if(!_strnicmp(pToken, "/WINDOW", 7))
		{
			VideoFullScreen(FALSE);
		}
		else if(!_strnicmp(pToken, "/BC", 7))
		{
			gfUsingBoundsChecker = TRUE;
		}
		else if(!_strnicmp(pToken, "/CAPTURE", 7))
		{
			gfCapturingVideo = TRUE;
		}
		else if(!_strnicmp(pToken, "/NOOCT", 6))
		{
			NoOct();
		}
		else if(!_strnicmp(pToken, "/STRINGDATA", 11))
		{
			pToken=strtok(NULL, cSeparators);
			gzStringDataOverride = (CHAR8 *)MemAlloc(strlen(pToken) + 1);
			strcpy(gzStringDataOverride, pToken);
		}

		pToken=strtok(NULL, cSeparators);
	}

	MemFree(pCopy);
}

BOOLEAN RunSetup(void)
{
	if(!FileExists(VideoGetConfigFile()))
		_spawnl(_P_WAIT, "3DSetup.EXE", "3DSetup.EXE", VideoGetConfigFile(), NULL);

	return(FileExists(VideoGetConfigFile()));
}

#endif



void ProcessJa2CommandLineBeforeInitialization(CHAR8 *pCommandLine)
{
	CHAR8 cSeparators[]="\t =";
	CHAR8	*pCopy=NULL, *pToken;

	pCopy=(CHAR8 *)MemAlloc(strlen(pCommandLine) + 1);

	Assert(pCopy);
	if(!pCopy)
		return;

	memcpy(pCopy, pCommandLine, strlen(pCommandLine)+1);

	pToken=strtok(pCopy, cSeparators);
	while(pToken)													
	{
		//if its the NO SOUND option
		if(!_strnicmp(pToken, "/NOSOUND", 8))
		{
			//disable the sound
			SoundEnableSound(FALSE);
		}

		//get the next token
		pToken=strtok(NULL, cSeparators);
	}

	MemFree(pCopy);
}