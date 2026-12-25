#include <klend_ario/holidays/registry.hh>

#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include <klend_ario/holidays/countries/pe.hh>

namespace klend_ario::holidays {
namespace {

struct Registry {
    std::mutex mutex;
    std::vector<const HolidayProvider*> providers;
    bool builtinsLoaded = false;
};

// Function-local static: thread-safe initialisation without a global init-order
// problem.
Registry& registry() {
    static Registry instance;
    return instance;
}

constexpr bool isAsciiLetter(char character) noexcept {
    return (character >= 'A' && character <= 'Z') ||
           (character >= 'a' && character <= 'z');
}

constexpr bool isAsciiSpace(char character) noexcept {
    return character == ' ' || character == '\t' || character == '\n' ||
           character == '\r' || character == '\f' || character == '\v';
}

bool isValidCountryCode(std::string_view code) noexcept {
    return code.size() == 2 && isAsciiLetter(code[0]) && isAsciiLetter(code[1]);
}

constexpr char asciiUpper(char character) noexcept {
    return (character >= 'a' && character <= 'z')
               ? static_cast<char>(character - 'a' + 'A')
               : character;
}

bool equalsIgnoreAsciiCase(std::string_view left, std::string_view right) noexcept {
    if (left.size() != right.size()) {
        return false;
    }
    for (std::size_t index = 0; index < left.size(); ++index) {
        if (asciiUpper(left[index]) != asciiUpper(right[index])) {
            return false;
        }
    }
    return true;
}

std::string_view trimAsciiSpace(std::string_view text) noexcept {
    while (!text.empty() && isAsciiSpace(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && isAsciiSpace(text.back())) {
        text.remove_suffix(1);
    }
    return text;
}

void insert(Registry& state, const HolidayProvider& provider, bool replace) {
    for (auto& slot : state.providers) {
        if (equalsIgnoreAsciiCase(slot->countryCode(), provider.countryCode())) {
            if (replace) {
                slot = &provider;
            }
            return;
        }
    }
    state.providers.push_back(&provider);
}

void ensureBuiltinsLoaded() {
    Registry& state = registry();
    std::lock_guard<std::mutex> lock(state.mutex);
    if (state.builtinsLoaded) {
        return;
    }
    // Built-ins are inserted only when absent: a consumer provider registered
    // before the first lookup wins.
    insert(state, countries::pe::peru(), false);
    state.builtinsLoaded = true;
}

} // namespace

std::string RegistryError::toString() const {
    std::string message = "invalid country code \"";
    message.append(countryCode.data(), countryCode.size());
    message += "\": expected two ASCII letters, e.g. \"PE\"";
    return message;
}

std::optional<RegistryError> registerProvider(const HolidayProvider& provider) {
    const std::string_view code = provider.countryCode();
    if (!isValidCountryCode(code)) {
        return RegistryError{RegistryError::Code::InvalidCountryCode, code};
    }

    Registry& state = registry();
    std::lock_guard<std::mutex> lock(state.mutex);
    insert(state, provider, true);
    return std::nullopt;
}

void init() {
    ensureBuiltinsLoaded();
}

const HolidayProvider* providerFor(std::string_view country) {
    ensureBuiltinsLoaded();

    const std::string_view code = trimAsciiSpace(country);
    if (code.size() != 2) {
        return nullptr;
    }

    Registry& state = registry();
    std::lock_guard<std::mutex> lock(state.mutex);
    for (const HolidayProvider* provider : state.providers) {
        if (equalsIgnoreAsciiCase(provider->countryCode(), code)) {
            return provider;
        }
    }
    return nullptr;
}

std::vector<const HolidayProvider*> providers() {
    ensureBuiltinsLoaded();
    Registry& state = registry();
    std::lock_guard<std::mutex> lock(state.mutex);
    return state.providers;
}

std::vector<std::string_view> registeredCountries() {
    const std::vector<const HolidayProvider*> all = providers();
    std::vector<std::string_view> countries;
    countries.reserve(all.size());
    for (const HolidayProvider* provider : all) {
        countries.push_back(provider->countryCode());
    }
    return countries;
}

std::optional<std::vector<Holiday>> holidaysFor(std::string_view country, int year) {
    const HolidayProvider* provider = providerFor(country);
    if (provider == nullptr) {
        return std::nullopt;
    }
    return provider->holidaysForYear(year);
}

std::optional<bool> isHoliday(std::string_view country, const Date& date) {
    const HolidayProvider* provider = providerFor(country);
    if (provider == nullptr) {
        return std::nullopt;
    }
    return provider->isHoliday(date);
}

std::optional<Holiday> holidayOn(std::string_view country, const Date& date) {
    const HolidayProvider* provider = providerFor(country);
    if (provider == nullptr) {
        return std::nullopt;
    }
    return provider->holidayOn(date);
}

} // namespace klend_ario::holidays
