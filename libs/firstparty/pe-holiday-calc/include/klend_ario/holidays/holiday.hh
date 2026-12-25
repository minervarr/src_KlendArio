#pragma once

#include <optional>
#include <ostream>
#include <string>
#include <string_view>

#include <klend_ario/holidays/date.hh>

namespace klend_ario::holidays {

/// A single public holiday.
///
/// `nonWorking == true` is a *feriado* (mandatory paid rest); `false` is a
/// *día no laborable* (a non-general working day declared by decreto supremo).
///
/// `observed` is the day the rest is actually taken when a country shifts a
/// holiday; it is empty for Peru, which celebrates every national feriado on
/// its statutory date.
///
/// `name` is a non-owning view. Built-in names are string literals; a consumer
/// that builds a dynamic name must keep the backing storage alive.
class Holiday {
  public:
    /// A *feriado*: mandatory paid rest on its statutory date.
    constexpr Holiday(Date date, std::string_view name) noexcept
        : date(date), name(name) {}

    /// A day that is not a general *feriado* (e.g. a *día no laborable*).
    static constexpr Holiday nonWorkingDay(Date date, std::string_view name) noexcept {
        Holiday holiday(date, name);
        holiday.nonWorking = false;
        return holiday;
    }

    /// Sets `observed`; returns a copy.
    constexpr Holiday withObserved(Date observedDate) const noexcept {
        return Holiday(date, name, nonWorking, observedDate);
    }

    /// Clears `nonWorking`, turning the entry into a plain non-working day.
    constexpr Holiday asNonWorkingDay() const noexcept {
        return Holiday(date, name, false, observed);
    }

    /// The day the rest is actually taken: `observed` when present, otherwise
    /// the statutory `date`.
    constexpr Date effectiveDate() const noexcept {
        return observed ? *observed : date;
    }

    /// True when the holiday is observed (or, by default, celebrated) on
    /// `other`.
    constexpr bool isOn(const Date& other) const noexcept {
        return date == other || (observed && *observed == other);
    }

    /// `YYYY-MM-DD name`, plus `(observado el YYYY-MM-DD)` when shifted and
    /// `[día no laborable]` when not a feriado. Byte-identical to Rust Display.
    std::string toString() const {
        std::string text = date.toString();
        text += ' ';
        text.append(name.data(), name.size());
        if (observed) {
            text += " (observado el ";
            text += observed->toString();
            text += ')';
        }
        if (!nonWorking) {
            text += " [día no laborable]";
        }
        return text;
    }

    constexpr bool operator==(const Holiday& other) const noexcept {
        return date == other.date && name == other.name &&
               nonWorking == other.nonWorking && observed == other.observed;
    }

    constexpr bool operator!=(const Holiday& other) const noexcept {
        return !(*this == other);
    }

    /// Field order mirrors the Rust derive: date, name, nonWorking, observed.
    constexpr bool operator<(const Holiday& other) const noexcept {
        if (date != other.date) {
            return date < other.date;
        }
        if (name != other.name) {
            return name < other.name;
        }
        if (nonWorking != other.nonWorking) {
            return !nonWorking; // false sorts before true
        }
        return optionalLess(observed, other.observed);
    }

    constexpr bool operator<=(const Holiday& other) const noexcept {
        return !(other < *this);
    }

    constexpr bool operator>(const Holiday& other) const noexcept {
        return other < *this;
    }

    constexpr bool operator>=(const Holiday& other) const noexcept {
        return !(*this < other);
    }

    /// Statutory date of the holiday.
    Date date;
    /// Official name (Spanish statutory name for the built-in providers).
    std::string_view name;
    /// True for a *feriado*, false for a non-working day that is not a general
    /// holiday.
    bool nonWorking = true;
    /// The day the rest is actually taken, when the country shifts it.
    std::optional<Date> observed;

  private:
    constexpr Holiday(Date date, std::string_view name, bool nonWorking,
                      std::optional<Date> observed) noexcept
        : date(date), name(name), nonWorking(nonWorking), observed(observed) {}

    static constexpr bool optionalLess(const std::optional<Date>& left,
                                       const std::optional<Date>& right) noexcept {
        if (!left) {
            return right.has_value();
        }
        if (!right) {
            return false;
        }
        return *left < *right;
    }
};

inline std::ostream& operator<<(std::ostream& stream, const Holiday& holiday) {
    return stream << holiday.toString();
}

} // namespace klend_ario::holidays
