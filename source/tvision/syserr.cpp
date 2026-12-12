/*------------------------------------------------------------*/
/* filename -       syserr.cpp                                */
/*                                                            */
/* function(s)                                                */
/*          TSystemError member functions                     */
/*------------------------------------------------------------*/
/*
 *      Turbo Vision - Version 2.0
 *
 *      Copyright (c) 1994 by Borland International
 *      All Rights Reserved.
 *
 */

#define Uses_TDrawBuffer
#define Uses_TSystemError
#define Uses_TEvent
#define Uses_TScreen
#define Uses_THardwareInfo
#include <tvision/tv.h>

#if !defined( __DOS_H )
#include <dos.h>
#endif  // __DOS_H

#if !defined( __STDIO_H )
#include <stdio.h>
#endif  // __STDIO_H

#if !defined( __STRING_H )
#include <string.h>
#endif  // __STRING_H

#if !defined( __MATH_H )
#include <math.h>
#endif  // __MATH_H

Boolean _NEAR TSystemError::ctrlBreakHit = False;


TSystemError::TSystemError() noexcept
{
    resume();
}

TSystemError::~TSystemError()
{
    suspend();
}

void TSystemError::resume() noexcept
{
    THardwareInfo::setCtrlBrkHandler( TRUE );
}

void TSystemError::suspend() noexcept
{
    THardwareInfo::setCtrlBrkHandler( FALSE );
}
