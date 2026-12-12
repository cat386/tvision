#define Uses_TButton
#define Uses_TDrawBuffer
#define Uses_TKeys
#define Uses_TText
#include "widgetsimpl.h"

using namespace tvision::widget_detail;

TTabView::TTabView(const TRect &bounds) : TGroup(bounds)
{
    // The group draws its own header. A child-only group buffer would cover
    // it when TGroup::draw flushes the buffer.
    options &= ~ofBuffered;
    options |= ofSelectable | ofFirstClick | ofPreProcess;
}

TGroup &TTabView::addTab(TStringView title)
{
    auto page = std::make_unique<TGroup>(TRect(0, 1, size.x, std::max(1, size.y)));
    page->options &= ~ofBuffered;
    page->options |= ofSelectable;
    page->growMode = gfGrowHiX | gfGrowHiY;
    page->hide();
    pages.push_back({ownedText(title), page.get(), true});
    insert(page.release());
    if (active == size_t(-1))
        selectTab(0);
    return *pages.back().view;
}

bool TTabView::selectTab(size_t index)
{
    if (index >= pages.size() || !pages[index].enabled)
        return false;
    if (active != index)
    {
        if (active < pages.size())
            pages[active].view->hide();
        active = index;
        pages[active].view->show();
        setCurrent(pages[active].view, normalSelect);
        drawView();
    }
    return true;
}

void TTabView::setTabEnabled(size_t index, bool enabled)
{
    if (index >= pages.size())
        return;
    pages[index].enabled = enabled;
    if (!enabled && index == active)
    {
        pages[index].view->hide();
        active = size_t(-1);
        for (size_t i = 0; i < pages.size(); ++i)
            if (TTabView::selectTab(i))
                break;
    }
    else if (enabled && active == size_t(-1))
        TTabView::selectTab(index);
    drawView();
}

void TTabView::draw()
{
    if (size.x > 0 && size.y > 0)
    {
        TDrawBuffer buffer;
        buffer.moveChar(0, ' ', getColor(6), size.x);
        size_t x = 0;
        for (size_t i = 0; i < pages.size() && x < size_t(size.x); ++i)
        {
            std::string label = " " + pages[i].title + " ";
            TColorAttr color = getColor(!pages[i].enabled ? 4 : i == active ? 7 : 6);
            x += buffer.moveStr(x, label.c_str(), color, size.x - x);
        }
        writeLine(0, 0, size.x, 1, buffer);
    }
    TGroup::draw();
}

void TTabView::handleEvent(TEvent &event)
{
    if (isInteractive(*this) && !pages.empty())
    {
        if (event.what == evMouseDown)
        {
            auto point = makeLocal(event.mouse.where);
            if (point.y == 0)
            {
                focus();
                selectTab(itemAt(pages, point.x, [](const Page &page) { return page.title.c_str(); }, 2));
                clearEvent(event);
                return;
            }
        }
        if ((state & sfFocused) && event.what == evKeyDown &&
            (event.keyDown.keyCode == kbCtrlPgUp || event.keyDown.keyCode == kbCtrlPgDn))
        {
            size_t index = active < pages.size() ? active : 0;
            for (size_t i = 0; i < pages.size(); ++i)
            {
                if (event.keyDown.keyCode == kbCtrlPgUp)
                    index = index ? index - 1 : pages.size() - 1;
                else
                    index = (index + 1) % pages.size();
                if (selectTab(index))
                    break;
            }
            clearEvent(event);
            return;
        }
    }
    if (!owner || owner->phase != phPreProcess)
        TGroup::handleEvent(event);
}

Boolean TTabView::valid(ushort command)
{
    return active < pages.size() ? pages[active].view->valid(command) : Boolean(True);
}

TWizard::TWizard(const TRect &bounds) : TTabView(bounds)
{
}

bool TWizard::selectTab(size_t index)
{
    if (active < pages.size() && index != active)
    {
        if (index > active && (index - active != 1 || !valid(cmOK)))
            return false;
        if (index < active && active - index != 1)
            return false;
    }
    return TTabView::selectTab(index);
}

bool TWizard::nextStep()
{
    return active < pages.size() && selectTab(active + 1);
}

