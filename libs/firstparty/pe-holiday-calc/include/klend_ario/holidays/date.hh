#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace klend_ario::holidays {

/// Lowest supported year (inclusive).
inline constexpr int kMinYear = 1;
/// Highest supported year (inclusive).
inline constexpr int kMaxYear = 9999;

/// Day of the week. The order matches the Rust reference.
enum class Weekday {
    Monday,
    Tuesday,
    Wednesday,
    Thursday,
    Friday,
    Saturday,
    Sunday,
};

/// English weekday name, e.g. "Wednesday".
constexpr std::string_view weekdayName(Weekday weekday) noexcept {
    switch (weekday) {
        case Weekday::Monday:
            return "Monday";
        case Weekday::Tuesday:
            return "Tuesday";
        case Weekday::Wednesday:
            return "Wednesday";
        case Weekday::Thursday:
            return "Thursday";
        case Weekday::Friday:
            return "Friday";
        case Weekday::Saturday:
            return "Saturday";
        case Weekday::Sunday:
            return "Sunday";
    }
    return {};
}

/// Spanish weekday name, e.g. "miércoles".
constexpr std::string_view weekdayNameEs(Weekday weekday) noexcept {
    switch (weekday) {
        case Weekday::Monday:
            return "lunes";
        case Weekday::Tuesday:
            return "martes";
        case Weekday::Wednesday:
            return "miércoles";
        case Weekday::Thursday:
            return "jueves";
        case Weekday::Friday:
            return "viernes";
        case Weekday::Saturday:
            return "sábado";
        case Weekday::Sunday:
            return "domingo";
    }
    return {};
}

/// True for Saturday and Sunday.
constexpr bool isWeekend(Weekday weekday) noexcept {
    return weekday == Weekday::Saturday || weekday == Weekday::Sunday;
}

/// A validated date in the proleptic Gregorian calendar.
///
/// A Date always denotes a real day in 1..9999. Comparison is chronological;
/// date arithmetic is pure integer math (Julian Day Number), never <ctime> or
/// a timezone database.
class Date {
  public:
    /// True when `year` is a Gregorian leap year.
    static constexpr bool isLeapYear(int year) noexcept {
        return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    }

    /// Number of days in `month` of `year`; 0 for an invalid month.
    static constexpr unsigned daysInMonth(int year, unsigned month) noexcept {
        switch (month) {
            case 1:
            case 3:
            case 5:
            case 7:
            case 8:
            case 10:
            case 12:
                return 31;
            case 4:
            case 6:
            case 9:
            case 11:
                return 30;
            case 2:
                return isLeapYear(year) ? 29u : 28u;
            default:
                return 0;
        }
    }

    /// Builds a date, returning std::nullopt when it does not exist.
    static constexpr std::optional<Date> fromYmd(int year, unsigned month,
                                                 unsigned day) noexcept {
        if (year < kMinYear || year > kMaxYear) {
            return std::nullopt;
        }
        if (month < 1 || month > 12) {
            return std::nullopt;
        }
        if (day < 1 || day > daysInMonth(year, month)) {
            return std::nullopt;
        }
        return Date(year, month, day);
    }

    /// Builds a date, throwing std::invalid_argument on invalid input.
    ///
    /// This is for programmer errors (tests, static tables, known-valid
    /// calendar math). Untrusted input uses `fromYmd`.
    static constexpr Date create(int year, unsigned month, unsigned day) {
        const auto date = fromYmd(year, month, day);
        if (!date) {
            throw std::invalid_argument("Date::create: invalid date");
        }
        return *date;
    }

    /// Julian Day Number (proleptic Gregorian) of this date.
    constexpr std::int64_t toJulianDay() const noexcept {
        const std::int64_t y =
            static_cast<std::int64_t>(year_) + 4800 - (14 - static_cast<std::int64_t>(month_)) / 12;
        const std::int64_t m =
            static_cast<std::int64_t>(month_) + 12 * ((14 - static_cast<std::int64_t>(month_)) / 12) - 3;
        return static_cast<std::int64_t>(day_) + (153 * m + 2) / 5 + 365 * y + y / 4 -
               y / 100 + y / 400 - 32045;
    }

