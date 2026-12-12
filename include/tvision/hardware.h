/* ------------------------------------------------------------------------*/
/*                                                                         */
/*   HARDWARE.H                                                            */
/*                                                                         */
/*   defines the class THardwareInfo                                       */
/*                                                                         */
/* ------------------------------------------------------------------------*/
/*
 *      Turbo Vision - Version 2.0
 *
 *      Copyright (c) 1994 by Borland International
 *      All Rights Reserved.
 *
 */


#if defined( Uses_THardwareInfo ) && !defined( __THardwareInfo )
#define __THardwareInfo


#if !defined( __WINDOWS_H )
#include <tvision/compat/windows/windows.h>
#endif


struct TEvent;
struct MouseEventType;

class THardwareInfo
{

public:

    THardwareInfo() noexcept;
    ~THardwareInfo();

    static uint32_t getTickCount() noexcept;
    static uint64_t getTickCountMs() noexcept;


    enum ConsoleType { cnInput = 0, cnOutput = 1, cnStartup = 2 };
    // Keep the historical values for source compatibility.
    enum PlatformType { plDPMI32 = 1, plWinNT = 2, plOS2 = 4, plUnix = 8 };

    static PlatformType getPlatform() noexcept;

// Caret functions.

    static void setCaretSize( ushort size ) noexcept;
    static ushort getCaretSize() noexcept;
    static void setCaretPosition( ushort x, ushort y ) noexcept;
    static BOOL isCaretVisible() noexcept;

// Screen functions.

    static ushort getScreenRows() noexcept;
    static ushort getScreenCols() noexcept;
    static ushort getScreenMode() noexcept;
    static void setScreenMode( ushort mode ) noexcept;
    static void clearScreen( ushort w, ushort h ) noexcept;
    static void flushScreen() noexcept;
    static void screenWrite( ushort x, ushort y, TScreenCell *buf, DWORD len ) noexcept;
    static TScreenCell *allocateScreenBuffer() noexcept;
    static void freeScreenBuffer( TScreenCell *buffer ) noexcept;
    static void setUpConsole() noexcept;
    static void restoreConsole() noexcept;

// Mouse functions.

    static DWORD getButtonCount() noexcept;
    static void cursorOn() noexcept;
    static void cursorOff() noexcept;

// Event functions.

    static BOOL getMouseEvent( MouseEventType& event ) noexcept;
    static BOOL getKeyEvent( TEvent& event ) noexcept;
    static void clearPendingEvent() noexcept;
    static void waitForEvents( int timeoutMs ) noexcept;
    static void interruptEventWait() noexcept;
    static BOOL setClipboardText( TStringView text ) noexcept;
    static BOOL requestClipboardText( void (&accept)( TStringView ) ) noexcept;

// System functions.

    static BOOL setCtrlBrkHandler( BOOL install ) noexcept;
    static BOOL setCritErrorHandler( BOOL install ) noexcept;

    static const ushort NormalCvt[89];
    static const ushort ShiftCvt[89];
    static const ushort CtrlCvt[89];
    static const ushort AltCvt[89];

private:

    static BOOL __stdcall ctrlBreakHandler( DWORD dwCtrlType ) noexcept;

    static BOOL insertState;

    enum { eventQSize = 24 };
    static TEvent eventQ[eventQSize];
    static size_t eventCount;
    static BOOL getPendingEvent(TEvent &event, Boolean mouse) noexcept;
    static void readEvents() noexcept;


};


inline THardwareInfo::PlatformType THardwareInfo::getPlatform() noexcept
{
#ifdef _WIN32
    return plWinNT;
#else
    return plUnix;
#endif
}



// Event functions.

inline void THardwareInfo::clearPendingEvent() noexcept
{
}


// System functions.

inline BOOL THardwareInfo::setCtrlBrkHandler( BOOL install ) noexcept
{
#ifdef _WIN32
    return SetConsoleCtrlHandler( &THardwareInfo::ctrlBreakHandler, install );
#else
    (void) install;
    return TRUE;
#endif
}

inline BOOL THardwareInfo::setCritErrorHandler( BOOL install ) noexcept
{
    (void) install;
    return TRUE;
}



#endif  // __THardwareInfo
