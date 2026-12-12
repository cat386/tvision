#define Uses_TApplication
#define Uses_TDeskTop
#define Uses_TKeys
#define Uses_TMenuBar
#define Uses_TSubMenu
#define Uses_TMenuItem
#define Uses_TStatusLine
#define Uses_TStatusDef
#define Uses_TStatusItem
#define Uses_TStaticText
#define Uses_MsgBox
#include <tvision/widgets.h>

#include <cstdio>
#include <cstring>
#include <utility>

namespace
{
enum : ushort {
    cmControls = 200, cmLayout, cmData, cmWizard, cmCalendar, cmCommands, cmTerminal,
    cmSetLevel, cmShowToast, cmToggleSpinner, cmSelectCrumb
};

TRect dialogBounds()
{
    return TRect(0, 0, 70, 21);
}

class ControlsDemo : public TDialog
{
public:
    ControlsDemo() :
        TWindowInit(&TDialog::initFrame), TDialog(dialogBounds(), "Controls"),
        progress(new TProgressBar(TRect(20, 3, 48, 4), 0, 100)),
        gauge(new TGauge(TRect(20, 4, 48, 5), 0, 100)),
        spinner(new TSpinner(TRect(20, 7, 53, 8))),
        toast(new TToast(TRect(42, 17, 67, 19))),
        tooltip(new TTooltip(TRect(35, 8, 68, 9), "Left/Right or drag to adjust"))
    {
        options |= ofCentered;
        eventMask |= evBroadcast | evMouseMove;
        insert(new TColoredText(TRect(2, 1, 57, 2), "Tab selects a control. Esc closes the dialog.", TColorAttr(0x1f)));
        insert(new TStaticText(TRect(2, 2, 19, 9),
                               "Level\nProgress\nGauge\nRating\nSpin box\nActivity\nSigned input"));
        auto *slider = new TSlider(TRect(20, 2, 48, 3), 0, 100, cmSetLevel);
        slider->setValue(74);
        insert(slider);
        progress->setValue(74);
        gauge->setValue(74);
        insert(progress);
        insert(gauge);
        auto *rating = new TRating(TRect(20, 5, 30, 6), 5);
        rating->setValue(3);
        insert(rating);
        auto *spin = new TSpinBox(TRect(20, 6, 34, 7), -10, 10);
        spin->setValue(3);
        insert(spin);
        insert(spinner);
        spinner->start("Working. Use Pause below.");
        auto *numeric = new TInputLong(TRect(20, 8, 34, 9), -1000, 1000);
        numeric->setValue(-42);
        insert(numeric);
        insert(new TLine(TRect(2, 9, 67, 10), false, true));
        auto *spark = new TSparkline(TRect(2, 11, 24, 12));
        spark->setValues({0, 2, 3, 5, 2, 1, 7, 6, 9, 3});
        insert(spark);
        auto *bars = new TBarChart(TRect(26, 10, 67, 14));
        bars->setBars({{"Build", 35}, {"Tests", 87}, {"Examples", 60}});
        insert(bars);
        insert(new TToolbar(TRect(2, 14, 65, 15),
                            {{"Notify", cmShowToast}, {"Pause / resume", cmToggleSpinner}}));
        insert(new TBreadcrumbs(TRect(2, 15, 65, 16), {"Project", "Build", "Examples"}, cmSelectCrumb));
        insert(tooltip);
        insert(toast);
        setCurrent(slider, normalSelect);
    }

