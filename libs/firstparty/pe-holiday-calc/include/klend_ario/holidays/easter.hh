#pragma once

#include <klend_ario/holidays/date.hh>

namespace klend_ario::holidays {

/// First year for which the Gregorian computus is documented as valid.
inline constexpr int kEasterMinYear = 1583;
/// Last year for which the Gregorian computus is documented as valid.
inline constexpr int kEasterMaxYear = 4099;

/// Anonymous Gregorian computus (Meeus/Jones/Butcher) — Easter Sunday.
constexpr Date easterSunday(int year) {
    const int a = year % 19;
    const int b = year / 100;
    const int c = year % 100;
    const int d = b / 4;
    const int e = b % 4;
    const int f = (b + 8) / 25;
    const int g = (b - f + 1) / 3;
    const int h = (19 * a + b - d - g + 15) % 30;
    const int i = c / 4;
    const int k = c % 4;
    const int l = (32 + 2 * e + 2 * i - h - k) % 7;
    const int m = (a + 11 * h + 22 * l) / 451;
    const int month = (h + l - 7 * m + 114) / 31;
    const int day = ((h + l - 7 * m + 114) % 31) + 1;
    return Date::create(year, static_cast<unsigned>(month),
                        static_cast<unsigned>(day));
}

/// Holy Thursday (Jueves Santo) = Easter Sunday - 3 days.
constexpr Date holyThursday(int year) {
    return easterSunday(year).addDays(-3);
}

/// Good Friday (Viernes Santo) = Easter Sunday - 2 days.
constexpr Date goodFriday(int year) {
    return easterSunday(year).addDays(-2);
}

} // namespace klend_ario::holidays
