#pragma once

// Use the one gameplay clock, not the various unrelated structures whose
// matching names happen to contain Calendar.
namespace FnvTime {
    constexpr short MonthLengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool Initialize();
    void Reset();
    void Invalidate();
    void Update(float seconds);
    void Snapshot();
    unsigned Year();
    int Month();
    int Day();
    float Hour();
    float Scale();
    unsigned DaysPassed();
    unsigned Rollovers();
    unsigned HoursPassed();
    float MinutesPassed();
    int Weekday();
    int Season();
    const char* WeekdayText();
    struct DateText { char text[32]; };
    DateText Date();
}
