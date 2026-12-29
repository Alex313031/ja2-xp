#ifdef JA2_PRECOMPILED_HEADERS
	#include "JA2_SGP_ALL.H"
#elif defined( WIZ8_PRECOMPILED_HEADERS )
	#include "WIZ8 SGP ALL.H"
#else
	#include "Types.h"
	#include <stdio.h>
	#include <string.h>
	#include "DEBUG.H"
	#include "input.h"
	#include "MemMan.h"
	#include "english.h"
	#if defined( JA2 ) || defined( UTIL )
		#include "video.h"
	#else
		#include "video2.h"
	#endif
	#include "local.h"
#endif

#include <SDL.h>


// Make sure to refer to the translation table which is within one of the following files (depending
// on the language used). ENGLISH.C, JAPANESE.C, FRENCH.C, GERMAN.C, SPANISH.C, etc...

extern UINT16 gsKeyTranslationTable[1024];

extern BOOLEAN gfApplicationActive;

// The gfKeyState table is used to track which of the keys is up or down at any one time. This is used while polling
// the interface.

BOOLEAN   gfKeyState[256];			// TRUE = Pressed, FALSE = Not Pressed
BOOLEAN   fCursorWasClipped = FALSE;
RECT      gCursorClipRect = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };		// Always valid, right and bottom are outside



// The gsKeyTranslationTables basically translates scan codes to our own key value table. Please note that the table is 2 bytes
// wide per entry. This will be used since we will use 2 byte characters for translation purposes.

UINT16   gfShiftState;					// TRUE = Pressed, FALSE = Not Pressed
UINT16   gfAltState;						// TRUE = Pressed, FALSE = Not Pressed
UINT16   gfCtrlState;						// TRUE = Pressed, FALSE = Not Pressed

// These data structure are used to track the mouse while polling

BOOLEAN   gfTrackDblClick;
UINT32    guiDoubleClkDelay;		// Current delay in milliseconds for a delay
UINT32		guiSingleClickTimer;
UINT32		guiRecordedWParam;
UINT32		guiRecordedLParam;
UINT16		gusRecordedKeyState;
BOOLEAN		gfRecordedLeftButtonUp;

UINT32		guiLeftButtonRepeatTimer;
UINT32		guiRightButtonRepeatTimer;

BOOLEAN   gfTrackMousePos;			// TRUE = queue mouse movement events, FALSE = don't
BOOLEAN   gfLeftButtonState;		// TRUE = Pressed, FALSE = Not Pressed
BOOLEAN   gfRightButtonState;		// TRUE = Pressed, FALSE = Not Pressed
UINT16    gusMouseXPos;					// X position of the mouse on screen
UINT16    gusMouseYPos;					// y position of the mouse on screen

// The queue structures are used to track input events using queued events

InputAtom gEventQueue[256];
UINT16    gusQueueCount;
UINT16    gusHeadIndex;
UINT16    gusTailIndex;

// ATE: Added to signal if we have had input this frame - cleared by the SGP main loop
BOOLEAN		gfSGPInputReceived = FALSE;

// If the following pointer is non NULL then input characters are redirected to
// the related string

BOOLEAN      gfCurrentStringInputState;
StringInput *gpCurrentStringDescriptor;

// Local function headers

void    QueueEvent(UINT16 ubInputEvent, UINT32 usParam, UINT32 uiParam);
void    RedirectToString(UINT16 uiInputCharacter);
void		HandleSingleClicksAndButtonRepeats( void );
void		AdjustMouseForWindowOrigin(void);

// Virtual key codes of Windows, they are the index of gsKeyTranslationTable. The
// keys for letters and digits have the code of the ASCII character.
typedef struct
{
	SDL_Keycode	Key;
	UINT8				ubVirtualKey;
} KEYCODE;

static const KEYCODE gKeyCodes[] =
{
	{ SDLK_BACKSPACE,			8 },
	{ SDLK_TAB,						9 },
	{ SDLK_RETURN,				13 },
	{ SDLK_KP_ENTER,			13 },
	{ SDLK_LSHIFT,				16 },
	{ SDLK_RSHIFT,				16 },
	{ SDLK_LCTRL,					17 },
	{ SDLK_RCTRL,					17 },
	{ SDLK_LALT,					18 },
	{ SDLK_RALT,					18 },
	{ SDLK_PAUSE,					19 },
	{ SDLK_CAPSLOCK,			20 },
	{ SDLK_ESCAPE,				27 },
	{ SDLK_SPACE,					32 },
	{ SDLK_PRINTSCREEN,		44 },
	{ SDLK_KP_MULTIPLY,		106 },
	{ SDLK_KP_PLUS,				107 },
	{ SDLK_KP_MINUS,			109 },
	{ SDLK_KP_DIVIDE,			111 },
	{ SDLK_NUMLOCKCLEAR,	144 },
	{ SDLK_SCROLLLOCK,		145 },
	{ SDLK_SEMICOLON,			186 },
	{ SDLK_EQUALS,				187 },
	{ SDLK_PLUS,					187 },
	{ SDLK_COMMA,					188 },
	{ SDLK_MINUS,					189 },
	{ SDLK_PERIOD,				190 },
	{ SDLK_SLASH,					191 },
	{ SDLK_HASH,					191 },
	{ SDLK_BACKQUOTE,			192 },
	{ SDLK_LEFTBRACKET,		219 },
	{ SDLK_BACKSLASH,			220 },
	{ SDLK_RIGHTBRACKET,	221 },
	{ SDLK_QUOTE,					222 },
};

// Keys which exist in the center of the keyboard and on the numeric keypad.
// KeyChange() tells them apart by the scan code of the PC keyboard.
typedef struct
{
	SDL_Scancode	Center;
	SDL_Scancode	Numpad;
	UINT8					ubVirtualKey;				// Center key, and numpad key without num lock
	UINT8					ubNumLockKey;				// Numpad key with num lock
	UINT8					ubScanCode;
} NUMPADKEY;

static const NUMPADKEY gNumpadKeys[] =
{
	{ SDL_SCANCODE_INSERT,		SDL_SCANCODE_KP_0,			45,	96,		82 },
	{ SDL_SCANCODE_DELETE,		SDL_SCANCODE_KP_PERIOD,	46,	110,	83 },
	{ SDL_SCANCODE_END,				SDL_SCANCODE_KP_1,			35,	97,		79 },
	{ SDL_SCANCODE_DOWN,			SDL_SCANCODE_KP_2,			40,	98,		80 },
	{ SDL_SCANCODE_PAGEDOWN,	SDL_SCANCODE_KP_3,			34,	99,		81 },
	{ SDL_SCANCODE_LEFT,			SDL_SCANCODE_KP_4,			37,	100,	75 },
	{ SDL_SCANCODE_UNKNOWN,		SDL_SCANCODE_KP_5,			12,	101,	76 },
	{ SDL_SCANCODE_RIGHT,			SDL_SCANCODE_KP_6,			39,	102,	77 },
	{ SDL_SCANCODE_HOME,			SDL_SCANCODE_KP_7,			36,	103,	71 },
	{ SDL_SCANCODE_UP,				SDL_SCANCODE_KP_8,			38,	104,	72 },
	{ SDL_SCANCODE_PAGEUP,		SDL_SCANCODE_KP_9,			33,	105,	73 },
};


