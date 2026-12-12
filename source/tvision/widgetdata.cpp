#define Uses_MsgBox
#define Uses_TDrawBuffer
#define Uses_TKeys
#define Uses_TText
#include "widgetsimpl.h"

#include <cctype>
#include <climits>
#include <cstdio>

using namespace tvision::widget_detail;

THexView::THexView(const TRect &bounds) : TView(bounds)
{
    options |= ofSelectable | ofFirstClick;
    eventMask |= evMouseWheel;
}

size_t THexView::columns() const noexcept
{
    return size_t(bounded((size.x - 12) / 4, 1, 16));
}

void THexView::setBytes(std::vector<uint8_t> data)
{
    bytes = std::move(data);
    top = 0;
    drawView();
}

void THexView::draw()
{
    size_t cols = columns();
    for (short row = 0; row < size.y; ++row)
    {
        size_t offset = (top + row) * cols;
        std::string text;
        if (offset < bytes.size())
        {
            char address[24];
            std::snprintf(address, sizeof(address), "%08llX  ", static_cast<unsigned long long>(offset));
            text = address;
            std::string ascii;
            for (size_t i = 0; i < cols; ++i)
            {
                if (i >= bytes.size() - offset)
                {
                    text += "   ";
                    continue;
                }
                unsigned byte = bytes[offset + i];
                char hex[4];
                std::snprintf(hex, sizeof(hex), "%02X ", byte);
                text += hex;
                ascii += byte >= 32 && byte < 127 ? char(byte) : '.';
            }
            text += " " + ascii;
        }
        paintLine(*this, row, text.c_str(), getColor(6));
    }
}

void THexView::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (!isInteractive(*this))
        return;
    size_t cols = columns();
    size_t rows = bytes.size() / cols + (bytes.size() % cols != 0);
    size_t height = size_t(std::max(size.y, 1));
    size_t last = rows > height ? rows - height : 0;
    top = std::min(top, last);
    if (event.what == evMouseWheel)
    {
        if (event.mouse.wheel & mwUp)
            top -= std::min(top, size_t(1));
        else if (event.mouse.wheel & mwDown)
            top += std::min(last - top, size_t(1));
        else
            return;
    }
    else if (event.what == evKeyDown)
    {
        switch (event.keyDown.keyCode)
        {
            case kbUp:   top -= std::min(top, size_t(1)); break;
            case kbDown: top += std::min(last - top, size_t(1)); break;
            case kbPgUp: top -= std::min(top, height); break;
            case kbPgDn: top += std::min(last - top, height); break;
            case kbHome: top = 0; break;
            case kbEnd:  top = last; break;
            default: return;
        }
    }
    else
        return;
    drawView();
    clearEvent(event);
}

namespace
{
size_t visibleRows(const TView &view)
{
    return size_t(std::max(1, view.size.y - 1));
}

bool scrollRows(TEvent &event, size_t &row, size_t last, size_t page)
{
    row = std::min(row, last);
    if (event.what == evMouseWheel)
    {
        if (event.mouse.wheel & mwUp)
            row -= std::min(row, size_t(1));
        else if (event.mouse.wheel & mwDown)
            row += std::min(last - row, size_t(1));
        else
            return false;
    }
    else if (event.what == evKeyDown)
    {
        switch (event.keyDown.keyCode)
        {
            case kbUp:   row -= std::min(row, size_t(1)); break;
            case kbDown: row += std::min(last - row, size_t(1)); break;
            case kbPgUp: row -= std::min(row, page); break;
            case kbPgDn: row += std::min(last - row, page); break;
            case kbHome: row = 0; break;
            case kbEnd:  row = last; break;
            default: return false;
        }
    }
    else
        return false;
    return true;
}

std::vector<std::string> splitWidgetLines(TStringView text)
{
    std::vector<std::string> result;
    size_t start = 0;
    for (size_t end = 0; end <= text.size(); ++end)
        if (end == text.size() || text[end] == '\n')
        {
            size_t length = end - start;
            if (length && text[end - 1] == '\r')
                --length;
            result.push_back(length ? std::string(text.data() + start, length) : std::string());
            start = end + 1;
        }
    return result;
}

bool commandMatches(const std::string &label, const char *query)
{
    for (unsigned char c : label)
        if (*query && std::tolower(c) == std::tolower(static_cast<unsigned char>(*query)))
            ++query;
    return !*query;
}
}

