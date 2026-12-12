#define Uses_TDrawBuffer
#define Uses_TKeys
#define Uses_TText
#include "widgetsimpl.h"

#include <cstdio>

using namespace tvision::widget_detail;

TProgressBar::TProgressBar(const TRect &bounds, int minimum, int maximum) :
    TView(bounds), low(minimum), high(std::max(minimum, maximum)), current(low)
{
}

void TProgressBar::setValue(int value)
{
    value = bounded(value, low, high);
    if (current != value)
    {
        current = value;
        drawView();
    }
}

double TProgressBar::fraction() const noexcept
{
    return high == low ? 1.0 : (double(current) - low) / (double(high) - low);
}

TColorAttr TProgressBar::fillColor()
{
    return getColor(7);
}

void TProgressBar::draw()
{
    if (size.x <= 0 || size.y <= 0)
        return;
    TDrawBuffer buffer;
    TColorAttr normal = getColor(6);
    TColorAttr fill = fillColor();
    int filled = int(fraction() * size.x + 0.5);
    buffer.moveChar(0, '-', normal, size.x);
    buffer.moveChar(0, '=', fill, filled);
    char label[8];
    int length = std::snprintf(label, sizeof(label), "%d%%", int(fraction() * 100));
    if (length <= size.x)
        for (int i = 0, x = (size.x - length) / 2; i < length; ++i, ++x)
            buffer.moveChar(x, label[i], x < filled ? fill : normal, 1);
    writeLine(0, 0, size.x, 1, buffer);
}

TGauge::TGauge(const TRect &bounds, int minimum, int maximum,
               unsigned warningPercent, unsigned criticalPercent) :
    TProgressBar(bounds, minimum, maximum), warning(std::min(warningPercent, 100u)),
    critical(bounded(criticalPercent, warning, 100u))
{
}

TColorAttr TGauge::fillColor()
{
    double percent = fraction() * 100;
    if (percent >= critical)
        return TColorAttr(0x4f);
    if (percent >= warning)
        return TColorAttr(0x6f);
    return TColorAttr(0x2f);
}

TSlider::TSlider(const TRect &bounds, int minimum, int maximum, ushort aCommand) :
    TView(bounds), low(minimum), high(std::max(minimum, maximum)), current(low),
    command(aCommand), pageStep(unsigned(std::max<int64_t>(1, (int64_t(high) - low) / 10)))
{
    options |= ofSelectable | ofFirstClick;
    eventMask |= evMouseWheel;
}

void TSlider::setValue(int value)
{
    current = bounded(value, low, high);
    drawView();
}

void TSlider::setSteps(unsigned oneStep, unsigned onePage)
{
    step = std::max(1u, oneStep);
    pageStep = std::max(step, onePage);
}

int TSlider::trackWidth() const noexcept
{
    return size.x > 16 ? size.x - 12 : size.x;
}

void TSlider::draw()
{
    if (size.x <= 0 || size.y <= 0)
        return;
    double fraction = high == low ? 0 : (double(current) - low) / (double(high) - low);
    TDrawBuffer buffer;
    TColorAttr color = controlColor(*this);
    int track = trackWidth();
    buffer.moveChar(0, ' ', color, size.x);
    buffer.moveChar(0, '-', color, track);
    buffer.moveChar(int(fraction * (track - 1) + 0.5), 'O', color, 1);
    if (track < size.x)
    {
        char label[16];
        std::snprintf(label, sizeof(label), "%d", current);
        buffer.moveStr(track + 1, label, color, size.x - track - 1);
    }
    writeLine(0, 0, size.x, 1, buffer);
}

void TSlider::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (!isInteractive(*this))
        return;
    int64_t next = current;
    if (event.what == evKeyDown)
    {
        switch (event.keyDown.keyCode)
        {
            case kbLeft:  case kbDown: next -= step; break;
            case kbRight: case kbUp:   next += step; break;
            case kbPgDn: next -= pageStep; break;
            case kbPgUp: next += pageStep; break;
            case kbHome:  next = low; break;
            case kbEnd:   next = high; break;
            default: return;
        }
    }
    else if (event.what == evMouseDown && size.x > 0)
    {
        int previous = current;
        int track = trackWidth();
        do {
            int x = bounded(makeLocal(event.mouse.where).x, 0, track - 1);
            setValue(track == 1 ? low : int(low + (double(high) - low) * x / (track - 1)));
        } while (mouseEvent(event, evMouseMove));
        clearEvent(event);
        if (previous != current)
            notifyWidget(*this, command);
        return;
    }
    else if (event.what == evMouseWheel && (event.mouse.wheel & (mwUp | mwDown)))
        next += (event.mouse.wheel & mwUp) ? int64_t(step) : -int64_t(step);
    else
        return;
    next = bounded(next, int64_t(low), int64_t(high));
    bool changed = next != current;
    setValue(next);
    clearEvent(event);
    if (changed)
        notifyWidget(*this, command);
}