// Translates a key to the values Windows passes for it. Returns FALSE if the
// game has no use for the key.
static BOOLEAN TranslateKey(const SDL_Keysym *pKey, UINT32 *puiVirtualKey, UINT32 *puiParam)
{
	UINT32 uiLoop;

	*puiParam = 0;

	for ( uiLoop = 0; uiLoop < lengthof( gNumpadKeys ); uiLoop++ )
	{
		if ( pKey->scancode == SDL_SCANCODE_UNKNOWN )
			break;
		if ( pKey->scancode == gNumpadKeys[ uiLoop ].Center )
		{
			*puiVirtualKey = gNumpadKeys[ uiLoop ].ubVirtualKey;
			*puiParam = ( (UINT32)gNumpadKeys[ uiLoop ].ubScanCode << 16 ) | EXT_CODE_MASK;
			return( TRUE );
		}
		if ( pKey->scancode == gNumpadKeys[ uiLoop ].Numpad )
		{
			*puiVirtualKey = ( pKey->mod & KMOD_NUM ) ? gNumpadKeys[ uiLoop ].ubNumLockKey : gNumpadKeys[ uiLoop ].ubVirtualKey;
			*puiParam = (UINT32)gNumpadKeys[ uiLoop ].ubScanCode << 16;
			return( TRUE );
		}
	}

	if ( pKey->sym >= SDLK_a && pKey->sym <= SDLK_z )
	{
		*puiVirtualKey = 'A' + ( pKey->sym - SDLK_a );
		return( TRUE );
	}

	// By position, as some keyboards need shift for the digits
	if ( pKey->scancode >= SDL_SCANCODE_1 && pKey->scancode <= SDL_SCANCODE_0 )
	{
		*puiVirtualKey = '0' + ( pKey->scancode - SDL_SCANCODE_1 + 1 ) % 10;
		return( TRUE );
	}

	if ( pKey->sym >= SDLK_F1 && pKey->sym <= SDLK_F12 )
	{
		*puiVirtualKey = 112 + ( pKey->sym - SDLK_F1 );
		return( TRUE );
	}

	for ( uiLoop = 0; uiLoop < lengthof( gKeyCodes ); uiLoop++ )
	{
		if ( pKey->sym == gKeyCodes[ uiLoop ].Key )
		{
			*puiVirtualKey = gKeyCodes[ uiLoop ].ubVirtualKey;
			return( TRUE );
		}
	}
	return( FALSE );
}


// Sets the mouse position, restricted to the current region
static void SetMousePos(INT32 iX, INT32 iY)
{
	gusMouseXPos = (UINT16)max( gCursorClipRect.left, min( gCursorClipRect.right - 1, iX ) );
	gusMouseYPos = (UINT16)max( gCursorClipRect.top, min( gCursorClipRect.bottom - 1, iY ) );
}


// Sets the mouse position from an SDL event. The mouse of the system is moved
// back if it has left the current region.
static void UpdateMousePos(INT32 iX, INT32 iY)
{
	SetMousePos( iX, iY );

	if ( fCursorWasClipped && ( iX != gusMouseXPos || iY != gusMouseYPos ) )
		MoveSystemMouse( gusMouseXPos, gusMouseYPos );
}


void HandleInputEvent(const SDL_Event *pEvent)
{
	UINT32 uiVirtualKey;
	UINT32 uiParam;
	BOOLEAN fDown;

	switch( pEvent->type )
	{
		case SDL_KEYDOWN:
			if ( TranslateKey( &pEvent->key.keysym, &uiVirtualKey, &uiParam ) )
				KeyDown( uiVirtualKey, uiParam );
			gfSGPInputReceived =  TRUE;
			break;

		case SDL_KEYUP:
			if ( TranslateKey( &pEvent->key.keysym, &uiVirtualKey, &uiParam ) )
				KeyUp( uiVirtualKey, uiParam );
			break;

		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
			// Update the current mouse position
			UpdateMousePos( pEvent->button.x, pEvent->button.y );
			uiParam = ( (UINT32)gusMouseYPos << 16 ) | gusMouseXPos;
			fDown = ( pEvent->type == SDL_MOUSEBUTTONDOWN );
			// Update the button state and trigger an input event
			if ( pEvent->button.button == SDL_BUTTON_LEFT )
			{
				gfLeftButtonState = fDown;
				QueueEvent( (UINT16)( fDown ? LEFT_BUTTON_DOWN : LEFT_BUTTON_UP ), 0, uiParam );
			}
			else if ( pEvent->button.button == SDL_BUTTON_RIGHT )
			{
				gfRightButtonState = fDown;
				QueueEvent( (UINT16)( fDown ? RIGHT_BUTTON_DOWN : RIGHT_BUTTON_UP ), 0, uiParam );
			}
			//Set that we have input
			gfSGPInputReceived =  TRUE;
			break;

		case SDL_MOUSEMOTION:
			// Update the current mouse position
			UpdateMousePos( pEvent->motion.x, pEvent->motion.y );
			// Trigger an input event
			if ( gfTrackMousePos == TRUE )
			{
				QueueEvent( MOUSE_POS, 0, ( (UINT32)gusMouseYPos << 16 ) | gusMouseXPos );
			}
			//Set that we have input
			gfSGPInputReceived =  TRUE;
			break;

		case SDL_MOUSEWHEEL:
			// The same values as in WM_MOUSEWHEEL, see GetMouseWheelDeltaValue()
			if ( pEvent->wheel.y != 0 )
			{
				QueueEvent( MOUSE_WHEEL, (UINT32)( pEvent->wheel.y * WHEEL_DELTA ) << 16, ( (UINT32)gusMouseYPos << 16 ) | gusMouseXPos );
			}
			break;
	}
}


void GetCursorPos(POINT *pMousePos)
{
	pMousePos->x = gusMouseXPos;
	pMousePos->y = gusMouseYPos;
}

