#pragma once

#include <functional>
#include <optional>
#include <string_view>
#include <vector>

#include <klend_ario/holidays/date.hh>
#include <klend_ario/holidays/holiday.hh>

namespace klend_ario::holidays {

/// A source of public holidays for one country.
///
/// Only `countryCode` and `forEachHoliday` are required; the allocating
/// helpers are derived from the visitor so a provider can stay simple.
///
/// Providers registered with the global registry must be static/global: the
/// registry stores a pointer and does not own the provider.
class HolidayProvider {
  public:
    virtual ~HolidayProvider() = default;

    /// ISO 3166-1 alpha-2 country code, e.g. "PE". Must be two ASCII letters.
    virtual std::string_view countryCode() const noexcept = 0;

    /// Human-readable country name, e.g. "Perú". Defaults to the country code.
    virtual std::string_view displayName() const noexcept { return countryCode(); }

    /// Visits every holiday of `year` in chronological order.
    ///
    /// Years outside 1..9999 must yield nothing.
    virtual void forEachHoliday(
        int year, const std::function<void(const Holiday&)>& visit) const = 0;

    /// All holidays of `year`, in the order the provider visits them.
    std::vector<Holiday> holidaysForYear(int year) const;

    /// True when `date` is one of this provider's holidays.
    bool isHoliday(const Date& date) const;

    /// The holiday observed on `date`, if any.
    std::optional<Holiday> holidayOn(const Date& date) const;
};

} // namespace klend_ario::holidays