TDataTable::TDataTable(const TRect &bounds, std::vector<Column> aColumns, ushort aCommand) :
    TView(bounds), columns(std::move(aColumns)), command(aCommand)
{
    options |= ofSelectable | ofFirstClick;
    eventMask |= evMouseWheel;
}

void TDataTable::setRows(std::vector<Row> data)
{
    rows = std::move(data);
    selectRow(selected);
}

void TDataTable::selectRow(size_t row)
{
    selected = rows.empty() ? 0 : std::min(row, rows.size() - 1);
    revealSelection();
    drawView();
}

void TDataTable::revealSelection()
{
    size_t page = visibleRows(*this);
    size_t lastTop = rows.size() > page ? rows.size() - page : 0;
    top = std::min(top, lastTop);
    if (selected < top)
        top = selected;
    else if (selected - top >= page)
        top = selected - page + 1;
}

TColorAttr TDataTable::rowColor(size_t row)
{
    return row == selected ? controlColor(*this) : TColorAttr(getColor(6));
}

void TDataTable::draw()
{
    if (size.x <= 0)
        return;
    revealSelection();
    for (short y = 0; y < size.y; ++y)
    {
        size_t row = y ? top + y - 1 : 0;
        TColorAttr color = y && row < rows.size() ? rowColor(row) : TColorAttr(getColor(y ? 6 : 7));
        TDrawBuffer buffer;
        buffer.moveChar(0, ' ', color, size.x);
        unsigned x = 0;
        for (size_t col = 0; col < columns.size() && x < unsigned(size.x); ++col)
        {
            unsigned width = std::min(columns[col].width, unsigned(size.x) - x);
            const std::string *value = nullptr;
            if (!y)
                value = &columns[col].title;
            else if (row < rows.size() && col < rows[row].size())
                value = &rows[row][col];
            if (value && width)
                buffer.moveStr(x, value->c_str(), color, width);
            x += width;
            if (col + 1 < columns.size() && x < unsigned(size.x))
                buffer.moveChar(x++, '|', color, 1);
        }
        writeLine(0, y, size.x, 1, buffer);
    }
}

void TDataTable::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    if (!isInteractive(*this) || rows.empty())
        return;
    if (scrollRows(event, selected, rows.size() - 1, visibleRows(*this)))
    {
        selectRow(selected);
        clearEvent(event);
        return;
    }
    if (event.what == evMouseDown)
    {
        int y = makeLocal(event.mouse.where).y;
        if (y <= 0 || top + size_t(y - 1) >= rows.size())
            return;
        selectRow(top + size_t(y - 1));
        if (!(event.mouse.eventFlags & meDoubleClick))
        {
            clearEvent(event);
            return;
        }
    }
    else if (event.what != evKeyDown || event.keyDown.keyCode != kbEnter)
        return;
    clearEvent(event);
    notifyWidget(*this, command);
}

TPropertyGrid::TPropertyGrid(const TRect &bounds, unsigned nameWidth, ushort aCommand) :
    TDataTable(bounds, {{"Property", nameWidth}, {"Value", USHRT_MAX}}), command(aCommand)
{
}

void TPropertyGrid::setProperties(std::vector<Property> data)
{
    entries = std::move(data);
    std::vector<Row> display;
    display.reserve(entries.size());
    for (const auto &entry : entries)
        display.push_back({entry.name, entry.value});
    setRows(std::move(display));
}