BOOLEAN InitializeInputManager(void)
{
  // Link to debugger
  RegisterDebugTopic(TOPIC_INPUT, "Input Manager");
  // Initialize the gfKeyState table to FALSE everywhere
  memset(gfKeyState, FALSE, 256);
  // Initialize the Event Queue
  gusQueueCount = 0;
  gusHeadIndex  = 0;
  gusTailIndex  = 0;
  // By default, we will not queue mousemove events
  gfTrackMousePos = FALSE;
  // Initialize other variables
  gfShiftState = FALSE;
  gfAltState   = FALSE;
  gfCtrlState  = FALSE;
  // Initialize variables pertaining to DOUBLE CLIK stuff
  gfTrackDblClick = TRUE;
  guiDoubleClkDelay = DBL_CLK_TIME;
  guiSingleClickTimer = 0;
  gfRecordedLeftButtonUp = FALSE;
  // Initialize variables pertaining to the button states
  gfLeftButtonState  = FALSE;
  gfRightButtonState = FALSE;
  // Initialize variables pertaining to the repeat mechanism
  guiLeftButtonRepeatTimer = 0;
	guiRightButtonRepeatTimer = 0;
  // Set the mouse to the center of the screen
  gusMouseXPos = 320;
  gusMouseYPos = 240;
  // Initialize the string input mechanism
  gfCurrentStringInputState = FALSE;
  gpCurrentStringDescriptor = NULL;
  return TRUE;
}

void ShutdownInputManager(void)
{ // There's very little to do when shutting down the input manager.
  UnRegisterDebugTopic(TOPIC_INPUT, "Input Manager");
}

void QueuePureEvent(UINT16 ubInputEvent, UINT32 usParam, UINT32 uiParam)
{
  UINT32 uiTimer;
  UINT16 usKeyState;

  uiTimer = GetTickCount();
  usKeyState = gfShiftState | gfCtrlState | gfAltState;

  // Can we queue up one more event, if not, the event is lost forever
  if (gusQueueCount == 256)
  { // No more queue space
    return;
  }

  // Okey Dokey, we can queue up the event, so we do it
  gEventQueue[gusTailIndex].uiTimeStamp = uiTimer;
  gEventQueue[gusTailIndex].usKeyState = usKeyState;
  gEventQueue[gusTailIndex].usEvent = ubInputEvent;
  gEventQueue[gusTailIndex].usParam = usParam;
  gEventQueue[gusTailIndex].uiParam = uiParam;

  // Increment the number of items on the input queue
  gusQueueCount++;

  // Increment the gusTailIndex pointer
  if (gusTailIndex == 255)
  { // The gusTailIndex is about to wrap around the queue ring
    gusTailIndex = 0;
  }
  else
  { // We simply increment the gusTailIndex
    gusTailIndex++;
  }
}

void QueueEvent(UINT16 ubInputEvent, UINT32 usParam, UINT32 uiParam)
{
  UINT32 uiTimer;
  UINT16 usKeyState;

  uiTimer = GetTickCount();
  usKeyState = gfShiftState | gfCtrlState | gfAltState;

  // Can we queue up one more event, if not, the event is lost forever
  if (gusQueueCount == 256)
  { // No more queue space
    return;
  }

  if (ubInputEvent == LEFT_BUTTON_DOWN)
  {
    guiLeftButtonRepeatTimer = uiTimer + BUTTON_REPEAT_TIMEOUT;
  }

  if (ubInputEvent == RIGHT_BUTTON_DOWN)
  {
    guiRightButtonRepeatTimer = uiTimer + BUTTON_REPEAT_TIMEOUT;
  }

  if (ubInputEvent == LEFT_BUTTON_UP)
  {
    guiLeftButtonRepeatTimer = 0;
  }

  if (ubInputEvent == RIGHT_BUTTON_UP)
  {
    guiRightButtonRepeatTimer = 0;
  }

  if ( (ubInputEvent == LEFT_BUTTON_UP) )
  {
		// Do we have a double click
		if ( ( uiTimer - guiSingleClickTimer ) < DBL_CLK_TIME )
		{
				guiSingleClickTimer = 0;

				// Add a button up first...
				gEventQueue[gusTailIndex].uiTimeStamp = uiTimer;
				gEventQueue[gusTailIndex].usKeyState = gusRecordedKeyState;
				gEventQueue[gusTailIndex].usEvent = LEFT_BUTTON_UP;
				gEventQueue[gusTailIndex].usParam = usParam;
				gEventQueue[gusTailIndex].uiParam = uiParam;

				// Increment the number of items on the input queue
				gusQueueCount++;

				// Increment the gusTailIndex pointer
				if (gusTailIndex == 255)
				{ // The gusTailIndex is about to wrap around the queue ring
					gusTailIndex = 0;
				}
				else
				{ // We simply increment the gusTailIndex
					gusTailIndex++;
				}


				// Now do double click
				gEventQueue[gusTailIndex].uiTimeStamp = uiTimer;
				gEventQueue[gusTailIndex].usKeyState = gusRecordedKeyState ;
				gEventQueue[gusTailIndex].usEvent = LEFT_BUTTON_DBL_CLK;
				gEventQueue[gusTailIndex].usParam = usParam;
				gEventQueue[gusTailIndex].uiParam = uiParam;

				// Increment the number of items on the input queue
				gusQueueCount++;

				// Increment the gusTailIndex pointer
				if (gusTailIndex == 255)
				{ // The gusTailIndex is about to wrap around the queue ring
					gusTailIndex = 0;
				}
				else
				{ // We simply increment the gusTailIndex
					gusTailIndex++;
				}

				return;
		}
		else
		{
			// Save time
			guiSingleClickTimer = uiTimer;
		}
  }

  // Okey Dokey, we can queue up the event, so we do it
  gEventQueue[gusTailIndex].uiTimeStamp = uiTimer;
  gEventQueue[gusTailIndex].usKeyState = usKeyState;
  gEventQueue[gusTailIndex].usEvent = ubInputEvent;
  gEventQueue[gusTailIndex].usParam = usParam;
  gEventQueue[gusTailIndex].uiParam = uiParam;

  // Increment the number of items on the input queue
  gusQueueCount++;

  // Increment the gusTailIndex pointer
  if (gusTailIndex == 255)
  { // The gusTailIndex is about to wrap around the queue ring
    gusTailIndex = 0;
  }
  else
  { // We simply increment the gusTailIndex
    gusTailIndex++;
  }
}

BOOLEAN DequeueSpecificEvent(InputAtom *Event, UINT32 uiMaskFlags )
{
  // Is there an event to dequeue
  if (gusQueueCount > 0)
  {
		memcpy( Event, &( gEventQueue[gusHeadIndex] ), sizeof( InputAtom ) );

		// Check if it has the masks!
		if ( ( Event->usEvent & uiMaskFlags ) )
		{
			return( DequeueEvent( Event) );
		}
	}

	return( FALSE );
}

