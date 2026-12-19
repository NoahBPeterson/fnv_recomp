#pragma once

#include <cmath>
#include <cstdio>
#include "fnv_calendar_api.h"

namespace FnvTime {

// 0x011de7b8: six live TESGlobal references. The files store their IDs
// as 32-bit numbers; the pointers in the running clock are native-width.
template<class Global>
struct Clock {
    Global* year = nullptr;
    Global* month = nullptr;
    Global* day = nullptr;
    Global* hour = nullptr;
    Global* elapsed = nullptr;
    Global* scale = nullptr;
    unsigned rollovers = 0;
    bool refresh = true;

    // 0x00867890. Never retain a partial set (or forms from a previous load).
    template<class Lookup>
    bool Bind(Lookup lookup)
    {
        Reset();
        Global* found[6];
        for (unsigned i = 0; i < 6; ++i) {
            found[i] = lookup(0x35u + i);
            if (!found[i])
                return false;
        }
        year = found[0];
        month = found[1];
        day = found[2];
        hour = found[3];
        elapsed = found[4];
        scale = found[5];
        elapsed->SetValue(static_cast<float>(Hour() / 24.0 + elapsed->GetValue()));
        rollovers = 0;
        refresh = true;
        return true;
    }

    void Reset() { year = month = day = hour = elapsed = scale = nullptr; }
    unsigned Year() const { return year ? static_cast<unsigned>(year->GetValue()) : 77u; }
    int Month() const { return month ? static_cast<int>(month->GetValue()) : 7; }
    int Day() const { return day ? static_cast<int>(day->GetValue()) : 17; }
    float Hour() const { return hour ? hour->GetValue() : 12.f; }
    float Elapsed() const { return elapsed ? elapsed->GetValue() : 1.f; }
    float Scale() const { return scale ? scale->GetValue() : 0.f; }
    unsigned DaysPassed() const { return static_cast<unsigned>(Elapsed()); }
    unsigned HoursPassed() const { return static_cast<unsigned>(std::floor(Elapsed() * 24.0)); }
    float MinutesPassed() const { return static_cast<float>(Elapsed() * 24.0 * 60.0); }
    int Weekday() const { return static_cast<int>(DaysPassed() % 7); }

    int Season() const
    {
        switch (Month()) {
        case 5: case 6: case 7: return 1;
        case 8: case 9: case 10: return 2;
        case 11: case 0: case 1: return 3;
        default: return 0;
        }
    }

    DateText Date() const
    {
        DateText result{};
        std::snprintf(result.text, sizeof result.text, "%02d.%02d.%02u", Month() + 1, Day(), Year() % 100);
        return result;
    }

    void Snapshot(float& hours, unsigned& y, unsigned& m, signed char& d) const
    {
        hours = Hour();
        y = Year();
        m = static_cast<unsigned>(Month());
        d = static_cast<signed char>(Day());
    }

    // 0x00867a40. Refresh the elapsed fraction after a load or large jump.
    // The PC advances the date only *after* 24:00, not at 24:00 itself.
    void Update(float seconds)
    {
        if (!hour)
            return;
        const float delta = static_cast<float>(Scale() * seconds / 3600.0);
        float h = Hour() + delta;
        if (!std::isfinite(h) || (h > 24.f && static_cast<unsigned>(Month()) >= 12))
            return;
        if (refresh || previousHour + 1.0 < h) {
            elapsed->SetValue(static_cast<float>(static_cast<int>(Elapsed()) + h / 24.0));
            refresh = false;
        }
        if (h > 24.f) {
            float d = day->GetValue();
            float m = month->GetValue();
            const int limit = MonthLengths[Month()];
            const float crossed = static_cast<float>(std::ceil(h / 24.0) - 1.0);
            h -= crossed * 24.f;
            d += crossed;
            if (d > limit) {
                d -= limit;
                m += 1.f;
                if (m >= 12.f) {
                    m -= 12.f;
                    year->SetValue(year->GetValue() + 1.f);
                }
                month->SetValue(m);
            }
            day->SetValue(d);
            ++rollovers;
        }
        elapsed->SetValue(static_cast<float>(Elapsed() + delta / 24.0));
        previousHour = h;
        hour->SetValue(h);
    }

private:
    float previousHour = 0.f;
};
}