    void handleEvent(TEvent &event) override
    {
        if (event.what == evMouseMove)
        {
            TPoint point = makeLocal(event.mouse.where);
            tooltip->setHovered(TRect(20, 2, 48, 3).contains(point));
        }
        if (event.what == evBroadcast && event.message.command == cmSetLevel)
        {
            int value = static_cast<TSlider *>(event.message.infoPtr)->value();
            progress->setValue(value);
            gauge->setValue(value);
            clearEvent(event);
        }
        else if (event.what == evBroadcast && event.message.command == cmSelectCrumb)
        {
            auto index = static_cast<TBreadcrumbs *>(event.message.infoPtr)->current();
            static const char *const paths[] = {"Project", "Project / Build", "Project / Build / Examples"};
            toast->showText(paths[index]);
            clearEvent(event);
        }
        else if (event.what == evCommand && event.message.command == cmShowToast)
        {
            toast->showText("Configuration saved");
            clearEvent(event);
        }
        else if (event.what == evCommand && event.message.command == cmToggleSpinner)
        {
            if (running)
                spinner->finish(true, "Paused");
            else
                spinner->start("Working");
            running = !running;
            clearEvent(event);
        }
        else
            TDialog::handleEvent(event);
    }

private:
    TProgressBar *progress;
    TGauge *gauge;
    TSpinner *spinner;
    TToast *toast;
    TTooltip *tooltip;
    bool running = true;
};

TDialog *makeLayoutDemo()
{
    auto *dialog = new TDialog(dialogBounds(), "Tab view and splitter");
    dialog->options |= ofCentered;
    auto *tabs = new TTabView(TRect(2, 2, 68, 18));
    auto &overview = tabs->addTab("Overview");
    overview.insert(new TStaticText(TRect(0, 2, 65, 5),
                                    "Click a tab or press Ctrl+PgUp / Ctrl+PgDn.\n"
                                    "In the Split pane tab, drag the divider with your mouse."));
    auto &panes = tabs->addTab("Split pane");
    panes.insert(new TSplitter(TRect(0, 1, 66, 13),
                               new TStaticText(TRect(), " Navigation\n\n One\n Two\n Three"),
                               new TStaticText(TRect(), " Content\n\n Drag the divider")));
    tabs->addTab("Disabled");
    tabs->setTabEnabled(2, false);
    dialog->insert(tabs);
    dialog->setCurrent(tabs, TView::normalSelect);
    return dialog;
}

TDialog *makeDataDemo()
{
    auto *dialog = new TDialog(dialogBounds(), "Data views");
    dialog->options |= ofCentered;
    auto *tabs = new TTabView(TRect(2, 1, 68, 19));
    auto *table = new TDataTable(TRect(0, 1, 66, 15),
                             {{"Task", 24}, {"Status", 14}, {"Duration", 12}});
    table->setRows({{"Compile library", "done", "1.2 s"},
                    {"Run tests", "running", "4.8 s"}, {"Build examples", "queued", ""}});
    tabs->addTab("Table").insert(table);
    auto &properties = tabs->addTab("Properties");
    properties.insert(new TStaticText(TRect(0, 1, 66, 2), "F2 edits text. Space toggles booleans and cycles choices."));
    auto *grid = new TPropertyGrid(TRect(0, 3, 66, 14), 22);
    grid->setProperties({{"Project", "tvision", TPropertyGrid::Text, {}},
                         {"Examples", "true", TPropertyGrid::BooleanValue, {}},
                         {"Build type", "Release", TPropertyGrid::Choice, {"Debug", "Release"}},
                         {"Compiler", "C++", TPropertyGrid::ReadOnly, {}}});
    properties.insert(grid);
    auto *hex = new THexView(TRect(0, 1, 66, 15));
    std::vector<uint8_t> bytes;
    for (unsigned i = 0; i < 256; ++i)
        bytes.push_back(uint8_t(i));
    hex->setBytes(std::move(bytes));
    tabs->addTab("Hex dump").insert(hex);
    auto *diff = new TDiffView(TRect(0, 1, 66, 15));
    diff->compare("Build\nCompiler: GCC\nRun examples\nDone",
                  "Build\nCompiler: Clang\nRun tests\nRun examples\nDone");
    tabs->addTab("Diff").insert(diff);
    tabs->addTab("Markdown").insert(new TMarkdownViewer(TRect(0, 1, 66, 15),
        "# Build instructions\n\n- Configure CMake\n- Build the library\n\n"
        "> Run the examples from a real terminal.\n\n"
        "```sh\ncmake --build build --target tvwidgets\n```"));
    dialog->insert(tabs);
    dialog->setCurrent(tabs, TView::normalSelect);
    return dialog;
}

TDialog *makeWizardDemo()
{
    auto *wizard = new TWizardDialog(dialogBounds(), "Setup wizard");
    auto &identity = wizard->addStep("Identity");
    identity.insert(new TStaticText(TRect(0, 2, 18, 3), "Project name:"));
    identity.insert(new TInputLine(TRect(18, 2, 44, 3), 40));
    auto &details = wizard->addStep("Schedule");
    details.insert(new TStaticText(TRect(0, 2, 18, 4), "Start time:\nDuration:"));
    auto *time = new TTimePicker(TRect(18, 2, 35, 3));
    time->setSeconds(9 * 3600 + 30 * 60);
    details.insert(time);
    auto *duration = new TDurationEdit(TRect(18, 3, 35, 4));
    duration->setSeconds(90 * 60);
    details.insert(duration);
    wizard->addStep("Finish").insert(new TStaticText(TRect(0, 2, 55, 3),
                                                    "Press Next to finish setup."));
    wizard->options |= ofCentered;
    return wizard;
}

TDialog *makeCalendarDemo()
{
    auto *dialog = new TDialog(dialogBounds(), "Date fields");
    dialog->options |= ofCentered;
    dialog->insert(new TStaticText(TRect(2, 2, 60, 5),
                                   "Date (YYYY-MM-DD):\n"
                                   "Alt+Down opens the calendar popup. Enter selects a day.\n"
                                   "In the calendar below use arrows and Page Up / Down."));
    auto *picker = new TDatePicker(TRect(22, 2, 40, 3), {2026, 12, 12});
    dialog->insert(picker);
    dialog->insert(new TCalendar(TRect(2, 6, 25, 14), {2026, 12, 12}));
    dialog->setCurrent(picker, TView::normalSelect);
    return dialog;
}

TDialog *makeTerminalDemo()
{
    auto *dialog = new TDialog(dialogBounds(), "Interactive terminal");
    dialog->options |= ofCentered;
    dialog->insert(new TStaticText(TRect(2, 1, 67, 2), "Type a shell command. Esc closes the dialog."));
    auto *terminal = new TInteractiveTerminal(TRect(2, 3, 68, 19));
    dialog->insert(terminal);
    dialog->setCurrent(terminal, TView::normalSelect);
#ifdef _WIN32
    if (!terminal->start({"cmd.exe"}))
#else
    if (!terminal->start({"/bin/sh"}))
#endif
        dialog->insert(new TStaticText(TRect(2, 3, 67, 5), "A pseudoterminal could not be opened."));
    return dialog;
}

class WidgetDemo : public TApplication
{
public:
    WidgetDemo() : TProgInit(&initStatus, &initMenu, &initDeskTop) {}