BOOLEAN DequeueEvent(InputAtom *Event)
{
	HandleSingleClicksAndButtonRepeats( );

  // Is there an event to dequeue
  if (gusQueueCount > 0)
  {
		// We have an event, so we dequeue it
		memcpy( Event, &( gEventQueue[gusHeadIndex] ), sizeof( InputAtom ) );

		if (gusHeadIndex == 255)
		{
			gusHeadIndex = 0;
		}
		else
		{
			gusHeadIndex++;
		}

		// Decrement the number of items on the input queue
		gusQueueCount--;

		// dequeued an event, return TRUE
		return TRUE;
  }
	else
	{
		// No events to dequeue, return FALSE
		return FALSE;
	}
}

void KeyChange(UINT32 usParam, UINT32 uiParam, UINT8 ufKeyState)
{
  UINT32 ubKey;
  UINT16 ubChar;
  POINT  MousePos;
  UINT32 uiTmpLParam;

  if ((usParam >= 96)&&(usParam <= 110))
  { // Well this could be a NUMPAD character imitating the center console characters (when NUMLOCK is OFF). Well we
    // gotta find out what was pressed and translate it to the actual physical key (i.e. if we think that HOME was
    // pressed but NUM_7 was pressed, the we translate the key into NUM_7
    switch(usParam)
    { case 96 // NUM_0
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 82)
        { // Well its the NUM_9 key and not actually the PGUP key
          ubKey = 223;
        }
        else
        { // NOP, its the PGUP key all right
          ubKey = usParam;
        }
        break;
      case 110 // NUM_PERIOD
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 83)
        { // Well its the NUM_3 key and not actually the PGDN key
          ubKey = 224;
        }
        else
        { // NOP, its the PGDN key all right
          ubKey = usParam;
        }
        break;
      case 97 // NUM_1
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 79)
        { // Well its the NUM_1 key and not actually the END key
          ubKey = 225;
        }
        else
        { // NOP, its the END key all right
          ubKey = usParam;
        }
        break;
      case 98 // NUM_2
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 80)
        { // Well its the NUM_7 key and not actually the HOME key
          ubKey = 226;
        }
        else
        { // NOP, its the HOME key all right
          ubKey = usParam;
        }
        break;
      case 99 // NUM_3
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 81)
        { // Well its the NUM_4 key and not actually the LARROW key
          ubKey = 227;
        }
        else
        { // NOP, it's the LARROW key all right
          ubKey = usParam;
        }
        break;
      case 100 // NUM_4
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 75)
        { // Well its the NUM_8 key and not actually the UPARROW key
          ubKey = 228;
        }
        else
        { // NOP, it's the UPARROW key all right
          ubKey = usParam;
        }
        break;
      case 101 // NUM_5
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 76)
        { // Well its the NUM_6 key and not actually the RARROW key
          ubKey = 229;
        }
        else
        { // NOP, it's the RARROW key all right
          ubKey = usParam;
        }
        break;
      case 102 // NUM_6
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 77)
        { // Well its the NUM_2 key and not actually the DNARROW key
          ubKey = 230;
        }
        else
        { // NOP, it's the DNARROW key all right
          ubKey = usParam;
        }
        break;
      case 103 // NUM_7
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 71)
        { // Well its the NUM_0 key and not actually the INSERT key
          ubKey = 231;
        }
        else
        { // NOP, it's the INSERT key all right
          ubKey = usParam;
        }
        break;
      case 104 // NUM_8
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 72)
        { // Well its the NUM_PERIOD key and not actually the DELETE key
          ubKey = 232;
        }
        else
        { // NOP, it's the DELETE key all right
          ubKey = usParam;
        }
        break;
      case 105 // NUM_9
      : if (((uiParam & SCAN_CODE_MASK) >> 16) == 73)
        { // Well its the NUM_PERIOD key and not actually the DELETE key
          ubKey = 233;
        }
        else
        { // NOP, it's the DELETE key all right
          ubKey = usParam;
        }
        break;
      default
      : ubKey = usParam;
        break;
    }
  }
  else
  {
    if ((usParam >= 33)&&(usParam <= 46))
    { // Well this could be a NUMPAD character imitating the center console characters (when NUMLOCK is OFF). Well we
      // gotta find out what was pressed and translate it to the actual physical key (i.e. if we think that HOME was
      // pressed but NUM_7 was pressed, the we translate the key into NUM_7
      switch(usParam)
      { case 45 // NUM_0
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 82)
          { // Is it the NUM_0 key or the INSERT key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the INSERT key
              ubKey = 245;
            }
            else
            { // Is the NUM_0 key with NUM lock off
              ubKey = 234;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        case 46 // NUM_PERIOD
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 83)
          { // Is it the NUM_PERIOD key or the DEL key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the DELETE key
              ubKey = 246;
            }
            else
            { // Is the NUM_PERIOD key with NUM lock off
              ubKey = 235;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        case 35 // NUM_1
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 79)
          { // Is it the NUM_1 key or the END key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the END key
              ubKey = 247;
            }
            else
            { // Is the NUM_1 key with NUM lock off
              ubKey = 236;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        case 40 // NUM_2
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 80)
          { // Is it the NUM_2 key or the DOWN key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the DOWN key
              ubKey = 248;
            }
            else
            { // Is the NUM_2 key with NUM lock off
              ubKey = 237;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        case 34 // NUM_3
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 81)
          { // Is it the NUM_3 key or the PGDN key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the PGDN key
              ubKey = 249;
            }
            else
            { // Is the NUM_3 key with NUM lock off
              ubKey = 238;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        case 37 // NUM_4
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 75)
          { // Is it the NUM_4 key or the LEFT key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the LEFT key
              ubKey = 250;
            }
            else
            { // Is the NUM_4 key with NUM lock off
              ubKey = 239;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        case 39 // NUM_6
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 77)
          { // Is it the NUM_6 key or the RIGHT key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the RIGHT key
              ubKey = 251;
            }
            else
            { // Is the NUM_6 key with NUM lock off
              ubKey = 241;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        case 36 // NUM_7
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 71)
          { // Is it the NUM_7 key or the HOME key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the HOME key
              ubKey = 252;
            }
            else
            { // Is the NUM_7 key with NUM lock off
              ubKey = 242;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        case 38 // NUM_8
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 72)
          { // Is it the NUM_8 key or the UP key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the UP key
              ubKey = 253;
            }
            else
            { // Is the NUM_8 key with NUM lock off
              ubKey = 243;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        case 33 // NUM_9
        : if (((uiParam & SCAN_CODE_MASK) >> 16) == 73)
          { // Is it the NUM_9 key or the PGUP key
            if (((uiParam & EXT_CODE_MASK) >> 17) != 0)
            { // It's the PGUP key
              ubKey = 254;
            }
            else
            { // Is the NUM_9 key with NUM lock off
              ubKey = 244;
            }
          }
          else
          {
            ubKey = usParam;
          }
          break;
        default
        : ubKey = usParam;
          break;
      }
    }
    else
    {
      if (usParam == 12)
      { // NUM_5 with NUM_LOCK off
        ubKey = 240;
      }
      else
      { // Normal key
        ubKey = usParam;
      }
    }
  }

	// Find ucChar by translating ubKey using the gsKeyTranslationTable. If the SHIFT, ALT or CTRL key are down, then
  // the index into the translation table us changed from ubKey to ubKey+256, ubKey+512 and ubKey+768 respectively
  if (gfShiftState == TRUE)
  { // SHIFT is pressed, hence we add 256 to ubKey before translation to ubChar
    ubChar = gsKeyTranslationTable[ubKey+256];
  }
  else
  {
		//
		// Even though gfAltState is checked as if it was a BOOLEAN, it really contains 0x02, which
		// is NOT == to true.  This is broken, however to fix it would break Ja2 and Wizardry.
		// The same thing goes for gfCtrlState and gfShiftState, howver gfShiftState is assigned 0x01 which IS == to TRUE.
		// Just something i found, and thought u should know about.  DF.
		//

    if( gfAltState == TRUE )
    { // ALT is pressed, hence ubKey is multiplied by 3 before translation to ubChar
      ubChar = gsKeyTranslationTable[ubKey+512];
    }
    else
    {
      if (gfCtrlState == TRUE)
      { // CTRL is pressed, hence ubKey is multiplied by 4 before translation to ubChar
        ubChar = gsKeyTranslationTable[ubKey+768];
      }
      else
      { // None of the SHIFT, ALT or CTRL are pressed hence we have a default translation of ubKey
        ubChar = gsKeyTranslationTable[ubKey];
      }
    }
  }

  GetCursorPos(&MousePos);
  uiTmpLParam = ((MousePos.y << 16) & 0xffff0000) | (MousePos.x & 0x0000ffff);

  if (ufKeyState == TRUE)
  { // Key has been PRESSED
    // Find out if the key is already pressed and if not, queue an event and update the gfKeyState array
    if (gfKeyState[ubKey] == FALSE)
    { // Well the key has just been pressed, therefore we queue up and event and update the gsKeyState
      if (gfCurrentStringInputState == FALSE)
      {
        // There is no string input going on right now, so we queue up the event
        gfKeyState[ubKey] = TRUE;
        QueueEvent(KEY_DOWN, ubChar, uiTmpLParam);
			}
      else
      { // There is a current input string which will capture this event
        RedirectToString(ubChar);
        DbgMessage(TOPIC_INPUT, DBG_LEVEL_0, String("Pressed character %d (%d)", ubChar, ubKey));
      }
    }
    else
    { // Well the key gets repeated
      if (gfCurrentStringInputState == FALSE)
      { // There is no string input going on right now, so we queue up the event
        QueueEvent(KEY_REPEAT, ubChar, uiTmpLParam);
      }
      else
      { // There is a current input string which will capture this event
        RedirectToString(ubChar);
      }
    }
  }
  else
  { // Key has been RELEASED
    // Find out if the key is already pressed and if so, queue an event and update the gfKeyState array
    if (gfKeyState[ubKey] == TRUE)
    { // Well the key has just been pressed, therefore we queue up and event and update the gsKeyState
      gfKeyState[ubKey] = FALSE;
      QueueEvent(KEY_UP, ubChar, uiTmpLParam);
    }
  }
}

