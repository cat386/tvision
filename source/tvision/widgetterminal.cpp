#define Uses_TDrawBuffer
#define Uses_TKeys
#define Uses_TText
#include "widgetsimpl.h"
#include <tvision/internal/widgetpty.h>

#include <array>

using namespace tvision::widget_detail;

struct TInteractiveTerminal::State
{
    std::unique_ptr<tvision::WidgetPty> process;
    std::vector<TScreenCell> cells;
    int width = 1, height = 1;
    int x = 0, y = 0, savedX = 0, savedY = 0;
    TColorAttr color {0x07};
    bool cursorVisible = true;

    enum Parser { Text, Escape, Csi, ControlString, ControlEscape };
    Parser parser = Text;
    std::array<int, 16> parameters {};
    size_t parameterCount = 1;
    bool privateMode = false;
    std::array<char, 4> utf8 {};
    size_t utfLength = 0, utfRemaining = 0;

    TSpan<TScreenCell> row(int index)
    {
        return {cells.data() + index * width, size_t(width)};
    }

    void resize(int cols, int rows)
    {
        int newWidth = bounded(cols, 1, 512), newHeight = bounded(rows, 1, 256);
        if (width != newWidth || height != newHeight || cells.empty())
        {
            std::vector<TScreenCell> resized(size_t(newWidth) * newHeight);
            TText::drawChar({resized.data(), resized.size()}, ' ', color);
            if (!cells.empty())
                for (int i = 0; i < std::min(height, newHeight); ++i)
                    std::copy_n(row(i).data(), std::min(width, newWidth), resized.data() + i * newWidth);
            cells = std::move(resized);
            width = newWidth;
            height = newHeight;
            x = bounded(x, 0, width - 1);
            y = bounded(y, 0, height - 1);
        }
        if (process)
            process->resize(width, height);
    }

    void newline()
    {
        if (y + 1 < height)
            ++y;
        else
        {
            std::move(cells.begin() + width, cells.end(), cells.begin());
            TText::drawChar(row(height - 1), ' ', color);
        }
    }

    void put(TStringView text)
    {
        size_t charWidth = TText::width(text);
        if (charWidth && x + int(charWidth) > width)
        {
            x = 0;
            newline();
        }
        size_t cell = size_t(x), byte = 0;
        TText::drawOne(row(y), cell, text, byte, color);
        x = int(cell);
    }

    void restore()
    {
        x = bounded(savedX, 0, width - 1);
        y = bounded(savedY, 0, height - 1);
    }

    void erase(size_t first, size_t last)
    {
        if (first < last)
            TText::drawChar({cells.data() + first, last - first}, ' ', color);
    }

    void style()
    {
        for (size_t i = 0; i < parameterCount; ++i)
        {
            int p = parameters[i];
            if (!p)
                color = TColorAttr(0x07);
            else if (p == 1)
                color.setStyle(color.getStyle() | slBold);
            else if (p == 4)
                color.setStyle(color.getStyle() | slUnderline);
            else if (p == 7)
                color.setStyle(color.getStyle() | slReverse);
            else if (p == 22)
                color.setStyle(color.getStyle() & ~slBold);
            else if (p == 24)
                color.setStyle(color.getStyle() & ~slUnderline);
            else if (p == 27)
                color.setStyle(color.getStyle() & ~slReverse);
            else if (p >= 30 && p <= 37)
                color.setForeground(TColorXTerm(uint8_t(p - 30)));
            else if (p >= 40 && p <= 47)
                color.setBackground(TColorXTerm(uint8_t(p - 40)));
            else if (p >= 90 && p <= 97)
                color.setForeground(TColorXTerm(uint8_t(p - 82)));
            else if (p >= 100 && p <= 107)
                color.setBackground(TColorXTerm(uint8_t(p - 92)));
            else if (p == 39)
                color.setForeground(TColorXTerm(7));
            else if (p == 49)
                color.setBackground(TColorXTerm(0));
            else if ((p == 38 || p == 48) && i + 2 < parameterCount && parameters[i + 1] == 5)
            {
                auto attr = TColorXTerm(uint8_t(std::min(parameters[i + 2], 255)));
                if (p == 38)
                    color.setForeground(attr);
                else
                    color.setBackground(attr);
                i += 2;
            }
            else if ((p == 38 || p == 48) && i + 4 < parameterCount && parameters[i + 1] == 2)
            {
                auto component = [&](size_t n) { return uint8_t(std::min(parameters[i + n], 255)); };
                TColorRGB rgb(component(2), component(3), component(4));
                if (p == 38)
                    color.setForeground(rgb);
                else
                    color.setBackground(rgb);
                i += 4;
            }
        }
    }