TRating::TRating(const TRect &bounds, unsigned aMaximum, ushort aCommand) :
    TView(bounds), maximum(aMaximum), command(aCommand)
{
    options |= ofSelectable | ofFirstClick;
}

void TRating::setValue(unsigned value)
{
    current = std::min(value, maximum);
    drawView();
}

void TRating::draw()
{
    if (size.x <= 0 || size.y <= 0)
        return;
    std::string text(std::min(maximum, unsigned(size.x)), '.');
    std::fill_n(text.begin(), std::min(size_t(current), text.size()), '*');
    paintLine(*this, 0, text.c_str(), controlColor(*this));
}

void TRating::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (!isInteractive(*this))
        return;
    unsigned next = current;
    if (event.what == evKeyDown)
    {
        switch (event.keyDown.keyCode)
        {
            case kbLeft:  if (next) --next; break;
            case kbRight: if (next < maximum) ++next; break;
            case kbHome:  next = 0; break;
            case kbEnd:   next = maximum; break;
            default: return;
        }
    }
    else if (event.what == evMouseDown)
    {
        int x = makeLocal(event.mouse.where).x;
        if (x < 0 || unsigned(x) >= maximum)
            return;
        next = unsigned(x) + 1;
    }
    else
        return;
    bool changed = next != current;
    setValue(next);
    clearEvent(event);
    if (changed)
        notifyWidget(*this, command);
}

TSpinner::TSpinner(const TRect &bounds) : TView(bounds)
{
    eventMask |= evBroadcast;
}

void TSpinner::updateTimer()
{
    if (running && (state & sfExposed) && (state & sfVisible))
    {
        if (!timer)
            timer = setTimer(100, 100);
    }
    else if (timer)
    {
        killTimer(timer);
        timer = nullptr;
    }
}

void TSpinner::start(TStringView text)
{
    caption = ownedText(text);
    frame = 0;
    running = true;
    updateTimer();
    drawView();
}

void TSpinner::finish(bool success, TStringView text)
{
    caption = ownedText(text);
    result = success ? '+' : '!';
    running = false;
    updateTimer();
    drawView();
}

void TSpinner::stop()
{
    caption.clear();
    result = ' ';
    running = false;
    updateTimer();
    drawView();
}

void TSpinner::draw()
{
    static const char frames[] = "|/-\\";
    std::string label(1, running ? frames[frame] : result);
    label += " " + caption;
    paintLine(*this, 0, label.c_str(), getColor(6));
}

void TSpinner::handleEvent(TEvent &event)
{
    if (event.what == evBroadcast && event.message.command == cmTimerExpired &&
        timer && event.message.infoPtr == timer)
    {
        frame = (frame + 1) % 4;
        drawView();
        clearEvent(event);
    }
    else
        TView::handleEvent(event);
}

void TSpinner::setState(ushort mask, Boolean enable)
{
    TView::setState(mask, enable);
    updateTimer();
}

void TSpinner::shutDown()
{
    running = false;
    updateTimer();
    TView::shutDown();
}

TLine::TLine(const TRect &bounds, bool aVertical, bool aDoubleLine) :
    TView(bounds), vertical(aVertical), doubleLine(aDoubleLine)
{
}

void TLine::draw()
{
    if (size.x <= 0)
        return;
    TColorAttr color = getColor(6);
    if (vertical)
        for (short row = 0; row < size.y; ++row)
            paintLine(*this, row, doubleLine ? "\xe2\x95\x91" : "\xe2\x94\x82", color);
    else
    {
        std::string text;
        for (int x = 0; x < size.x; ++x)
            text += doubleLine ? "\xe2\x95\x90" : "\xe2\x94\x80";
        paintLine(*this, 0, text.c_str(), color);
    }
}