void KeyDown(UINT32 usParam, UINT32 uiParam)
{ // Are we PRESSING down one of SHIFT, ALT or CTRL ???
  if (usParam == 16)
  { // SHIFT key is PRESSED
    gfShiftState = SHIFT_DOWN;
    gfKeyState[16] = TRUE;
  }
  else
  {
    if (usParam == 17)
    { // CTRL key is PRESSED
      gfCtrlState = CTRL_DOWN;
      gfKeyState[17] = TRUE;
    }
    else
    {
      if (usParam == 18)
      { // ALT key is pressed
        gfAltState = ALT_DOWN;
        gfKeyState[18] = TRUE;
      }
      else
      {
        if (usParam == SNAPSHOT)
        {
          //PrintScreen();
					// DB Done in the KeyUp function
					// this used to be keyed to SCRL_LOCK
					// which I believe Luis gave the wrong value
        }
        else
        {
          // No special keys have been pressed
          // Call KeyChange() and pass TRUE to indicate key has been PRESSED and not RELEASED
          KeyChange(usParam, uiParam, TRUE);
        }
      }
    }
  }
}

void KeyUp(UINT32 usParam, UINT32 uiParam)
{ // Are we RELEASING one of SHIFT, ALT or CTRL ???
  if (usParam == 16)
  { // SHIFT key is RELEASED
    gfShiftState = FALSE;
    gfKeyState[16] = FALSE;
  }
  else
  {
    if (usParam == 17)
    { // CTRL key is RELEASED
      gfCtrlState = FALSE;
      gfKeyState[17] = FALSE;
    }
    else
    {
      if (usParam == 18)
      { // ALT key is RELEASED
        gfAltState = FALSE;
        gfKeyState[18] = FALSE;
      }
      else
      {
        if (usParam == SNAPSHOT)
        {
					// DB this used to be keyed to SCRL_LOCK
					// which I believe Luis gave the wrong value
					//#ifndef JA2
					if (_KeyDown(CTRL))
						VideoCaptureToggle();
					else
					//#endif
						PrintScreen();
        }
        else
        {
					// No special keys have been pressed
					// Call KeyChange() and pass FALSE to indicate key has been PRESSED and not RELEASED
					KeyChange(usParam, uiParam, FALSE);
        }
      }
    }
  }
}

void EnableDoubleClk(void)
{
	// Obsolete
}

void DisableDoubleClk(void)
{
	// Obsolete
}

void GetMousePos(SGPPoint *Point)
{
  POINT MousePos;

  GetCursorPos(&MousePos);

  Point->iX = (UINT32) MousePos.x;
  Point->iY = (UINT32) MousePos.y;

  return;
}

// These functions will be used for string input

