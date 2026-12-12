#define Uses_TDrawBuffer
#define Uses_TKeys
#define Uses_TText
#include "widgetsimpl.h"

#include <cstdio>
#include <cstdlib>

using namespace tvision::widget_detail;

namespace
{
const ushort calendarAccept = 0xffd2;

int calendarDays(int year, int month)
{
    static const int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12)
        return 0;
    return lengths[month - 1] + (month == 2 && year % 4 == 0 && (year % 100 || year % 400 == 0));
}

bool isDate(TCalendarDate date)
{
    return date.year >= 1 && date.year <= 9999 &&
           date.day >= 1 && date.day <= calendarDays(date.year, date.month);
}

int weekDay(TCalendarDate date)
{
    // Gregorian 0001-01-01 was a Monday. Column 0 is Sunday.
    int completedYears = date.year - 1;
    int days = completedYears * 365 + completedYears / 4 -
               completedYears / 100 + completedYears / 400 + date.day;
    for (int month = 1; month < date.month; ++month)
        days += calendarDays(date.year, month);
    return days % 7;
}

TCalendarDate shiftMonth(TCalendarDate date, int step)
{
    int months = (date.year - 1) * 12 + date.month - 1 + step;
    if (months < 0 || months >= 9999 * 12)
        return date;
    date.year = months / 12 + 1;
    date.month = months % 12 + 1;
    date.day = std::min(date.day, calendarDays(date.year, date.month));
    return date;
}

TCalendarDate shiftDay(TCalendarDate date, int offset)
{
    int day = date.day + offset;
    int days = calendarDays(date.year, date.month);
    if (day > days)
    {
        auto next = shiftMonth(date, 1);
        next.day = next.month == date.month ? days : day - days;
        return next;
    }
    if (day < 1)
    {
        auto previous = shiftMonth(date, -1);
        previous.day = previous.month == date.month ? 1 : calendarDays(previous.year, previous.month) + day;
        return previous;
    }
    date.day = day;
    return date;
}
}

TCalendar::TCalendar(const TRect &bounds, TCalendarDate date, ushort aCommand) :
    TView(bounds), command(aCommand)
{
    options |= ofSelectable | ofFirstClick;
    setDate(date);
}

bool TCalendar::setDate(TCalendarDate value)
{
    if (!isDate(value))
        return false;
    selected = value;
    drawView();
    return true;
}

void TCalendar::draw()
{
    static const char *const months[] = {"January", "February", "March", "April",
        "May", "June", "July", "August", "September", "October", "November", "December"};
    char title[24];
    std::snprintf(title, sizeof(title), "%s %04d", months[selected.month - 1], selected.year);
    paintLine(*this, 0, title, getColor(7));
    paintLine(*this, 1, "Su Mo Tu We Th Fr Sa", getColor(6));
    if (size.x <= 0)
        return;
    int first = weekDay({selected.year, selected.month, 1});
    int last = calendarDays(selected.year, selected.month);
    for (short row = 2; row < size.y; ++row)
    {
        TDrawBuffer buffer;
        buffer.moveChar(0, ' ', getColor(6), size.x);
        if (row < 8)
            for (int col = 0; col < 7 && col * 3 < size.x; ++col)
            {
                int day = (row - 2) * 7 + col - first + 1;
                if (day > 0 && day <= last)
                {
                    char text[4];
                    std::snprintf(text, sizeof(text), "%2d", day);
                    buffer.moveStr(3 * col, text, getColor(day == selected.day ? 7 : 6), size.x - 3 * col);
                }
            }
        writeLine(0, row, size.x, 1, buffer);
    }
}

void TCalendar::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (!isInteractive(*this))
        return;
    if (event.what == evMouseDown)
    {
        auto p = makeLocal(event.mouse.where);
        if (p.y < 2 || p.y >= 8 || p.x < 0 || p.x >= 21)
            return;
        int first = weekDay({selected.year, selected.month, 1});
        int day = (p.y - 2) * 7 + p.x / 3 - first + 1;
        if (!setDate({selected.year, selected.month, day}))
            return;
        bool accept = event.mouse.eventFlags & meDoubleClick;
        clearEvent(event);
        if (accept)
            notifyWidget(*this, command);
        return;
    }
    if (event.what != evKeyDown)
        return;
    switch (event.keyDown.keyCode)
    {
        case kbLeft: setDate(shiftDay(selected, -1)); break;
        case kbRight: setDate(shiftDay(selected, 1)); break;
        case kbUp: setDate(shiftDay(selected, -7)); break;
        case kbDown: setDate(shiftDay(selected, 7)); break;
        case kbPgUp: setDate(shiftMonth(selected, -1)); break;
        case kbPgDn: setDate(shiftMonth(selected, 1)); break;
        case kbEnter:
            if (!command)
                return;
            clearEvent(event);
            notifyWidget(*this, command);
            return;
        default: return;
    }
    clearEvent(event);
}

TCalendarPopup::TCalendarPopup(const TRect &bounds, TCalendarDate date) :
    TWindowInit(&TDialog::initFrame), TDialog(bounds, "Calendar"),
    calendar(new TCalendar(TRect(2, 1, size.x - 2, std::min(size.y - 1, 9)), date, calendarAccept))
{
    options |= ofCentered;
    eventMask |= evBroadcast;
    insert(calendar);
    setCurrent(calendar, normalSelect);
}

void TCalendarPopup::handleEvent(TEvent &event)
{
    if (event.what == evBroadcast && event.message.command == calendarAccept &&
        event.message.infoPtr == calendar)
    {
        endModal(cmOK);
        clearEvent(event);
    }
    else
        TDialog::handleEvent(event);
}

TDatePicker::TDatePicker(const TRect &bounds, TCalendarDate date) : TInputLine(bounds, 10)
{
    if (!setDate(date))
        setDate({2000, 1, 1});
}

bool TDatePicker::setDate(TCalendarDate date)
{
    if (!isDate(date))
        return false;
    char buffer[11] = {};
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", date.year, date.month, date.day);
    setData(buffer);
    return true;
}

bool TDatePicker::getDate(TCalendarDate &date) const noexcept
{
    if (std::char_traits<char>::length(data) != 10 || data[4] != '-' || data[7] != '-')
        return false;
    for (int i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && (data[i] < '0' || data[i] > '9'))
            return false;
    TCalendarDate parsed {std::atoi(data), std::atoi(data + 5), std::atoi(data + 8)};
    if (!isDate(parsed))
        return false;
    date = parsed;
    return true;
}

Boolean TDatePicker::valid(ushort cmd)
{
    TCalendarDate date;
    return Boolean(TInputLine::valid(cmd) &&
                   (cmd == cmCancel || cmd == cmValid || getDate(date)));
}

void TDatePicker::handleEvent(TEvent &event)
{
    if (owner && isInteractive(*this) && event.what == evKeyDown &&
        event.keyDown.keyCode == kbAltDown && owner->size.x >= 25 && owner->size.y >= 10)
    {
        TCalendarDate date {2000, 1, 1};
        getDate(date);
        auto *popup = new TCalendarPopup(TRect(0, 0, 25, 10), date);
        if (owner->execView(popup) == cmOK)
            setDate(popup->date());
        destroy(popup);
        clearEvent(event);
    }
    else
        TInputLine::handleEvent(event);
}