TColoredText::TColoredText(const TRect &bounds, TStringView aText, TColorAttr aColor) :
    TView(bounds), text(ownedText(aText)), color(aColor)
{
}

void TColoredText::setText(TStringView value)
{
    text = ownedText(value);
    drawView();
}

void TColoredText::draw()
{
    size_t start = 0;
    for (short row = 0; row < size.y; ++row)
    {
        size_t end = text.find('\n', start);
        paintLine(*this, row, TStringView(text.data() + start, std::min(end, text.size()) - start), color);
        start = end == std::string::npos ? text.size() : end + 1;
    }
}

TSparkline::TSparkline(const TRect &bounds) : TView(bounds)
{
}

void TSparkline::setValues(std::vector<int> data)
{
    values = std::move(data);
    drawView();
}

void TSparkline::draw()
{
    static const char *const levels[] = {"\xe2\x96\x81", "\xe2\x96\x82", "\xe2\x96\x83", "\xe2\x96\x84", "\xe2\x96\x85", "\xe2\x96\x86", "\xe2\x96\x87", "\xe2\x96\x88"};
    std::string text;
    if (!values.empty() && size.x > 0)
    {
        auto range = std::minmax_element(values.begin(), values.end());
        double span = double(*range.second) - *range.first;
        size_t start = values.size() - std::min(values.size(), size_t(size.x));
        for (size_t i = start; i < values.size(); ++i)
            text += levels[span ? int((double(values[i]) - *range.first) * 7 / span) : 0];
    }
    paintLine(*this, 0, text.c_str(), getColor(6));
}

TBarChart::TBarChart(const TRect &bounds) : TView(bounds)
{
}

void TBarChart::setBars(std::vector<Bar> data)
{
    bars = std::move(data);
    drawView();
}

void TBarChart::draw()
{
    unsigned maximum = 0;
    size_t labelWidth = 0;
    for (const auto &bar : bars)
    {
        maximum = std::max(maximum, bar.value);
        labelWidth = std::max(labelWidth, TText::width(bar.label.c_str()));
    }
    if (size.x <= 0)
        return;
    labelWidth = std::min(labelWidth + 1, size_t(size.x) / 2);
    for (short row = 0; row < size.y; ++row)
    {
        TDrawBuffer buffer;
        buffer.moveChar(0, ' ', getColor(6), size.x);
        if (size_t(row) < bars.size())
        {
            const auto &bar = bars[row];
            buffer.moveStr(0, bar.label.c_str(), getColor(6), labelWidth);
            if (maximum)
                buffer.moveChar(labelWidth, '=', getColor(7),
                                uint64_t(bar.value) * (size.x - labelWidth) / maximum);
        }
        writeLine(0, row, size.x, 1, buffer);
    }
}

TToolbar::TToolbar(const TRect &bounds, std::vector<Item> aItems) :
    TView(bounds), items(std::move(aItems))
{
    options |= ofSelectable | ofFirstClick;
}

void TToolbar::draw()
{
    if (size.x <= 0 || size.y <= 0)
        return;
    TDrawBuffer buffer;
    buffer.moveChar(0, ' ', getColor(6), size.x);
    size_t x = 0;
    for (size_t i = 0; i < items.size() && x < size_t(size.x); ++i)
    {
        std::string label = "[" + items[i].label + "]";
        TColorAttr color = i == current ? controlColor(*this) : TColorAttr(getColor(6));
        if (!commandEnabled(items[i].command))
            color = getColor(4);
        x += buffer.moveStr(x, label.c_str(), color, size.x - x);
    }
    writeLine(0, 0, size.x, 1, buffer);
}

void TToolbar::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (!isInteractive(*this) || items.empty())
        return;
    if (moveSelection(event, items.size(), current))
    {
        drawView();
        clearEvent(event);
        return;
    }
    if (event.what == evMouseDown)
    {
        auto index = itemAt(items, makeLocal(event.mouse.where).x,
                            [](const Item &item) { return item.label.c_str(); }, 2);
        if (index == items.size())
            return;
        current = index;
        drawView();
    }
    else if (event.what != evKeyDown ||
             (event.keyDown.keyCode != kbEnter && event.keyDown.keyCode != ' '))
        return;
    ushort command = items[current].command;
    clearEvent(event);
    if (command && commandEnabled(command))
    {
        TEvent action {};
        action.what = evCommand;
        action.message.command = command;
        action.message.infoPtr = this;
        putEvent(action);
    }
}