// Since all string input will have to be handle by reentrant capable functions (since we must attend
// to windows messaging as well as network traffic related issues), whenever there is ongoing string input
// going on, we must use InitStringInput() and HandleStringInput() to get the job done. HandleStringInput()
// will return TRUE as long as the string input is going on, and FALSE when its done
//
// During string input, all keyboard are rerouted to the string and hence are not queued up on the
// event queue or registered in the state table. Also note that several string inputs can occur
// at the same time. Use the SetStringFocus() function to manager the focus for multiple
// string inputs

StringInput *InitStringInput(UINT16 *pInputString, UINT16 usLength, UINT16 *pFilter)
{
  StringInput *pStringDescriptor;

  if ((pStringDescriptor = MemAlloc(sizeof(StringInput))) == NULL)
  {
    //
    // Hum we failed to allocate memory for the string descriptor
    //

    DbgMessage(TOPIC_INPUT, DBG_LEVEL_1, "Failed to allocate memory for string descriptor");
    return NULL;
  }
  else
  {
    if ((pStringDescriptor->pOriginalString = MemAlloc(usLength * 2)) == NULL)
    {
      //
      // free up structure before aborting
      //

      MemFree(pStringDescriptor);
      DbgMessage(TOPIC_INPUT, DBG_LEVEL_1, "Failed to allocate memory for string duplicate");
      return NULL;
    }

    memcpy(pStringDescriptor->pOriginalString, pInputString, usLength * 2);

    pStringDescriptor->pString = pInputString;
    pStringDescriptor->pFilter = pFilter;
    pStringDescriptor->usMaxStringLength = usLength;
    pStringDescriptor->usStringOffset = 0;
    pStringDescriptor->usCurrentStringLength = 0;
    while ((pStringDescriptor->usStringOffset < pStringDescriptor->usMaxStringLength)&&(*(pStringDescriptor->pString + pStringDescriptor->usStringOffset) != 0))
    {
      //
      // Find the last character in the string
      //

      pStringDescriptor->usStringOffset++;
      pStringDescriptor->usCurrentStringLength++;
    }

    if (pStringDescriptor->usStringOffset == pStringDescriptor->usMaxStringLength)
    {
      //
      // Hum the current string has no null terminator. Invalidate the string and
      // start from scratch
      //

      memset(pStringDescriptor->pString, 0, usLength * 2);
      pStringDescriptor->usStringOffset = 0;
      pStringDescriptor->usCurrentStringLength = 0;
    }

    pStringDescriptor->fInsertMode = FALSE;
    pStringDescriptor->fFocus = FALSE;
    pStringDescriptor->pPreviousString = NULL;
    pStringDescriptor->pNextString = NULL;

    return pStringDescriptor;
  }
}

void    LinkPreviousString(StringInput *pCurrentString, StringInput *pPreviousString)
{
  if (pCurrentString != NULL)
  {
    if (pCurrentString->pPreviousString != NULL)
    {
      pCurrentString->pPreviousString->pNextString = NULL;
    }

    pCurrentString->pPreviousString = pPreviousString;

    if (pPreviousString != NULL)
    {
      pPreviousString->pNextString = pCurrentString;
    }
  }
}

void    LinkNextString(StringInput *pCurrentString, StringInput *pNextString)
{
  if (pCurrentString != NULL)
  {
    if (pCurrentString->pNextString != NULL)
    {
      pCurrentString->pNextString->pPreviousString = NULL;
    }

    pCurrentString->pNextString = pNextString;

    if (pNextString != NULL)
    {
      pNextString->pPreviousString = pCurrentString;
    }
  }
}

BOOLEAN CharacterIsValid(UINT16 usCharacter, UINT16 *pFilter)
{
  UINT32 uiIndex, uiEndIndex;

  if (pFilter != NULL)
  {
    uiEndIndex = *pFilter;
	  for (uiIndex = 1; uiIndex <= *pFilter; uiIndex++)
	  {
      if (usCharacter == *(pFilter + uiIndex))
      {
        return TRUE;
      }
	  }
    return FALSE;
  }

  return TRUE;
}

