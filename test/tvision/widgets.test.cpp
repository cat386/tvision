#define Uses_TKeys
#include <tvision/widgets.h>
#include <gtest/gtest.h>
#include <climits>
#include <cstring>

namespace
{
TEvent widgetKey(ushort key)
{
    TEvent event {};
    event.what = evKeyDown;
    event.keyDown.keyCode = key;
    return event;
}
}

TEST(ExtendedWidgets, NumericInputsRejectInvalidTextAndPreserveOutput)
{
    TInputLong field(TRect(0, 0, 20, 1), LONG_MIN, LONG_MAX);
    long value = 0;
    field.setValue(LONG_MIN);
    ASSERT_TRUE(field.getValue(value));
    EXPECT_EQ(value, LONG_MIN);
    std::strcpy(field.data, "22.5");
    EXPECT_FALSE(field.getValue(value));
    EXPECT_EQ(value, LONG_MIN);

    TTimePicker time(TRect(0, 0, 20, 1));
    uint32_t seconds = 1;
    std::strcpy(time.data, "12:34:56");
    ASSERT_TRUE(time.getSeconds(seconds));
    EXPECT_EQ(seconds, 45296u);
    std::strcpy(time.data, "24:00");
    EXPECT_FALSE(time.getSeconds(seconds));
    std::strcpy(time.data, "12:34:");
    EXPECT_FALSE(time.getSeconds(seconds));
    EXPECT_EQ(seconds, 45296u);

    TDurationEdit duration(TRect(0, 0, 20, 1));
    duration.setSeconds(UINT32_MAX);
    ASSERT_TRUE(duration.getSeconds(seconds));
    EXPECT_EQ(seconds, UINT32_MAX);
}

TEST(ExtendedWidgets, CalendarClampsTheDayWhenChangingMonth)
{
    TCalendar calendar(TRect(0, 0, 21, 8), {2024, 1, 31});
    auto event = widgetKey(kbPgDn);
    calendar.handleEvent(event);
    EXPECT_EQ(event.what, evNothing);
    EXPECT_EQ(calendar.date().month, 2);
    EXPECT_EQ(calendar.date().day, 29);
    EXPECT_FALSE(calendar.setDate({2023, 2, 29}));
    EXPECT_EQ(calendar.date().year, 2024);
    event = widgetKey(kbRight);
    calendar.handleEvent(event);
    EXPECT_EQ(calendar.date().month, 3);
    EXPECT_EQ(calendar.date().day, 1);
}

TEST(ExtendedWidgets, SlidersAndSpinBoxesClampKeyboardChanges)
{
    TSlider slider(TRect(0, 0, 10, 1), INT_MIN, INT_MAX);
    auto event = widgetKey(kbEnd);
    slider.handleEvent(event);
    EXPECT_EQ(slider.value(), INT_MAX);
    event = widgetKey(kbRight);
    slider.handleEvent(event);
    EXPECT_EQ(slider.value(), INT_MAX);

    TSpinBox spin(TRect(0, 0, 15, 1), -2, 4);
    spin.setValue(3);
    event = widgetKey(kbUp);
    spin.handleEvent(event);
    long value = 0;
    ASSERT_TRUE(spin.getValue(value));
    EXPECT_EQ(value, 4);
    EXPECT_EQ(event.what, evNothing);
}

TEST(ExtendedWidgets, TabsKeepDisabledPagesOutOfSelection)
{
    TTabView tabs(TRect(0, 0, 30, 10));
    TGroup &first = tabs.addTab("First");
    TGroup &second = tabs.addTab("Second");
    EXPECT_EQ(tabs.activeTab(), 0u);
    EXPECT_TRUE(first.state & sfVisible);
    EXPECT_FALSE(second.state & sfVisible);
    tabs.setTabEnabled(1, false);
    EXPECT_FALSE(tabs.selectTab(1));
    tabs.setTabEnabled(1, true);
    EXPECT_TRUE(tabs.selectTab(1));
    EXPECT_FALSE(first.state & sfVisible);
    EXPECT_TRUE(second.state & sfVisible);
    tabs.shutDown();
}

TEST(ExtendedWidgets, WizardValidatesCurrentPageBeforeAdvancing)
{
    TWizard wizard(TRect(0, 0, 30, 10));
    TGroup &page = wizard.addStep("Time");
    auto *time = new TTimePicker(TRect(0, 0, 12, 1));
    page.insert(time);
    wizard.addStep("Finish");
    std::strcpy(time->data, "25:00");
    EXPECT_FALSE(wizard.nextStep());
    time->setSeconds(0);
    EXPECT_TRUE(wizard.nextStep());
    EXPECT_EQ(wizard.activeTab(), 1u);
    wizard.shutDown();
}

TEST(ExtendedWidgets, PropertyGridEditsBooleanAndChoiceWithSpace)
{
    TPropertyGrid grid(TRect(0, 0, 40, 5), 15);
    grid.setProperties({{"Enabled", "false", TPropertyGrid::BooleanValue, {}},
                        {"Mode", "Fast", TPropertyGrid::Choice, {"Fast", "Safe"}}});
    auto event = widgetKey(' ');
    grid.handleEvent(event);
    EXPECT_EQ(grid.properties()[0].value, "true");
    event = widgetKey(kbDown);
    grid.handleEvent(event);
    event = widgetKey(' ');
    grid.handleEvent(event);
    EXPECT_EQ(grid.properties()[1].value, "Safe");
}