    void csi(char command)
    {
        int first = parameters[0];
        int amount = std::max(1, first);
        int cellX = std::min(x, width - 1);
        size_t at = size_t(y) * width + cellX;
        if (privateMode)
        {
            if (command == 'h' || command == 'l')
                for (size_t i = 0; i < parameterCount; ++i)
                    if (parameters[i] == 25)
                        cursorVisible = command == 'h';
            return;
        }
        switch (command)
        {
            case 'A': y = std::max(0, y - amount); x = cellX; break;
            case 'B': y = std::min(height - 1, y + amount); x = cellX; break;
            case 'C': x = std::min(width - 1, x + amount); break;
            case 'D': x = std::max(0, cellX - amount); break;
            case 'G': x = std::min(width - 1, amount - 1); break;
            case 'd': y = std::min(height - 1, amount - 1); break;
            case 'H':
            case 'f':
                y = std::min(height - 1, amount - 1);
                x = bounded(parameters[1] - 1, 0, width - 1);
                break;
            case 'J':
                if (first == 0) erase(at, cells.size());
                else if (first == 1) erase(0, at + 1);
                else if (first == 2 || first == 3) erase(0, cells.size());
                break;
            case 'K':
                if (first == 0) erase(at, size_t(y + 1) * width);
                else if (first == 1) erase(size_t(y) * width, at + 1);
                else if (first == 2) erase(size_t(y) * width, size_t(y + 1) * width);
                break;
            case 'X': erase(at, at + std::min(amount, width - cellX)); break;
            case 'm': style(); break;
            case 's': savedX = cellX; savedY = y; break;
            case 'u': restore(); break;
        }
    }

    void consume(unsigned char ch)
    {
        if (parser == ControlString)
        {
            if (ch == 7)
                parser = Text;
            else if (ch == 27)
                parser = ControlEscape;
            return;
        }
        if (parser == ControlEscape)
        {
            parser = ch == '\\' ? Text : ControlString;
            return;
        }
        if (ch == 27)
        {
            utfRemaining = utfLength = 0;
            parser = Escape;
            return;
        }
        if (parser == Escape)
        {
            parser = Text;
            if (ch == '[')
            {
                parameters.fill(0);
                parameterCount = 1;
                privateMode = false;
                parser = Csi;
            }
            else if (ch == ']' || ch == 'P' || ch == '_' || ch == '^')
                parser = ControlString;
            else if (ch == '7')
            {
                savedX = x;
                savedY = y;
            }
            else if (ch == '8')
                restore();
            else if (ch == 'c')
            {
                color = TColorAttr(0x07);
                erase(0, cells.size());
                x = y = 0;
            }
            return;
        }
        if (parser == Csi)
        {
            if (ch >= '0' && ch <= '9')
            {
                auto &field = parameters[parameterCount - 1];
                field = std::min(field * 10 + ch - '0', 32767);
            }
            else if (ch == ';' || ch == ':')
                parameterCount = std::min(parameterCount + 1, parameters.size());
            else if (ch == '?')
                privateMode = true;
            else if (ch >= 0x40 && ch <= 0x7e)
            {
                csi(char(ch));
                parser = Text;
            }
            return;
        }
        if (utfRemaining)
        {
            if ((ch & 0xc0) == 0x80)
            {
                utf8[utfLength++] = char(ch);
                if (!--utfRemaining)
                    put({utf8.data(), utfLength});
                return;
            }
            put("\xef\xbf\xbd");
            utfRemaining = 0;
        }
        switch (ch)
        {
            case '\r': x = 0; return;
            case '\n': case '\v': case '\f': x = std::min(x, width - 1); newline(); return;
            case '\b': x = std::max(0, x - 1); return;
            case '\t': x = std::min(width - 1, (x / 8 + 1) * 8); return;
        }
        if (ch >= 0x20 && ch < 0x7f)
        {
            char byte = char(ch);
            put({&byte, 1});
        }
        else if (ch >= 0xc2 && ch <= 0xf4)
        {
            utf8[0] = char(ch);
            utfLength = 1;
            utfRemaining = ch < 0xe0 ? 1 : ch < 0xf0 ? 2 : 3;
        }
        else if (ch >= 0x80)
            put("\xef\xbf\xbd");
    }
};