void    RedirectToString(UINT16 usInputCharacter)
{
  UINT16 usIndex;

  if (gpCurrentStringDescriptor != NULL)
  {
    // Handle the new character input
    switch (usInputCharacter)
    {
      case ENTER
      : // ENTER is pressed, the last character field should be set to ENTER
        if (gpCurrentStringDescriptor->pNextString != NULL)
        {
          gpCurrentStringDescriptor->fFocus = FALSE;
          gpCurrentStringDescriptor = gpCurrentStringDescriptor->pNextString;
          gpCurrentStringDescriptor->fFocus = TRUE;
          gpCurrentStringDescriptor->usLastCharacter = 0;
        }
        else
        {
          gpCurrentStringDescriptor->fFocus = FALSE;
          gpCurrentStringDescriptor->usLastCharacter = usInputCharacter;
          gfCurrentStringInputState = FALSE;
        }
        break;
      case ESC
      : // ESC was pressed, the last character field should be set to ESC
        gpCurrentStringDescriptor->fFocus = FALSE;
        gpCurrentStringDescriptor->usLastCharacter = usInputCharacter;
        gfCurrentStringInputState = FALSE;
        break;
      case SHIFT_TAB
      : // TAB was pressed, the last character field should be set to TAB
        if (gpCurrentStringDescriptor->pPreviousString != NULL)
        {
          gpCurrentStringDescriptor->fFocus = FALSE;
          gpCurrentStringDescriptor = gpCurrentStringDescriptor->pPreviousString;
          gpCurrentStringDescriptor->fFocus = TRUE;
          gpCurrentStringDescriptor->usLastCharacter = 0;
        }
        break;
      case TAB
      : // TAB was pressed, the last character field should be set to TAB
        if (gpCurrentStringDescriptor->pNextString != NULL)
        {
          gpCurrentStringDescriptor->fFocus = FALSE;
          gpCurrentStringDescriptor = gpCurrentStringDescriptor->pNextString;
          gpCurrentStringDescriptor->fFocus = TRUE;
          gpCurrentStringDescriptor->usLastCharacter = 0;
        }
        break;
      case UPARROW
      : // The UPARROW was pressed, the last character field should be set to UPARROW
        if (gpCurrentStringDescriptor->pPreviousString != NULL)
        {
          gpCurrentStringDescriptor->fFocus = FALSE;
          gpCurrentStringDescriptor = gpCurrentStringDescriptor->pPreviousString;
          gpCurrentStringDescriptor->fFocus = TRUE;
          gpCurrentStringDescriptor->usLastCharacter = 0;
        }
        break;
      case DNARROW
      : // The DNARROW was pressed, the last character field should be set to DNARROW
        if (gpCurrentStringDescriptor->pNextString != NULL)
        {
          gpCurrentStringDescriptor->fFocus = FALSE;
          gpCurrentStringDescriptor = gpCurrentStringDescriptor->pNextString;
          gpCurrentStringDescriptor->fFocus = TRUE;
          gpCurrentStringDescriptor->usLastCharacter = 0;
        }
        break;
      case LEFTARROW
      : // The LEFTARROW was pressed, move one character to the left
        if (gpCurrentStringDescriptor->usStringOffset > 0)
        { // Decrement the offset
          gpCurrentStringDescriptor->usStringOffset--;
        }
        gpCurrentStringDescriptor->usLastCharacter = usInputCharacter;
        break;
      case RIGHTARROW
      : // The RIGHTARROW was pressed, move one character to the right
        if (gpCurrentStringDescriptor->usStringOffset < gpCurrentStringDescriptor->usCurrentStringLength)
        { // Ok we can move the cursor one up without going past the end of string
          gpCurrentStringDescriptor->usStringOffset++;
        }
        gpCurrentStringDescriptor->usLastCharacter = usInputCharacter;
        break;
      case BACKSPACE
      : // Delete the character preceding the cursor
        if (gpCurrentStringDescriptor->usStringOffset > 0)
        { // Ok, we are not at the beginning of the string, so we may proceed
          for (usIndex = gpCurrentStringDescriptor->usStringOffset; usIndex <= gpCurrentStringDescriptor->usCurrentStringLength; usIndex++)
          { // Shift the characters one at a time
            *(gpCurrentStringDescriptor->pString + usIndex - 1) = *(gpCurrentStringDescriptor->pString + usIndex);
          }
          gpCurrentStringDescriptor->usStringOffset--;
          gpCurrentStringDescriptor->usCurrentStringLength--;
        }

        break;
      case DEL
      : // Delete the character which follows the cursor
        if (gpCurrentStringDescriptor->usStringOffset < gpCurrentStringDescriptor->usCurrentStringLength)
        { // Ok we are not at the end of the string, so we may proceed
          for (usIndex = gpCurrentStringDescriptor->usStringOffset; usIndex < gpCurrentStringDescriptor->usCurrentStringLength; usIndex++)
          { // Shift the characters one at a time
            *(gpCurrentStringDescriptor->pString + usIndex) = *(gpCurrentStringDescriptor->pString + usIndex + 1);
          }
          gpCurrentStringDescriptor->usCurrentStringLength--;
        }
        gpCurrentStringDescriptor->usLastCharacter = usInputCharacter;
        break;
      case INSERT
      : // Toggle insert mode
        if (gpCurrentStringDescriptor->fInsertMode == TRUE)
        {
          gpCurrentStringDescriptor->fInsertMode = FALSE;
        }
        else
        {
          gpCurrentStringDescriptor->fInsertMode = TRUE;
        }
        gpCurrentStringDescriptor->usLastCharacter = usInputCharacter;
        break;
      case HOME
      : // Go to the beginning of the input string
        gpCurrentStringDescriptor->usStringOffset = 0 ;
        gpCurrentStringDescriptor->usLastCharacter = usInputCharacter;
        break;
#ifndef JA2
// Stupid definition causes problems with headers that use the keyword END -- DB
		case KEY_END
#else
		case END
#endif
      : // Go to the end of the input string
        gpCurrentStringDescriptor->usStringOffset = gpCurrentStringDescriptor->usCurrentStringLength;
        gpCurrentStringDescriptor->usLastCharacter = usInputCharacter;
        break;
      default
      : //
        // normal input
        //
        if (CharacterIsValid(usInputCharacter, gpCurrentStringDescriptor->pFilter) == TRUE)
        {
          if (gpCurrentStringDescriptor->fInsertMode == TRUE)
          { // Before we can shift characters for the insert, we must make sure we have the space
            if (gpCurrentStringDescriptor->usCurrentStringLength < (gpCurrentStringDescriptor->usMaxStringLength - 1))
            { // Before we can add a new character we must shift existing ones to for the insert
              for (usIndex = gpCurrentStringDescriptor->usCurrentStringLength; usIndex > gpCurrentStringDescriptor->usStringOffset; usIndex--)
              { // Shift the characters one at a time
                *(gpCurrentStringDescriptor->pString + usIndex) = *(gpCurrentStringDescriptor->pString + usIndex - 1);
              }
              // Ok now we introduce the new character
              *(gpCurrentStringDescriptor->pString + usIndex) = usInputCharacter;
              gpCurrentStringDescriptor->usStringOffset++;
              gpCurrentStringDescriptor->usCurrentStringLength++;
            }
          }
          else
          {
            // Ok, add character to string (by overwriting)
            if (gpCurrentStringDescriptor->usStringOffset < (gpCurrentStringDescriptor->usMaxStringLength - 1))
            { // Ok, we have not exceeded the maximum number of characters yet
              *(gpCurrentStringDescriptor->pString + gpCurrentStringDescriptor->usStringOffset) = usInputCharacter;
              gpCurrentStringDescriptor->usStringOffset++;
            }
            // Did we push back the current string length (i.e. add character to end of string)
            if (gpCurrentStringDescriptor->usStringOffset > gpCurrentStringDescriptor->usCurrentStringLength)
            { // Add a NULL character
              *(gpCurrentStringDescriptor->pString + gpCurrentStringDescriptor->usStringOffset) = 0;
              gpCurrentStringDescriptor->usCurrentStringLength++;
            }
          }
          gpCurrentStringDescriptor->usLastCharacter = usInputCharacter;
        }
        break;
    }
  }
}

UINT16 GetStringInputState(void)
{
  if (gpCurrentStringDescriptor != NULL)
  {
    return gpCurrentStringDescriptor->usLastCharacter;
  }
  else
  {
    return 0;
  }
}

BOOLEAN StringInputHasFocus(void)
{
  return gfCurrentStringInputState;
}

BOOLEAN SetStringFocus(StringInput *pStringDescriptor)
{
  if (pStringDescriptor != NULL)
  {
    if (gpCurrentStringDescriptor != NULL)
    {
      gpCurrentStringDescriptor->fFocus = FALSE;
    }
    // Ok overide current entry
    gfCurrentStringInputState = TRUE;
    gpCurrentStringDescriptor = pStringDescriptor;
    gpCurrentStringDescriptor->fFocus = TRUE;
    gpCurrentStringDescriptor->usLastCharacter = 0;
    return TRUE;
  }
  else
  {
    if (gpCurrentStringDescriptor != NULL)
    {
      gpCurrentStringDescriptor->fFocus = FALSE;
    }
    // Ok overide current entry
    gfCurrentStringInputState = FALSE;
    gpCurrentStringDescriptor = NULL;
    return TRUE;
  }
}