void TPropertyGrid::handleEvent(TEvent &event)
{
    size_t row = selectedRow();
    if (isInteractive(*this) && row < entries.size() && event.what == evKeyDown)
    {
        auto &entry = entries[row];
        bool changed = false;
        ushort key = event.keyDown.keyCode;
        if ((key == ' ' || key == kbF2) && entry.kind == BooleanValue)
        {
            entry.value = entry.value == "true" ? "false" : "true";
            changed = true;
        }
        else if ((key == ' ' || key == kbF2) && entry.kind == Choice && !entry.choices.empty())
        {
            auto pos = std::find(entry.choices.begin(), entry.choices.end(), entry.value);
            if (pos == entry.choices.end() || ++pos == entry.choices.end())
                pos = entry.choices.begin();
            entry.value = *pos;
            changed = true;
        }
        else if (key == kbF2 && entry.kind == Text && owner)
        {
            char value[256];
            std::snprintf(value, sizeof(value), "%s", entry.value.c_str());
            if (inputBox("Edit property", entry.name.c_str(), value, sizeof(value) - 1) == cmOK)
            {
                entry.value = value;
                changed = true;
            }
            else
            {
                clearEvent(event);
                return;
            }
        }
        if (changed)
        {
            rows[row][1] = entry.value;
            drawView();
            clearEvent(event);
            notifyWidget(*this, command);
            return;
        }
    }
    TDataTable::handleEvent(event);
}

namespace
{
const ushort acceptPaletteCommand = 0xffd3;
}

TCommandPalette::TCommandPalette(const TRect &bounds, std::vector<Item> aItems) :
    TWindowInit(&TDialog::initFrame), TDialog(bounds, "Command palette"),
    query(new TInputLine(TRect(2, 1, size.x - 2, 2), 100)),
    matches(new TDataTable(TRect(2, 3, size.x - 2, size.y - 1), {{"Command", USHRT_MAX}}, acceptPaletteCommand)),
    items(std::move(aItems))
{
    options |= ofCentered;
    eventMask |= evBroadcast;
    insert(matches);
    insert(query);
    setCurrent(query, normalSelect);
    updateMatches();
}

void TCommandPalette::updateMatches()
{
    std::vector<TDataTable::Row> display;
    filtered.clear();
    for (size_t i = 0; i < items.size(); ++i)
        if (items[i].command && commandEnabled(items[i].command) && commandMatches(items[i].label, query->data))
        {
            filtered.push_back(i);
            display.push_back({items[i].label});
        }
    matches->setRows(std::move(display));
    matches->selectRow(0);
}

void TCommandPalette::handleEvent(TEvent &event)
{
    if ((event.what == evKeyDown && event.keyDown.keyCode == kbEnter) ||
        (event.what == evBroadcast && event.message.command == acceptPaletteCommand &&
         event.message.infoPtr == matches))
    {
        if (!filtered.empty())
        {
            chosen = items[filtered[matches->selectedRow()]].command;
            endModal(cmOK);
        }
        clearEvent(event);
        return;
    }
    if (event.what == evKeyDown && current == query &&
        (event.keyDown.keyCode == kbUp || event.keyDown.keyCode == kbDown ||
         event.keyDown.keyCode == kbPgUp || event.keyDown.keyCode == kbPgDn))
    {
        matches->handleEvent(event);
        return;
    }
    std::string before = query->data;
    TDialog::handleEvent(event);
    if (before != query->data)
        updateMatches();
}

TDiffView::TDiffView(const TRect &bounds) :
    TDataTable(bounds, {{"Before", unsigned(std::max(1, (bounds.b.x - bounds.a.x - 1) / 2))},
                    {"After", USHRT_MAX}})
{
}

