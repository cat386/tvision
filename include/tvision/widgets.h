#ifndef TVISION_WIDGETS_H
#define TVISION_WIDGETS_H

#define Uses_TView
#define Uses_TGroup
#define Uses_TRect
#define Uses_TEvent
#define Uses_TInputLine
#define Uses_TDialog
#include <tvision/tv.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// The one-line controls use the first row of their bounds. Interactive
// controls send their configured command to their owner as evBroadcast,
// with infoPtr pointing to the control. A zero command disables notification.

class TProgressBar : public TView
{
public:
    TProgressBar(const TRect &, int minimum, int maximum);
    void setValue(int);
    int value() const noexcept { return current; }
    void draw() override;

protected:
    double fraction() const noexcept;
    virtual TColorAttr fillColor();

private:
    int low, high, current;
};

class TGauge : public TProgressBar
{
public:
    TGauge(const TRect &, int minimum, int maximum,
           unsigned warningPercent = 70, unsigned criticalPercent = 90);

protected:
    TColorAttr fillColor() override;

private:
    unsigned warning, critical;
};

class TSlider : public TView
{
public:
    TSlider(const TRect &, int minimum, int maximum, ushort command = 0);
    void setValue(int);
    void setSteps(unsigned step, unsigned pageStep);
    int value() const noexcept { return current; }
    void draw() override;
    void handleEvent(TEvent &) override;

private:
    int low, high, current;
    ushort command;
    unsigned step = 1, pageStep;
    int trackWidth() const noexcept;
};

class TRating : public TView
{
public:
    TRating(const TRect &, unsigned maximum, ushort command = 0);
    void setValue(unsigned);
    unsigned value() const noexcept { return current; }
    void draw() override;
    void handleEvent(TEvent &) override;

private:
    unsigned maximum, current = 0;
    ushort command;
};

class TSpinner : public TView
{
public:
    TSpinner(const TRect &);
    void start(TStringView text);
    void finish(bool success, TStringView text);
    void stop();
    void draw() override;
    void handleEvent(TEvent &) override;
    void setState(ushort, Boolean) override;
    void shutDown() override;

private:
    void updateTimer();
    std::string caption;
    TTimerId timer = nullptr;
    unsigned frame = 0;
    char result = ' ';
    bool running = false;
};

class TLine : public TView
{
public:
    TLine(const TRect &, bool vertical = false, bool doubleLine = false);
    void draw() override;

private:
    bool vertical, doubleLine;
};

class TColoredText : public TView
{
public:
    TColoredText(const TRect &, TStringView, TColorAttr);
    void setText(TStringView);
    void draw() override;

private:
    std::string text;
    TColorAttr color;
};

class TSparkline : public TView
{
public:
    TSparkline(const TRect &);
    void setValues(std::vector<int>);
    void draw() override;

private:
    std::vector<int> values;
};

class TBarChart : public TView
{
public:
    struct Bar { std::string label; unsigned value; };
    TBarChart(const TRect &);
    void setBars(std::vector<Bar>);
    void draw() override;

private:
    std::vector<Bar> bars;
};

class TToolbar : public TView
{
public:
    struct Item { std::string label; ushort command; };
    TToolbar(const TRect &, std::vector<Item>);
    void draw() override;
    void handleEvent(TEvent &) override;

private:
    std::vector<Item> items;
    size_t current = 0;
};

class TBreadcrumbs : public TView
{
public:
    TBreadcrumbs(const TRect &, std::vector<std::string>, ushort command = 0);
    void setSegments(std::vector<std::string>);
    size_t current() const noexcept { return selected; }
    void draw() override;
    void handleEvent(TEvent &) override;

private:
    std::vector<std::string> segments;
    size_t selected = 0;
    ushort command;
};

class TInputLong : public TInputLine
{
public:
    TInputLong(const TRect &, long minimum, long maximum);
    void setValue(long);
    bool getValue(long &) const noexcept;
    Boolean valid(ushort) override;

protected:
    long minimum, maximum;
};

