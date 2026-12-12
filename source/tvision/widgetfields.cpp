#define Uses_TDrawBuffer
#define Uses_TKeys
#define Uses_TText
#include "widgetsimpl.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>

using namespace tvision::widget_detail;

TInputLong::TInputLong(const TRect &bounds, long low, long high) :
    TInputLine(bounds, 31), minimum(low), maximum(std::max(low, high))
{
    setValue(bounded(0L, minimum, maximum));
}

void TInputLong::setValue(long value)
{
    char buffer[32] = {};
    std::snprintf(buffer, sizeof(buffer), "%ld", bounded(value, minimum, maximum));
    setData(buffer);
}

bool TInputLong::getValue(long &value) const noexcept
{
    char *end;
    int savedError = errno;
    errno = 0;
    long parsed = std::strtol(data, &end, 10);
    bool overflow = errno == ERANGE;
    errno = savedError;
    if (data == end || *end || overflow || parsed < minimum || parsed > maximum)
        return false;
    value = parsed;
    return true;
}

Boolean TInputLong::valid(ushort cmd)
{
    long value;
    return Boolean(TInputLine::valid(cmd) &&
                   (cmd == cmCancel || cmd == cmValid || getValue(value)));
}

TSpinBox::TSpinBox(const TRect &bounds, long low, long high, ushort aCommand) :
    TInputLong(bounds, low, high), command(aCommand)
{
}

void TSpinBox::handleEvent(TEvent &event)
{
    if (isInteractive(*this) && event.what == evKeyDown &&
        (event.keyDown.keyCode == kbUp || event.keyDown.keyCode == kbDown))
    {
        long value;
        if (!getValue(value))
            value = bounded(0L, minimum, maximum);
        if (event.keyDown.keyCode == kbUp && value < maximum)
            ++value;
        if (event.keyDown.keyCode == kbDown && value > minimum)
            --value;
        setValue(value);
        clearEvent(event);
        notifyWidget(*this, command);
    }
    else
        TInputLong::handleEvent(event);
}

TDurationEdit::TDurationEdit(const TRect &bounds, uint32_t maximum) :
    TInputLine(bounds, 31), maximumSeconds(maximum)
{
    setSeconds(0);
}

bool TDurationEdit::getSeconds(uint32_t &value) const noexcept
{
    const char *cursor = data;
    uint64_t parts[3] = {};
    unsigned count = 0;
    do {
        if (count == 3 || *cursor < '0' || *cursor > '9')
            return false;
        uint64_t &part = parts[count++];
        do {
            part = part * 10 + unsigned(*cursor++ - '0');
            if (part > UINT32_MAX)
                return false;
        } while (*cursor >= '0' && *cursor <= '9');
        if (*cursor != ':')
            break;
        ++cursor;
    } while (true);
    uint64_t seconds = parts[0] * 3600 + parts[1] * 60 + parts[2];
    if (*cursor || count < 2 || parts[1] >= 60 || parts[2] >= 60 || seconds > maximumSeconds)
        return false;
    value = uint32_t(seconds);
    return true;
}

void TDurationEdit::setSeconds(uint32_t value)
{
    value = std::min(value, maximumSeconds);
    char buffer[32] = {};
    std::snprintf(buffer, sizeof(buffer), "%02lu:%02lu:%02lu",
                  static_cast<unsigned long>(value / 3600),
                  static_cast<unsigned long>(value / 60 % 60),
                  static_cast<unsigned long>(value % 60));
    setData(buffer);
}

Boolean TDurationEdit::valid(ushort cmd)
{
    uint32_t value;
    return Boolean(TInputLine::valid(cmd) &&
                   (cmd == cmCancel || cmd == cmValid || getSeconds(value)));
}

TTimePicker::TTimePicker(const TRect &bounds) : TDurationEdit(bounds, 86399)
{
}
