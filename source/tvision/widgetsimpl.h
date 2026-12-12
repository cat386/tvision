#ifndef TVISION_WIDGETSIMPL_H
#define TVISION_WIDGETSIMPL_H

#include <tvision/widgets.h>

#include <algorithm>
#include <utility>

namespace tvision { namespace widget_detail {

template<class T>
T bounded(T value, T low, T high)
{
    return std::min(std::max(value, low), high);
}

inline std::string ownedText(TStringView text)
{
    return text.empty() ? std::string() : std::string(text.data(), text.size());
}

inline TColorAttr controlColor(TView &view)
{
    return (view.state & sfFocused) ? view.getColor(7) : view.getColor(6);
}

inline void paintLine(TView &view, short row, TStringView text, TColorAttr color)
{
    if (view.size.x <= 0 || row >= view.size.y)
        return;
    TDrawBuffer buffer;
    buffer.moveChar(0, ' ', color, view.size.x);
    buffer.moveStr(0, text, color, view.size.x);
    view.writeLine(0, row, view.size.x, 1, buffer);
}

inline bool isInteractive(const TView &view)
{
    return !(view.state & sfDisabled);
}

inline void notifyWidget(TView &view, ushort command)
{
    if (command)
        message(view.owner, evBroadcast, command, &view);
}

template<class Items, class Label>
size_t itemAt(const Items &items, int x, Label label, int padding)
{
    if (x < 0)
        return items.size();
    for (size_t i = 0; i < items.size(); ++i)
    {
        size_t width = TText::width(label(items[i])) + padding;
        if (size_t(x) < width)
            return i;
        x -= int(width);
    }
    return items.size();
}

inline bool moveSelection(const TEvent &event, size_t count, size_t &index)
{
    if (event.what != evKeyDown || !count)
        return false;
    switch (event.keyDown.keyCode)
    {
        case kbLeft:  index = index ? index - 1 : count - 1; return true;
        case kbRight: index = (index + 1) % count; return true;
        case kbHome:  index = 0; return true;
        case kbEnd:   index = count - 1; return true;
        default: return false;
    }
}

}} // namespace tvision::widget_detail

#endif