class TSpinBox : public TInputLong
{
public:
    TSpinBox(const TRect &, long minimum, long maximum, ushort command = 0);
    void handleEvent(TEvent &) override;

private:
    ushort command;
};

// Time and duration values are expressed in seconds. Text accepts H:MM
// and H:MM:SS; TimePicker uses the range 00:00:00 through 23:59:59.
class TDurationEdit : public TInputLine
{
public:
    TDurationEdit(const TRect &, uint32_t maximumSeconds = UINT32_MAX);
    bool getSeconds(uint32_t &) const noexcept;
    void setSeconds(uint32_t);
    Boolean valid(ushort) override;

private:
    uint32_t maximumSeconds;
};

class TTimePicker : public TDurationEdit
{
public:
    explicit TTimePicker(const TRect &);
};

class TTabView : public TGroup
{
public:
    explicit TTabView(const TRect &);
    // Creates an owned page. Insert controls using page-local coordinates.
    TGroup &addTab(TStringView title);
    size_t activeTab() const noexcept { return active; }
    size_t tabCount() const noexcept { return pages.size(); }
    virtual bool selectTab(size_t);
    void setTabEnabled(size_t, bool);
    void draw() override;
    void handleEvent(TEvent &) override;
    Boolean valid(ushort) override;

protected:
    struct Page { std::string title; TGroup *view; bool enabled; };
    std::vector<Page> pages;
    size_t active = size_t(-1);
};

class TWizard : public TTabView
{
public:
    explicit TWizard(const TRect &);
    TGroup &addStep(TStringView title) { return addTab(title); }
    bool nextStep();
    bool previousStep();
    bool selectTab(size_t) override;
    void handleEvent(TEvent &) override;
};

class TWizardDialog : public TDialog
{
public:
    TWizardDialog(const TRect &, const char *title);
    TGroup &addStep(TStringView title) { return wizard->addStep(title); }
    void handleEvent(TEvent &) override;

private:
    TWizard *wizard;
};

// Owns two child panes. Position is the local coordinate of the separator.
class TSplitter : public TGroup
{
public:
    TSplitter(const TRect &, TView *first, TView *second, bool vertical = true);
    void setPosition(int);
    int position() const noexcept { return split; }
    void changeBounds(const TRect &) override;
    void draw() override;
    void handleEvent(TEvent &) override;

private:
    TView *firstPane;
    TView *secondPane;
    bool vertical;
    int split = 0;
};

// Read-only hex and ASCII view. Arrow keys, Page Up/Down, Home and End
// scroll through the supplied byte buffer.
class THexView : public TView
{
public:
    explicit THexView(const TRect &);
    void setBytes(std::vector<uint8_t>);
    void draw() override;
    void handleEvent(TEvent &) override;

private:
    size_t columns() const noexcept;
    std::vector<uint8_t> bytes;
    size_t top = 0;
};

struct TCalendarDate
{
    int year, month, day;
};

class TCalendar : public TView
{
public:
    TCalendar(const TRect &, TCalendarDate, ushort command = 0);
    TCalendarDate date() const noexcept { return selected; }
    bool setDate(TCalendarDate);
    void draw() override;
    void handleEvent(TEvent &) override;

private:
    TCalendarDate selected {2000, 1, 1};
    ushort command;
};

class TCalendarPopup : public TDialog
{
public:
    TCalendarPopup(const TRect &, TCalendarDate);
    TCalendarDate date() const noexcept { return calendar->date(); }
    void handleEvent(TEvent &) override;

private:
    TCalendar *calendar;
};

class TDatePicker : public TInputLine
{
public:
    TDatePicker(const TRect &, TCalendarDate);
    bool setDate(TCalendarDate);
    bool getDate(TCalendarDate &) const noexcept;
    Boolean valid(ushort) override;
    void handleEvent(TEvent &) override;
};

// A scrollable data grid. Column widths are expressed in screen cells.
class TDataTable : public TView
{
public:
    struct Column { std::string title; unsigned width; };
    using Row = std::vector<std::string>;

