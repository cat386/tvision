/*------------------------------------------------------------*/
/* filename -       tclipbrd.cpp                              */
/*                                                            */
/* function(s)                                                */
/*          TClipboard member functions                       */
/*------------------------------------------------------------*/

#define Uses_TClipboard
#define Uses_THardwareInfo
#define Uses_TEventQueue
#include <tvision/tv.h>

TClipboard TClipboard::instance;
char *TClipboard::localText = 0;
size_t TClipboard::localTextLength = 0;

TClipboard::TClipboard()
{
}

TClipboard::~TClipboard()
{
    delete[] localText;
}

void TClipboard::setText(TStringView text) noexcept
{
    if (THardwareInfo::setClipboardText(text))
        return;
    delete[] localText;
    localText = newStr(text);
    localTextLength = localText ? text.size() : 0;
}

void TClipboard::requestText() noexcept
{
    if (THardwareInfo::requestClipboardText(TEventQueue::setPasteText))
        return;
    TEventQueue::setPasteText(TStringView(localText, localTextLength));
}
