#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <klend_ario/holidays/date.hh>
#include <klend_ario/holidays/holiday.hh>
#include <klend_ario/holidays/provider.hh>

namespace klend_ario::holidays {

/// Errors returned by `registerProvider`.
struct RegistryError {
    enum class Code {
        /// The country code must be exactly two ASCII letters.
        InvalidCountryCode,
    };

    Code code;
    std::string_view countryCode;

    /// Exact Rust `Display` message, e.g.
    /// `invalid country code "1!": expected two ASCII letters, e.g. "PE"`.
    std::string toString() const;
};

/// Adds (or replaces) a provider in the global registry.
///
/// Registering a code twice replaces the previous provider. A provider
/// registered before the first lookup wins over the built-in provider for the
/// same code, because built-ins are only inserted when absent.
///
/// The provider must outlive the registry (use a static/global).
std::optional<RegistryError> registerProvider(const HolidayProvider& provider);

/// Registers the country providers compiled into the library (idempotent).
///
/// Lookups call this lazily; call it explicitly to front-load registration.
void init();

/// Looks up a provider by ISO 3166-1 alpha-2 country code, case-insensitively
/// and after trimming surrounding ASCII whitespace.
const HolidayProvider* providerFor(std::string_view country);

/// Every registered provider, in registration order.
std::vector<const HolidayProvider*> providers();

/// Country codes of every registered provider.
std::vector<std::string_view> registeredCountries();

/// Convenience wrapper around `providerFor` + `holidaysForYear`.
std::optional<std::vector<Holiday>> holidaysFor(std::string_view country, int year);

/// Convenience wrapper around `providerFor` + `isHoliday`.
std::optional<bool> isHoliday(std::string_view country, const Date& date);

/// Convenience wrapper around `providerFor` + `holidayOn`.
std::optional<Holiday> holidayOn(std::string_view country, const Date& date);

} // namespace klend_ario::holidays