    TDataTable(const TRect &, std::vector<Column>, ushort command = 0);
    void setRows(std::vector<Row>);
    size_t selectedRow() const noexcept { return selected; }
    void selectRow(size_t);
    void draw() override;
    void handleEvent(TEvent &) override;

protected:
    std::vector<Column> columns;
    std::vector<Row> rows;
    virtual TColorAttr rowColor(size_t row);

private:
    void revealSelection();
    size_t selected = 0, top = 0;
    ushort command;
};

class TPropertyGrid : public TDataTable
{
public:
    enum Kind { Text, BooleanValue, Choice, ReadOnly };
    struct Property {
        std::string name, value;
        Kind kind = Text;
        std::vector<std::string> choices;
    };

    TPropertyGrid(const TRect &, unsigned nameWidth, ushort command = 0);
    void setProperties(std::vector<Property>);
    const std::vector<Property> &properties() const noexcept { return entries; }
    void handleEvent(TEvent &) override;

private:
    std::vector<Property> entries;
    ushort command;
};

class TCommandPalette : public TDialog
{
public:
    struct Item { std::string label; ushort command; };
    TCommandPalette(const TRect &, std::vector<Item>);
    // After execView returns cmOK, this is the application's selected command.
    ushort selectedCommand() const noexcept { return chosen; }
    void handleEvent(TEvent &) override;

private:
    void updateMatches();
    TInputLine *query;
    TDataTable *matches;
    std::vector<Item> items;
    std::vector<size_t> filtered;
    ushort chosen = 0;
};

class TDiffView : public TDataTable
{
public:
    explicit TDiffView(const TRect &);
    void compare(TStringView left, TStringView right);

protected:
    TColorAttr rowColor(size_t row) override;
};

// A read-only viewer for headings, quotes, lists and fenced code.
class TMarkdownViewer : public TView
{
public:
    TMarkdownViewer(const TRect &, TStringView text);
    void setText(TStringView);
    void draw() override;
    void handleEvent(TEvent &) override;
    void changeBounds(const TRect &) override;

private:
    struct Line { std::string text; unsigned color; };
    std::vector<Line> lines;
    std::vector<Line> wrapped;
    size_t top = 0;
    void wrapLines(int width);
};

// Insert into an exposed group. The view hides itself after the timeout
// and can be shown again with a new caption.
class TToast : public TView
{
public:
    TToast(const TRect &, uint timeoutMs = 2500);
    void showText(TStringView);
    void draw() override;
    void handleEvent(TEvent &) override;
    void setState(ushort, Boolean) override;
    void shutDown() override;

private:
    void updateTimer();
    std::string caption;
    const uint timeout;
    TTimerId timer = nullptr;
};

// A tooltip owns no target; link it to the target's evMouseMove events by
// calling setHovered from the owner. The target retains keyboard focus.
class TTooltip : public TToast
{
public:
    TTooltip(const TRect &, TStringView, uint delayMs = 600);
    void setHovered(bool);
    void handleEvent(TEvent &) override;
    void shutDown() override;

private:
    std::string text;
    const uint delay;
    TTimerId pending = nullptr;
    bool hovered = false;
};

// Runs an interactive child attached to a pseudoterminal. Arguments are
// separate UTF-8 strings. The first argument is the executable to launch.
class TInteractiveTerminal : public TView
{
public:
    explicit TInteractiveTerminal(const TRect &);
    ~TInteractiveTerminal() override;

    bool start(const std::vector<std::string> &arguments);
    void stop();
    bool isRunning() const noexcept;
    bool sendInput(TStringView);
    void pollOutput();

    void draw() override;
    void handleEvent(TEvent &) override;
    void changeBounds(const TRect &) override;
    void setState(ushort, Boolean) override;
    void shutDown() override;

private:
    struct State;
    std::unique_ptr<State> terminal;
    TTimerId timer = nullptr;
    void updateTimer();
};

#endif
