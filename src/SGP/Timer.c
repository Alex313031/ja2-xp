#ifdef JA2_PRECOMPILED_HEADERS
	#include "JA2_SGP_All.h"
#elif defined( WIZ8_PRECOMPILED_HEADERS )
	#include "WIZ8 SGP ALL.H"
#else
	#include "Types.h"
	#if defined( JA2 ) || defined( UTIL )
		#include "Video.h"
	#else
		#include "video2.h"
	#endif
	#include "Timer.h"
#endif

UINT32 guiStartupTime;
UINT32 guiCurrentTime;

// Called by the main loop. Originally this was a timer with 10 ms.
void UpdateClockManager( void )
{
  guiCurrentTime = GetTickCount();
  if (guiCurrentTime < guiStartupTime)
  { // Adjust guiCurrentTime because of loopback on the timer value
    guiCurrentTime = guiCurrentTime + (0xffffffff - guiStartupTime);
  }
  else
  { // Adjust guiCurrentTime because of loopback on the timer value
    guiCurrentTime = guiCurrentTime - guiStartupTime;
  }
}

BOOLEAN InitializeClockManager(void)
{

  // Register the start time (use WIN95 API call)
  guiCurrentTime = guiStartupTime = GetTickCount();


  return TRUE;
}

void    ShutdownClockManager(void)
{
}

TIMER   GetClock(void)
{
  return guiCurrentTime;
}

TIMER   SetCountdownClock(UINT32 uiTimeToElapse)
{
  return (guiCurrentTime + uiTimeToElapse);
}

UINT32 ClockIsTicking(TIMER uiTimer)
{
  if (uiTimer > guiCurrentTime)
  { // Well timer still hasn't elapsed
    return (uiTimer - guiCurrentTime);
  }
  // Time's up
  return 0;
}
