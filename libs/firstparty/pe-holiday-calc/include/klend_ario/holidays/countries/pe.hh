#pragma once

#include <functional>
#include <optional>
#include <string_view>
#include <vector>

#include <klend_ario/holidays/date.hh>
#include <klend_ario/holidays/holiday.hh>
#include <klend_ario/holidays/provider.hh>

namespace klend_ario::holidays::countries::pe {

/// ISO 3166-1 alpha-2 code of Peru.
inline constexpr std::string_view kCountryCode = "PE";

/// Provider for Peru's national *feriados*.
class Peru final : public HolidayProvider {
  public:
    std::string_view countryCode() const noexcept override { return kCountryCode; }
    std::string_view displayName() const noexcept override { return "Perú"; }

    void forEachHoliday(
        int year, const std::function<void(const Holiday&)>& visit) const override;
};

/// Shared Peru provider (function-local static; no init-order problem).
const Peru& peru();

/// All Peruvian holidays of `year`, in chronological order.
std::vector<Holiday> holidaysForYear(int year);

/// Visits every Peruvian holiday of `year`.
void forEachHoliday(int year, const std::function<void(const Holiday&)>& visit);

/// True when `date` is a Peruvian national holiday.
bool isHoliday(const Date& date);

/// The Peruvian holiday celebrated on `date`, if any.
std::optional<Holiday> holidayOn(const Date& date);

} // namespace klend_ario::holidays::countries::pe
