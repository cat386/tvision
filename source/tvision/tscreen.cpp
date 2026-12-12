/*------------------------------------------------------------*/
/* filename -       tscreen.cpp                               */
/*                                                            */
/* function(s)                                                */
/*                  TScreen member functions                  */
/*------------------------------------------------------------*/
/*
 *      Turbo Vision - Version 2.0
 *
 *      Copyright (c) 1994 by Borland International
 *      All Rights Reserved.
 *
 */

#define Uses_TEvent
#define Uses_TScreen
#define Uses_THardwareInfo
#include <tvision/tv.h>


ushort _NEAR TScreen::startupMode = 0xFFFF;
ushort _NEAR TScreen::startupCursor = 0;
ushort _NEAR TScreen::screenMode = 0;
ushort _NEAR TScreen::screenWidth = 0;
ushort _NEAR TScreen::screenHeight = 0;
Boolean _NEAR TScreen::hiResScreen = False;
Boolean _NEAR TScreen::checkSnow = True;
TScreenCell * _NEAR TScreen::screenBuffer;
ushort _NEAR TScreen::cursorLines = 0;
Boolean _NEAR TScreen::clearOnSuspend = True;

ushort TDisplay::getCursorType() noexcept
{
    return THardwareInfo::getCaretSize();
}


void TDisplay::setCursorType( ushort ct ) noexcept
{
    THardwareInfo::setCaretSize( ct & 0xFF );
}

void TDisplay::clearScreen( uchar w, uchar h ) noexcept
{
    THardwareInfo::clearScreen( w, h );
}

#pragma warn -asc


#pragma warn .asc

ushort TDisplay::getRows() noexcept
{
    return THardwareInfo::getScreenRows();
}

ushort TDisplay::getCols() noexcept
{
    return THardwareInfo::getScreenCols();
}

ushort TDisplay::getCrtMode() noexcept
{
    return THardwareInfo::getScreenMode();
}

#pragma argsused
void TDisplay::setCrtMode( ushort mode ) noexcept
{
    THardwareInfo::setScreenMode( mode );
}

TScreen::TScreen() noexcept
{
    THardwareInfo::setUpConsole();
    startupMode = getCrtMode();
    startupCursor = getCursorType();

    screenBuffer = THardwareInfo::allocateScreenBuffer();

    setCrtData();
}

void TScreen::resume() noexcept
{
    THardwareInfo::setUpConsole();
    startupMode = getCrtMode();
    startupCursor = getCursorType();
    if (screenMode != startupMode)
        setCrtMode( screenMode );
    setCrtData();
}

TScreen::~TScreen()
{
    suspend();
    THardwareInfo::freeScreenBuffer( screenBuffer );
}

void TScreen::suspend() noexcept
{
    if( startupMode != screenMode )
        setCrtMode( startupMode );
    if (clearOnSuspend)
      clearScreen();
    setCursorType( startupCursor );
    THardwareInfo::restoreConsole();
}

#pragma argsused

ushort TScreen::fixCrtMode( ushort mode ) noexcept
{
    return mode;
}

void TScreen::setCrtData() noexcept
{
    screenMode = getCrtMode();
    screenWidth = getCols();
    screenHeight = getRows();
    hiResScreen = Boolean(screenHeight > 25);


    cursorLines = getCursorType();
    setCursorType( 0 );
}

void TScreen::clearScreen() noexcept
{
    TDisplay::clearScreen( screenWidth, screenHeight );
}

void TScreen::flushScreen() noexcept
{
    THardwareInfo::flushScreen();
}

void TScreen::setVideoMode( ushort mode ) noexcept
{
    if ( mode != smUpdate )
        setCrtMode( fixCrtMode( mode ) );
    else
        {
        THardwareInfo::freeScreenBuffer( screenBuffer );
        screenBuffer = THardwareInfo::allocateScreenBuffer();
        }
    setCrtData();
    if (TMouse::present())
        TMouse::setRange( getCols()-1, getRows()-1 );
}
