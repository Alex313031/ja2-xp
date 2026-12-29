// Test driver for the game, loaded in front of SDL with LD_PRELOAD.
//
// - Time does not run by itself: each pass of the main loop takes a fixed time.
//   Tests run as fast as possible and always in the same way.
// - The game stops in DriverStop() after the wanted number of passes. The test
//   (game.py, inside gdb) sets a breakpoint there.
// - Mouse, keys and screenshots are functions for the test.
// - No window, sound card or message box is needed.

#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

#include <SDL.h>

#define SCREEN_W	640
#define SCREEN_H	480
#define PICTURE_TIME	5

// Passes of the main loop until the game stops, set by the test
int				giDriverFrames = 1;
// Milliseconds for one pass, without its picture
Uint32		guiDriverFrameTime = 20 - PICTURE_TIME;

static Uint32	guiTime = 1000;
static Uint16	gusScreen[ SCREEN_H ][ SCREEN_W ];
static int		giMouseX, giMouseY;
static int		giKeyMod;

static SDL_AudioSpec	gAudio;
static int		gfAudioOpen = 0;
static Uint32	guiAudioStart;
static Uint64	uiSamplesPlayed;
static Uint8	gubAudio[ 65536 ];

#define ORIGINAL( name )	static __typeof__( name ) *pOriginal; \
	if ( !pOriginal ) pOriginal = (__typeof__( name ) *)dlsym( RTLD_NEXT, #name )


void __attribute__(( noinline )) DriverStop( void )
{
	__asm__ volatile ( "" );
}

// --- Input, called by the test ---

void DriverMouse( int iX, int iY )
{
	SDL_Event Event;

	memset( &Event, 0, sizeof( Event ) );
	Event.type = SDL_MOUSEMOTION;
	Event.motion.x = giMouseX = iX;
	Event.motion.y = giMouseY = iY;
	SDL_PushEvent( &Event );
}

void DriverButton( int iButton, int fDown )
{
	SDL_Event Event;

	memset( &Event, 0, sizeof( Event ) );
	Event.type = fDown ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
	Event.button.button = (Uint8)iButton;
	Event.button.state = (Uint8)fDown;
	Event.button.clicks = 1;
	Event.button.x = giMouseX;
	Event.button.y = giMouseY;
	SDL_PushEvent( &Event );
}

// Keys have the names of SDL_GetKeyFromName(), for example "Left Alt"
int DriverKey( const char *pName, int fDown )
{
	SDL_Event Event;
	SDL_Keycode Key = SDL_GetKeyFromName( pName );
	int iMod = Key == SDLK_LCTRL ? KMOD_LCTRL : Key == SDLK_LALT ? KMOD_LALT : Key == SDLK_LSHIFT ? KMOD_LSHIFT : 0;

	if ( Key == SDLK_UNKNOWN )
		return 0;

	giKeyMod = fDown ? giKeyMod | iMod : giKeyMod & ~iMod;
	SDL_SetModState( giKeyMod );

	memset( &Event, 0, sizeof( Event ) );
	Event.type = fDown ? SDL_KEYDOWN : SDL_KEYUP;
	Event.key.state = (Uint8)fDown;
	Event.key.keysym.sym = Key;
	Event.key.keysym.scancode = SDL_GetScancodeFromKey( Key );
	Event.key.keysym.mod = (Uint16)giKeyMod;
	SDL_PushEvent( &Event );
	return 1;
}

int DriverScreenshot( const char *pFile )
{
	SDL_Surface *pSurface = SDL_CreateRGBSurfaceWithFormatFrom( gusScreen, SCREEN_W, SCREEN_H, 16, SCREEN_W * 2, SDL_PIXELFORMAT_RGB565 );
	int iResult = SDL_SaveBMP( pSurface, pFile );

	SDL_FreeSurface( pSurface );
	return iResult == 0;
}

// --- Replaced functions of SDL ---

// The sound callback gets exactly the time that passed in the game
static void PlayAudio( void )
{
	Uint64 uiWanted = ( guiTime - guiAudioStart ) * (Uint64)gAudio.freq / 1000;

	while ( gfAudioOpen && uiSamplesPlayed + gAudio.samples <= uiWanted )
	{
		gAudio.callback( gAudio.userdata, gubAudio, (int)gAudio.size );
		uiSamplesPlayed += gAudio.samples;
	}
}

int SDL_PollEvent( SDL_Event *pEvent )
{
	static int fNewFrame = 1;
	int iResult;
	ORIGINAL( SDL_PollEvent );

	if ( fNewFrame )
	{
		guiTime += guiDriverFrameTime;
		PlayAudio( );
		if ( --giDriverFrames <= 0 )
			DriverStop( );
	}
	iResult = pOriginal( pEvent );
	fNewFrame = !iResult;
	return iResult;
}

Uint32 SDL_GetTicks( void )
{
	static Uint32 uiCalls = 0;

	// Some loops wait for the clock, so it must not stand still completely
	if ( ++uiCalls % 2000 == 0 )
		guiTime++;
	return guiTime;
}

void SDL_Delay( Uint32 uiTime )
{
	guiTime += uiTime;
}

SDL_AudioDeviceID SDL_OpenAudioDevice( const char *pDevice, int fCapture, const SDL_AudioSpec *pWanted, SDL_AudioSpec *pGot, int iChanges )
{
	gAudio = *pWanted;
	gAudio.size = gAudio.samples * gAudio.channels * SDL_AUDIO_BITSIZE( gAudio.format ) / 8;
	if ( pGot )
		*pGot = gAudio;
	guiAudioStart = guiTime;
	uiSamplesPlayed = 0;
	gfAudioOpen = gAudio.size <= sizeof( gubAudio );
	return gfAudioOpen ? 2 : 0;
}

void SDL_CloseAudioDevice( SDL_AudioDeviceID Device )
{
	gfAudioOpen = 0;
}

void SDL_PauseAudioDevice( SDL_AudioDeviceID Device, int fPause )
{
}

void SDL_LockAudioDevice( SDL_AudioDeviceID Device )
{
}

void SDL_UnlockAudioDevice( SDL_AudioDeviceID Device )
{
}

// The picture is only kept for screenshots. Showing it would wait for the monitor
int SDL_UpdateTexture( SDL_Texture *pTexture, const SDL_Rect *pRect, const void *pPixels, int iPitch )
{
	SDL_Rect Rect = { 0, 0, SCREEN_W, SCREEN_H };
	int iRow;

	if ( pRect )
		Rect = *pRect;
	for ( iRow = 0; iRow < Rect.h; iRow++ )
		memcpy( &gusScreen[ Rect.y + iRow ][ Rect.x ], (const char *)pPixels + iRow * iPitch, Rect.w * 2 );
	return 0;
}

int SDL_RenderClear( SDL_Renderer *pRenderer )
{
	return 0;
}

int SDL_RenderCopy( SDL_Renderer *pRenderer, SDL_Texture *pTexture, const SDL_Rect *pFrom, const SDL_Rect *pTo )
{
	return 0;
}

// Some screens are animated in loops of their own, so each picture takes time
void SDL_RenderPresent( SDL_Renderer *pRenderer )
{
	guiTime += PICTURE_TIME;
}

int SDL_ShowSimpleMessageBox( Uint32 uiFlags, const char *pTitle, const char *pText, SDL_Window *pWindow )
{
	fprintf( stderr, "MESSAGEBOX: %s: %s\n", pTitle, pText );
	return 0;
}