UINT16 GetCursorPositionInString(StringInput *pStringDescriptor)
{
  return pStringDescriptor->usStringOffset;
}

BOOLEAN StringHasFocus(StringInput *pStringDescriptor)
{
  if (pStringDescriptor != NULL)
  {
    return pStringDescriptor->fFocus;
  }
  else
  {
    return FALSE;
  }
}

void RestoreString(StringInput *pStringDescriptor)
{
  memcpy(pStringDescriptor->pString, pStringDescriptor->pOriginalString, pStringDescriptor->usMaxStringLength * 2);

  pStringDescriptor->usStringOffset = 0;
  pStringDescriptor->usCurrentStringLength = 0;
  while ((pStringDescriptor->usStringOffset < pStringDescriptor->usMaxStringLength)&&(*(pStringDescriptor->pString + pStringDescriptor->usStringOffset) != 0))
  {
    //
    // Find the last character in the string
    //

    pStringDescriptor->usStringOffset++;
    pStringDescriptor->usCurrentStringLength++;
  }

  if (pStringDescriptor->usStringOffset == pStringDescriptor->usMaxStringLength)
  {
    //
    // Hum the current string has no null terminator. Invalidate the string and
    // start from scratch
    //
    memset(pStringDescriptor->pString, 0, pStringDescriptor->usMaxStringLength * 2);
    pStringDescriptor->usStringOffset = 0;
    pStringDescriptor->usCurrentStringLength = 0;
  }

  pStringDescriptor->fInsertMode = FALSE;
}

void EndStringInput(StringInput *pStringDescriptor)
{ // Make sure we have a valid pStringDescriptor
  if (pStringDescriptor != NULL)
  { // make sure the gpCurrentStringDescriptor is NULL if necessary
    if (pStringDescriptor == gpCurrentStringDescriptor)
    {
      gpCurrentStringDescriptor = NULL;
      gfCurrentStringInputState = FALSE;
    }
    // Make sure we have a valid string within the string descriptor
    if (pStringDescriptor->pOriginalString != NULL)
    { // free up the string
      MemFree(pStringDescriptor->pOriginalString);
    }
    // free up the descriptor
    MemFree(pStringDescriptor);
  }
}



//
// Miscellaneous input-related utility functions:
//

void RestrictMouseToXYXY(UINT16 usX1, UINT16 usY1, UINT16 usX2, UINT16 usY2)
{
	SGPRect TempRect;

	TempRect.iLeft   = usX1;
	TempRect.iTop    = usY1;
	TempRect.iRight  = usX2;
	TempRect.iBottom = usY2;

	RestrictMouseCursor(&TempRect);
}

void RestrictMouseCursor(SGPRect *pRectangle)
{
  // Make a copy of our rect....
  memcpy( &gCursorClipRect, pRectangle, sizeof( gCursorClipRect ) );
	fCursorWasClipped = TRUE;
	UpdateMousePos( gusMouseXPos, gusMouseYPos );
}

void FreeMouseCursor(void)
{
	SetRect( &gCursorClipRect, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT );
	fCursorWasClipped = FALSE;
}

void GetRestrictedClipCursor( SGPRect *pRectangle )
{
  memcpy( pRectangle, &gCursorClipRect, sizeof( gCursorClipRect ) );
}

BOOLEAN IsCursorRestricted( void )
{
	return( fCursorWasClipped );
}

void SimulateMouseMovement( UINT32 uiNewXPos, UINT32 uiNewYPos )
{
	SetMousePos( (INT32)uiNewXPos, (INT32)uiNewYPos );
	MoveSystemMouse( gusMouseXPos, gusMouseYPos );
	gfSGPInputReceived =  TRUE;
}



BOOLEAN InputEventInside(InputAtom *Event, UINT32 uiX1, UINT32 uiY1, UINT32 uiX2, UINT32 uiY2)
{
  UINT32 uiEventX, uiEventY;

  uiEventX = _EvMouseX(Event);
  uiEventY = _EvMouseY(Event);

  return((uiEventX >= uiX1) && (uiEventX <= uiX2) && (uiEventY >= uiY1) && (uiEventY <= uiY2));
}


void DequeueAllKeyBoardEvents()
{
	InputAtom  InputEvent;
	SDL_Event	 KeyEvent;


	//dequeue all the events waiting in the SDL queue
	SDL_PumpEvents( );
	while( SDL_PeepEvents( &KeyEvent, 1, SDL_GETEVENT, SDL_KEYDOWN, SDL_KEYUP ) == 1 )
	{
		HandleInputEvent( &KeyEvent );
	}

	//Deque all the events waiting in the SGP queue
	while (DequeueEvent(&InputEvent) == TRUE)
  {
		//dont do anything
	}
}



void HandleSingleClicksAndButtonRepeats( void )
{
  UINT32 uiTimer;


  uiTimer = GetTickCount();

  // Is there a LEFT mouse button repeat
  if (gfLeftButtonState)
  {
    if ((guiLeftButtonRepeatTimer > 0)&&(guiLeftButtonRepeatTimer <= uiTimer))
    {
      UINT32 uiTmpLParam;
      POINT  MousePos;

      GetCursorPos(&MousePos);
      uiTmpLParam = ((MousePos.y << 16) & 0xffff0000) | (MousePos.x & 0x0000ffff);
      QueueEvent(LEFT_BUTTON_REPEAT, 0, uiTmpLParam);
      guiLeftButtonRepeatTimer = uiTimer + BUTTON_REPEAT_TIME;
    }
  }
  else
  {
    guiLeftButtonRepeatTimer = 0;
  }


	// Is there a RIGHT mouse button repeat
	if (gfRightButtonState)
  {
    if ((guiRightButtonRepeatTimer > 0)&&(guiRightButtonRepeatTimer <= uiTimer))
    {
      UINT32 uiTmpLParam;
      POINT  MousePos;

      GetCursorPos(&MousePos);
      uiTmpLParam = ((MousePos.y << 16) & 0xffff0000) | (MousePos.x & 0x0000ffff);
      QueueEvent(RIGHT_BUTTON_REPEAT, 0, uiTmpLParam);
      guiRightButtonRepeatTimer = uiTimer + BUTTON_REPEAT_TIME;
    }
  }
  else
  {
    guiRightButtonRepeatTimer = 0;
  }
}


INT16 GetMouseWheelDeltaValue( UINT32 wParam )
{
	INT16 sDelta = HIWORD( wParam );

	return( sDelta / WHEEL_DELTA );
}