void TDiffView::compare(TStringView left, TStringView right)
{
    auto before = splitWidgetLines(left);
    auto after = splitWidgetLines(right);
    std::vector<Row> display;
    const size_t rightCount = after.size();
    // Bound the work for interactive use. Large inputs fall back to a
    // positional comparison with the same side-by-side display.
    if (before.size() <= 1000000 / rightCount)
    {
        const size_t stride = rightCount + 1;
        std::vector<unsigned> lengths((before.size() + 1) * stride, 0);
        for (size_t i = before.size(); i-- > 0;)
            for (size_t j = rightCount; j-- > 0;)
                lengths[i * stride + j] = before[i] == after[j] ?
                    1 + lengths[(i + 1) * stride + j + 1] :
                    std::max(lengths[(i + 1) * stride + j], lengths[i * stride + j + 1]);
        size_t i = 0, j = 0;
        while (i < before.size() || j < rightCount)
        {
            if (i < before.size() && j < rightCount && before[i] == after[j])
                display.push_back({"  " + before[i++], "  " + after[j++]});
            else if (i < before.size() && (j == rightCount ||
                     lengths[(i + 1) * stride + j] >= lengths[i * stride + j + 1]))
                display.push_back({"- " + before[i++], ""});
            else
                display.push_back({"", "+ " + after[j++]});
        }
    }
    else
        for (size_t i = 0; i < std::max(before.size(), rightCount); ++i)
        {
            bool same = i < before.size() && i < rightCount && before[i] == after[i];
            display.push_back({i < before.size() ? (same ? "  " : "- ") + before[i] : "",
                               i < rightCount ? (same ? "  " : "+ ") + after[i] : ""});
        }
    setRows(std::move(display));
    selectRow(0);
}

TColorAttr TDiffView::rowColor(size_t row)
{
    if (row == selectedRow())
        return TDataTable::rowColor(row);
    if (!rows[row][0].empty() && rows[row][0][0] == '-')
        return TColorAttr(0x4f);
    if (!rows[row][1].empty() && rows[row][1][0] == '+')
        return TColorAttr(0x2f);
    return TDataTable::rowColor(row);
}

TMarkdownViewer::TMarkdownViewer(const TRect &bounds, TStringView text) : TView(bounds)
{
    options |= ofSelectable | ofFirstClick;
    eventMask |= evMouseWheel;
    setText(text);
}

void TMarkdownViewer::setText(TStringView text)
{
    lines.clear();
    top = 0;
    bool code = false;
    for (auto &line : splitWidgetLines(text))
    {
        if (line.compare(0, 3, "```") == 0)
        {
            code = !code;
            continue;
        }
        unsigned color = code ? 7 : 6;
        if (!code)
        {
            size_t marker = line.find_first_not_of('#');
            if (marker > 0 && marker <= 6 && marker < line.size() && line[marker] == ' ')
            {
                line.erase(0, marker + 1);
                color = 7;
            }
            else if (line.compare(0, 2, "> ") == 0)
            {
                line.replace(0, 1, "\xe2\x94\x82");
                color = 7;
            }
            else if (line.compare(0, 2, "- ") == 0 || line.compare(0, 2, "* ") == 0)
                line.replace(0, 1, "\xe2\x80\xa2");
        }
        lines.push_back({std::move(line), color});
    }
    wrapLines(size.x);
    drawView();
}

void TMarkdownViewer::wrapLines(int width)
{
    wrapped.clear();
    if (width <= 0)
        return;
    for (const auto &line : lines)
    {
        size_t start = 0;
        do {
            TStringView rest(line.text.data() + start, line.text.size() - start);
            size_t end = TText::scroll(rest, width, False);
            if (!end && !rest.empty())
                end = TText::next(rest);
            wrapped.push_back({line.text.substr(start, end), line.color});
            start += end;
        } while (start < line.text.size());
    }
}

void TMarkdownViewer::changeBounds(const TRect &bounds)
{
    wrapLines(bounds.b.x - bounds.a.x);
    size_t height = size_t(std::max(1, bounds.b.y - bounds.a.y));
    top = std::min(top, wrapped.size() > height ? wrapped.size() - height : 0);
    TView::changeBounds(bounds);
}

void TMarkdownViewer::draw()
{
    for (short row = 0; row < size.y; ++row)
        if (top + row < wrapped.size())
            paintLine(*this, row, wrapped[top + row].text.c_str(), getColor(wrapped[top + row].color));
        else
            paintLine(*this, row, {}, getColor(6));
}

void TMarkdownViewer::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    size_t height = size_t(std::max(size.y, 1));
    if (isInteractive(*this) &&
        scrollRows(event, top, wrapped.size() > height ? wrapped.size() - height : 0, height))
    {
        drawView();
        clearEvent(event);
    }
}