    /// Inverse of `toJulianDay`; std::nullopt outside the supported range.
    static constexpr std::optional<Date> fromJulianDay(std::int64_t jdn) noexcept {
        const std::int64_t a = jdn + 32044;
        const std::int64_t b = (4 * a + 3) / 146097;
        const std::int64_t c = a - (146097 * b) / 4;
        const std::int64_t d = (4 * c + 3) / 1461;
        const std::int64_t e = c - (1461 * d) / 4;
        const std::int64_t m = (5 * e + 2) / 153;
        const std::int64_t day = e - (153 * m + 2) / 5 + 1;
        const std::int64_t month = m + 3 - 12 * (m / 10);
        const std::int64_t year = 100 * b + d - 4800 + m / 10;
        if (year < static_cast<std::int64_t>(kMinYear) ||
            year > static_cast<std::int64_t>(kMaxYear)) {
            return std::nullopt;
        }
        return fromYmd(static_cast<int>(year), static_cast<unsigned>(month),
                       static_cast<unsigned>(day));
    }

    /// The year.
    constexpr int year() const noexcept { return year_; }

    /// The month (1-12).
    constexpr unsigned month() const noexcept { return month_; }

    /// The day of the month (1-31).
    constexpr unsigned day() const noexcept { return day_; }

    /// Day of the week (Sakamoto's algorithm).
    constexpr Weekday weekday() const noexcept {
        // Month offsets for Sakamoto's algorithm; January/February are treated
        // as months 13/14 of the previous year.
        constexpr int kOffsets[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
        int y = year_;
        if (month_ < 3) {
            y -= 1;
        }
        const int raw = y + y / 4 - y / 100 + y / 400 +
                        kOffsets[static_cast<std::size_t>(month_ - 1)] +
                        static_cast<int>(day_);
        const int index = ((raw % 7) + 7) % 7; // 0 = Sunday
        switch (index) {
            case 0:
                return Weekday::Sunday;
            case 1:
                return Weekday::Monday;
            case 2:
                return Weekday::Tuesday;
            case 3:
                return Weekday::Wednesday;
            case 4:
                return Weekday::Thursday;
            case 5:
                return Weekday::Friday;
            default:
                return Weekday::Saturday;
        }
    }

    /// Ordinal day of the year (1-366).
    constexpr unsigned dayOfYear() const noexcept {
        unsigned total = 0;
        for (unsigned m = 1; m < month_; ++m) {
            total += daysInMonth(year_, m);
        }
        return total + day_;
    }

    /// Returns a date `days` after (or before, with negative values) this one.
    ///
    /// Throws std::out_of_range when the result leaves 1..9999; use
    /// `checkedAddDays` for a fallible variant.
    constexpr Date addDays(int days) const {
        const auto result = checkedAddDays(days);
        if (!result) {
            throw std::out_of_range(
                "Date::addDays: result outside supported year range");
        }
        return *result;
    }

    /// Fallible version of `addDays`.
    constexpr std::optional<Date> checkedAddDays(int days) const noexcept {
        return fromJulianDay(toJulianDay() + static_cast<std::int64_t>(days));
    }

    /// True when the date falls on a Saturday or Sunday.
    constexpr bool isWeekend() const noexcept {
        const Weekday day = weekday();
        return day == Weekday::Saturday || day == Weekday::Sunday;
    }

    /// Zero-padded `YYYY-MM-DD`, byte-identical to the Rust Display output.
    std::string toString() const {
        char buffer[16];
        std::snprintf(buffer, sizeof buffer, "%04d-%02u-%02u", year_, month_, day_);
        return std::string(buffer);
    }

    constexpr bool operator==(const Date& other) const noexcept {
        return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
    }

    constexpr bool operator!=(const Date& other) const noexcept {
        return !(*this == other);
    }

    constexpr bool operator<(const Date& other) const noexcept {
        if (year_ != other.year_) {
            return year_ < other.year_;
        }
        if (month_ != other.month_) {
            return month_ < other.month_;
        }
        return day_ < other.day_;
    }

    constexpr bool operator<=(const Date& other) const noexcept {
        return !(other < *this);
    }

    constexpr bool operator>(const Date& other) const noexcept {
        return other < *this;
    }

    constexpr bool operator>=(const Date& other) const noexcept {
        return !(*this < other);
    }

  private:
    constexpr Date(int year, unsigned month, unsigned day) noexcept
        : year_(year), month_(month), day_(day) {}

    int year_;
    unsigned month_;
    unsigned day_;
};

inline std::ostream& operator<<(std::ostream& stream, const Date& date) {
    return stream << date.toString();
}

} // namespace klend_ario::holidays