TBreadcrumbs::TBreadcrumbs(const TRect &bounds, std::vector<std::string> aSegments, ushort aCommand) :
    TView(bounds), command(aCommand)
{
    options |= ofSelectable | ofFirstClick;
    setSegments(std::move(aSegments));
}

void TBreadcrumbs::setSegments(std::vector<std::string> value)
{
    segments = std::move(value);
    selected = segments.empty() ? 0 : segments.size() - 1;
    drawView();
}

void TBreadcrumbs::draw()
{
    if (size.x <= 0 || size.y <= 0)
        return;
    TDrawBuffer buffer;
    buffer.moveChar(0, ' ', getColor(6), size.x);
    size_t x = 0;
    for (size_t i = 0; i < segments.size() && x < size_t(size.x); ++i)
    {
        TColorAttr color = i == selected ? controlColor(*this) : TColorAttr(getColor(6));
        x += buffer.moveStr(x, segments[i].c_str(), color, size.x - x);
        if (i + 1 < segments.size() && x < size_t(size.x))
            x += buffer.moveStr(x, " > ", getColor(6), size.x - x);
    }
    writeLine(0, 0, size.x, 1, buffer);
}

void TBreadcrumbs::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (!isInteractive(*this) || segments.empty())
        return;
    if (moveSelection(event, segments.size(), selected))
    {
        drawView();
        clearEvent(event);
        return;
    }
    if (event.what == evMouseDown)
    {
        int x = makeLocal(event.mouse.where).x;
        auto index = itemAt(segments, x, [](const std::string &label) { return label.c_str(); }, 3);
        if (index == segments.size())
            return;
        selected = index;
        drawView();
    }
    else if (event.what != evKeyDown || event.keyDown.keyCode != kbEnter)
        return;
    clearEvent(event);
    notifyWidget(*this, command);
}

TToast::TToast(const TRect &bounds, uint timeoutMs) : TView(bounds), timeout(timeoutMs)
{
    eventMask = evBroadcast;
    hide();
}

void TToast::updateTimer()
{
    if (timeout && (state & sfVisible) && (state & sfExposed))
    {
        if (!timer)
            timer = setTimer(timeout);
    }
    else if (timer)
    {
        killTimer(timer);
        timer = nullptr;
    }
}

void TToast::showText(TStringView text)
{
    if (timer)
    {
        killTimer(timer);
        timer = nullptr;
    }
    caption = ownedText(text);
    show();
    updateTimer();
    drawView();
}

void TToast::draw()
{
    size_t start = 0;
    for (short row = 0; row < size.y; ++row)
    {
        size_t end = caption.find('\n', start);
        paintLine(*this, row, TStringView(caption.data() + start, std::min(end, caption.size()) - start),
                  getColor(7));
        start = end == std::string::npos ? caption.size() : end + 1;
    }
}

void TToast::handleEvent(TEvent &event)
{
    if (event.what == evBroadcast && event.message.command == cmTimerExpired &&
        timer && event.message.infoPtr == timer)
    {
        timer = nullptr;
        hide();
        clearEvent(event);
    }
}

void TToast::setState(ushort mask, Boolean enable)
{
    TView::setState(mask, enable);
    updateTimer();
}

void TToast::shutDown()
{
    hide();
    updateTimer();
    TView::shutDown();
}

TTooltip::TTooltip(const TRect &bounds, TStringView aText, uint delayMs) :
    TToast(bounds, 0), text(ownedText(aText)), delay(delayMs)
{
}

void TTooltip::setHovered(bool value)
{
    if (hovered == value)
        return;
    hovered = value;
    if (hovered)
    {
        pending = setTimer(delay);
        if (!pending)
            showText(text.c_str());
    }
    else
    {
        if (pending)
            killTimer(pending);
        pending = nullptr;
        hide();
    }
}

void TTooltip::handleEvent(TEvent &event)
{
    if (event.what == evBroadcast && event.message.command == cmTimerExpired &&
        pending && event.message.infoPtr == pending)
    {
        pending = nullptr;
        if (hovered)
            showText(text.c_str());
        clearEvent(event);
    }
    else
        TToast::handleEvent(event);
}

void TTooltip::shutDown()
{
    setHovered(false);
    TToast::shutDown();
}
