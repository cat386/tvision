/*------------------------------------------------------------*/
/* filename -       tmouse.cpp                                */
/*                                                            */
/* function(s)                                                */
/*                  TMouse and THWMouse member functions      */
/*------------------------------------------------------------*/
/*
 *      Turbo Vision - Version 2.0
 *
 *      Copyright (c) 1994 by Borland International
 *      All Rights Reserved.
 *
 */

#define Uses_TEvent
#define Uses_TEventQueue
#define Uses_THardwareInfo
#include <tvision/tv.h>



uchar _NEAR THWMouse::buttonCount = 0;
Boolean _NEAR THWMouse::handlerInstalled = False;

THWMouse::THWMouse() noexcept
{
    resume();
}

void THWMouse::resume() noexcept
{
    buttonCount = THardwareInfo::getButtonCount();
    show();
}

THWMouse::~THWMouse()
{
    suspend();
}

void THWMouse::suspend() noexcept
{
    hide();
    buttonCount = 0;
}

#pragma warn -asc

void THWMouse::show() noexcept
{
    THardwareInfo::cursorOn();
}

void THWMouse::hide() noexcept
{
    THardwareInfo::cursorOff();
}

#pragma warn .asc

#pragma argsused
void THWMouse::setRange( ushort rx, ushort ry ) noexcept
{
    (void) rx;
    (void) ry;
}

void THWMouse::getEvent( MouseEventType& me ) noexcept
{
    me.buttons = 0;
    me.wheel = 0;
    me.where.x = 0;
    me.where.y = 0;
    me.eventFlags = 0;
}


TMouse::TMouse() noexcept
{
//    show();
}

TMouse::~TMouse()
{
//    hide();
}

