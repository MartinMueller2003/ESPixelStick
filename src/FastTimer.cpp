/*
* FastTimer.cpp - Output Management class
*
* Project: ESPixelStick - An ESP8266 / ESP32 and E1.31 based pixel driver
* Copyright (c) 2021, 2022 Shelby Merrick
* http://www.forkineye.com
*
*  This program is provided free for you to use in any way that you wish,
*  subject to the laws and regulations where you are using it.  Due diligence
*  is strongly suggested before using this code.  Please give credit where due.
*
*  The Author makes no warranty of any kind, express or implied, with regard
*  to this program or the documentation contained in this document.  The
*  Author shall not be liable in any event for incidental or consequential
*  damages in connection with, or arising out of, the furnishing, performance
*  or use of these programs.
*
*/

#include "FastTimer.hpp"

#ifdef ARDUINO_ARCH_ESP32
    #include "freertos/FreeRTOS.h"
    #include "freertos/task.h"

    static portMUX_TYPE FastTimerSpinLock = portMUX_INITIALIZER_UNLOCKED;
    #define TakeProtection portENTER_CRITICAL(&FastTimerSpinLock)
    #define ReleaseProtection portEXIT_CRITICAL(&FastTimerSpinLock)
#else
    #include <interrupts.h>

    #define TakeProtection esp8266::InterruptLock lock
    #define ReleaseProtection
#endif // def ARDUINO_ARCH_ESP32

static uint64_t LastReadingMS = 0;
static uint64_t CurrentRuntimeMS = 0;

//-----------------------------------------------------------------------------
///< Start up the driver and put it into a safe mode
FastTimer::FastTimer ()
{
    UpdateRuntime ();
    CancelTimer();
} // FastTimer

//-----------------------------------------------------------------------------
///< deallocate any resources and put the output channels into a safe state
FastTimer::~FastTimer ()
{
    // DEBUG_START;

    UpdateRuntime ();

    // DEBUG_END;

} // ~FastTimer

//-----------------------------------------------------------------------------
///< Start the module
void FastTimer::StartTimer (uint32_t _DurationMS, bool _continuous)
{
    // DEBUG_START;

    UpdateRuntime ();

    DurationMS = uint32_t(_DurationMS);
    Continuous = _continuous;

    EndTimeMS = DurationMS + CurrentRuntimeMS;

    // DEBUG_V(String("      DurationMS: ") + String(DurationMS));
    // DEBUG_V(String("      continuous: ") + String(Continuous));
    // DEBUG_V(String("CurrentRuntimeMS: ") + String(CurrentRuntimeMS));
    // DEBUG_V(String("       EndTimeMS: ") + String(EndTimeMS));

    // DEBUG_END;
} // StartTimer

//-----------------------------------------------------------------------------
bool FastTimer::IsExpired ()
{
    UpdateRuntime ();

    bool Expired = (CurrentRuntimeMS >= EndTimeMS);

    // do we need to restart the timer?
    if(Expired && Continuous)
    {
        if(DurationMS > 0)
        {
            uint64_t elapsed = CurrentRuntimeMS - EndTimeMS;
            uint64_t missedIntervals = (elapsed / DurationMS) + 1;
            EndTimeMS += missedIntervals * DurationMS;
        }
    }

    return Expired;

} // IsExpired

//-----------------------------------------------------------------------------
void FastTimer::CancelTimer()
{
    UpdateRuntime ();

    EndTimeMS  = 0;
    DurationMS = 0;
    Continuous = false;

} // CancelTimer

//-----------------------------------------------------------------------------
uint64_t FastTimer::GetTimeRemaining()
{
    UpdateRuntime ();

    return (IsExpired()) ? 0 : EndTimeMS - CurrentRuntimeMS;

} // GetTimeRemaining

//-----------------------------------------------------------------------------
void FastTimer::UpdateRuntime()
{
    // DEBUG_START;

    TakeProtection;

    uint64_t now = uint64_t(millis());
    uint64_t Delta = 0;

    if (now == LastReadingMS)
    {
        Delta = 0;
    }
    else if (now > LastReadingMS)
    {
        Delta = now - LastReadingMS;
    }
    else
    {
        // millis() is a 32-bit counter on the supported ESP platforms.
        Delta = (uint64_t(UINT32_MAX) - LastReadingMS) + now + 1;
    }

    CurrentRuntimeMS += Delta;
    LastReadingMS = now;

    ReleaseProtection;

    // DEBUG_END;
} // UpdateRuntime