bool TWizard::previousStep()
{
    return active < pages.size() && active > 0 && selectTab(active - 1);
}

void TWizard::handleEvent(TEvent &event)
{
    if ((state & sfFocused) && event.what == evKeyDown && (event.keyDown.keyCode == kbCtrlPgUp ||
                                   event.keyDown.keyCode == kbCtrlPgDn))
    {
        if (event.keyDown.keyCode == kbCtrlPgUp)
            previousStep();
        else
            nextStep();
        clearEvent(event);
    }
    else
        TTabView::handleEvent(event);
}

namespace
{
const ushort wizardBack = 0xffd0;
const ushort wizardNext = 0xffd1;
}

TWizardDialog::TWizardDialog(const TRect &bounds, const char *title) :
    TWindowInit(&TDialog::initFrame), TDialog(bounds, title),
    wizard(new TWizard(TRect(2, 1, size.x - 2, size.y - 3)))
{
    insert(wizard);
    insert(new TButton(TRect(2, size.y - 3, 12, size.y - 1), "~B~ack", wizardBack, bfNormal));
    insert(new TButton(TRect(13, size.y - 3, 23, size.y - 1), "~N~ext", wizardNext, bfDefault));
    insert(new TButton(TRect(24, size.y - 3, 34, size.y - 1), "Cancel", cmCancel, bfNormal));
    setCurrent(wizard, normalSelect);
}

void TWizardDialog::handleEvent(TEvent &event)
{
    if (event.what == evCommand && (event.message.command == wizardBack ||
                                    event.message.command == wizardNext))
    {
        if (event.message.command == wizardBack)
            wizard->previousStep();
        else if (wizard->tabCount() && wizard->activeTab() + 1 == wizard->tabCount())
            endModal(cmOK);
        else
            wizard->nextStep();
        clearEvent(event);
    }
    else
        TDialog::handleEvent(event);
}

TSplitter::TSplitter(const TRect &bounds, TView *first, TView *second, bool aVertical) :
    TGroup(bounds), firstPane(first), secondPane(second), vertical(aVertical)
{
    options &= ~ofBuffered;
    options |= ofSelectable | ofFirstClick;
    if (firstPane)
        insert(firstPane);
    if (secondPane)
        insert(secondPane);
    setPosition((vertical ? size.x : size.y) / 2);
}

void TSplitter::setPosition(int value)
{
    int extent = std::max(0, vertical ? size.x : size.y);
    split = extent < 3 ? extent / 2 : bounded(value, 1, extent - 2);
    int secondStart = std::min(split + 1, extent);
    if (firstPane)
        firstPane->changeBounds(vertical ? TRect(0, 0, split, size.y) : TRect(0, 0, size.x, split));
    if (secondPane)
        secondPane->changeBounds(vertical ? TRect(secondStart, 0, size.x, size.y) :
                                            TRect(0, secondStart, size.x, size.y));
    drawView();
}

void TSplitter::changeBounds(const TRect &bounds)
{
    TGroup::changeBounds(bounds);
    setPosition(split);
}

void TSplitter::draw()
{
    if (size.x > 0 && size.y > 0)
    {
        TDrawBuffer buffer;
        if (vertical)
        {
            buffer.moveStr(0, "\xe2\x94\x82", controlColor(*this), 1);
            writeLine(split, 0, 1, size.y, buffer);
        }
        else
        {
            for (int x = 0; x < size.x; ++x)
                buffer.moveStr(x, "\xe2\x94\x80", controlColor(*this), 1);
            writeLine(0, split, size.x, 1, buffer);
        }
    }
    TGroup::draw();
}

void TSplitter::handleEvent(TEvent &event)
{
    if (isInteractive(*this) && event.what == evMouseDown)
    {
        auto axis = [this](TPoint p) { return vertical ? p.x : p.y; };
        if (axis(makeLocal(event.mouse.where)) == split)
        {
            focus();
            while (mouseEvent(event, evMouseMove))
                setPosition(axis(makeLocal(event.mouse.where)));
            clearEvent(event);
            return;
        }
    }
    TGroup::handleEvent(event);
}