TInteractiveTerminal::TInteractiveTerminal(const TRect &bounds) :
    TView(bounds), terminal(std::make_unique<State>())
{
    options |= ofSelectable | ofFirstClick;
    eventMask |= evBroadcast;
    terminal->resize(size.x, size.y);
}

TInteractiveTerminal::~TInteractiveTerminal() = default;

bool TInteractiveTerminal::start(const std::vector<std::string> &arguments)
{
    stop();
    terminal = std::make_unique<State>();
    terminal->resize(size.x, size.y);
    terminal->process = tvision::WidgetPty::start(arguments, terminal->width, terminal->height);
    updateTimer();
    drawView();
    return isRunning();
}

void TInteractiveTerminal::stop()
{
    terminal->process.reset();
    updateTimer();
    hideCursor();
}

bool TInteractiveTerminal::isRunning() const noexcept
{
    return bool(terminal->process);
}

bool TInteractiveTerminal::sendInput(TStringView text)
{
    return isRunning() && (text.empty() || terminal->process->queueInput(text.data(), text.size()));
}

void TInteractiveTerminal::pollOutput()
{
    bool changed = false;
    for (int i = 0; isRunning() && i < 8; ++i)
    {
        char buffer[4096];
        int count = terminal->process->readOutput(buffer, sizeof(buffer));
        if (count <= 0)
        {
            if (count < 0)
                stop();
            break;
        }
        for (int index = 0; index < count; ++index)
            terminal->consume(static_cast<unsigned char>(buffer[index]));
        changed = true;
    }
    if (changed)
    {
        setCursor(std::min(terminal->x, terminal->width - 1), terminal->y);
        if (isRunning() && terminal->cursorVisible)
            showCursor();
        else
            hideCursor();
        drawView();
    }
}

void TInteractiveTerminal::updateTimer()
{
    if (isRunning() && (state & (sfExposed | sfVisible)) == (sfExposed | sfVisible))
    {
        if (!timer)
            timer = setTimer(33, 33);
    }
    else if (timer)
    {
        killTimer(timer);
        timer = nullptr;
    }
}

void TInteractiveTerminal::draw()
{
    int width = std::min(size.x, terminal->width);
    int height = std::min(size.y, terminal->height);
    if (width <= 0 || height <= 0)
        return;
    for (int row = 0; row < height; ++row)
        writeLine(0, row, width, 1, terminal->row(row).data());
}

void TInteractiveTerminal::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (event.what == evBroadcast && event.message.command == cmTimerExpired &&
        timer && event.message.infoPtr == timer)
    {
        pollOutput();
        clearEvent(event);
    }
    else if (event.what == evKeyDown && isInteractive(*this) && isRunning())
    {
        TStringView input = event.keyDown.getText();
        char control;
        switch (event.keyDown.keyCode)
        {
            case kbEsc: return; // Let the containing dialog close.
            case kbEnter: input = "\r"; break;
            case kbTab: input = "\t"; break;
            case kbBack: input = "\x7f"; break;
            case kbUp: input = "\x1b[A"; break;
            case kbDown: input = "\x1b[B"; break;
            case kbRight: input = "\x1b[C"; break;
            case kbLeft: input = "\x1b[D"; break;
            case kbHome: input = "\x1b[H"; break;
            case kbEnd: input = "\x1b[F"; break;
            case kbIns: input = "\x1b[2~"; break;
            case kbDel: input = "\x1b[3~"; break;
            case kbPgUp: input = "\x1b[5~"; break;
            case kbPgDn: input = "\x1b[6~"; break;
            default:
                if (input.empty() && event.keyDown.keyCode >= kbCtrlA &&
                    event.keyDown.keyCode <= kbCtrlZ)
                {
                    control = char(event.keyDown.keyCode);
                    input = {&control, 1};
                }
                break;
        }
        if (!input.empty() && sendInput(input))
            clearEvent(event);
    }
}

void TInteractiveTerminal::changeBounds(const TRect &bounds)
{
    // TView::changeBounds calls drawView, so resize the backing grid first.
    terminal->resize(bounds.b.x - bounds.a.x, bounds.b.y - bounds.a.y);
    TView::changeBounds(bounds);
}

void TInteractiveTerminal::setState(ushort mask, Boolean enable)
{
    TView::setState(mask, enable);
    updateTimer();
}

void TInteractiveTerminal::shutDown()
{
    stop();
    TView::shutDown();
}
