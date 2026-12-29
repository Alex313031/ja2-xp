#ifndef __TIMER_
#define __TIMER_

#include "Types.h"

typedef UINT32 TIMER;

#define MILLISECONDS(a) (a)
#define SECONDS(a)			((a) / 1000)
#define MINUTES(a)			(SECOND((a)) / 60)
#define HOURS(a)				(MINUTES((a)) / 60)
#define DAYS(a)					(HOURS((a)) / 24)

#ifdef __cplusplus
extern "C" {
#endif

BOOLEAN InitializeClockManager(void);
void    ShutdownClockManager(void);
void    UpdateClockManager(void);
TIMER   GetClock(void);
TIMER   SetCountdownClock(UINT32 TimeToElapse);
UINT32  ClockIsTicking(TIMER uiTimer);

#ifdef __cplusplus
}
#endif

#endif