    void runExample(ushort action)
    {
        if (deskTop->size.x < 70 || deskTop->size.y < 21)
        {
            messageBox("Resize your terminal to at least 70 by 23.", mfError | mfOKButton);
            return;
        }
        TDialog *dialog = nullptr;
        switch (action)
        {
            case cmControls: dialog = new ControlsDemo; break;
            case cmLayout: dialog = makeLayoutDemo(); break;
            case cmData: dialog = makeDataDemo(); break;
            case cmWizard: dialog = makeWizardDemo(); break;
            case cmCalendar: dialog = makeCalendarDemo(); break;
            case cmTerminal: dialog = makeTerminalDemo(); break;
            case cmCommands:
            {
                auto *palette = new TCommandPalette(dialogBounds(),
                    {{"Open controls", cmControls}, {"Open layout", cmLayout},
                     {"Open data views", cmData}, {"Open setup wizard", cmWizard},
                     {"Open calendar", cmCalendar}, {"Open terminal", cmTerminal}});
                ushort selected = deskTop->execView(palette) == cmOK ? palette->selectedCommand() : 0;
                destroy(palette);
                if (selected)
                    runExample(selected);
                return;
            }
            default: return;
        }
        deskTop->execView(dialog);
        destroy(dialog);
    }

    void handleEvent(TEvent &event) override
    {
        TApplication::handleEvent(event);
        if (event.what == evCommand && event.message.command >= cmControls &&
            event.message.command <= cmTerminal)
        {
            runExample(event.message.command);
            clearEvent(event);
        }
    }

private:
    static TMenuBar *initMenu(TRect bounds)
    {
        bounds.b.y = bounds.a.y + 1;
        return new TMenuBar(bounds, *new TSubMenu("~W~idgets", kbAltW) +
            *new TMenuItem("~C~ontrols", cmControls, kbF2, hcNoContext, "F2") +
            *new TMenuItem("~L~ayout", cmLayout, kbF3, hcNoContext, "F3") +
            *new TMenuItem("~D~ata views", cmData, kbF4, hcNoContext, "F4") +
            *new TMenuItem("~W~izard", cmWizard, kbF5, hcNoContext, "F5") +
            *new TMenuItem("C~a~lendar", cmCalendar, kbF6, hcNoContext, "F6") +
            *new TMenuItem("Command ~p~alette", cmCommands, kbF7, hcNoContext, "F7") +
            *new TMenuItem("~T~erminal", cmTerminal, kbF8, hcNoContext, "F8") +
            newLine() + *new TMenuItem("E~x~it", cmQuit, kbAltX, hcNoContext, "Alt-X"));
    }

    static TStatusLine *initStatus(TRect bounds)
    {
        bounds.a.y = bounds.b.y - 1;
        return new TStatusLine(bounds, *new TStatusDef(0, 0xffff) +
            *new TStatusItem("~F10~ Menu", kbF10, cmMenu) +
            *new TStatusItem("~F7~ Palette", kbF7, cmCommands) +
            *new TStatusItem("~Alt-X~ Exit", kbAltX, cmQuit));
    }
};
}

int main(int argc, char **argv)
{
    ushort action = 0;
    if (argc == 2)
    {
        static const char *const modes[] = {"controls", "layout", "data", "wizard", "calendar", "palette", "terminal"};
        for (ushort i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i)
            if (std::strcmp(argv[1], modes[i]) == 0)
                action = cmControls + i;
    }
    if (argc > 1 && !action)
    {
        std::puts("Usage: tvwidgets [controls|layout|data|wizard|calendar|palette|terminal]");
        return argc == 2 && std::strcmp(argv[1], "--help") == 0 ? 0 : 2;
    }
    WidgetDemo app;
    if (action)
        app.runExample(action);
    app.run();
}
