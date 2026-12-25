#include <klend_ario/holidays/provider.hh>

namespace klend_ario::holidays {

std::vector<Holiday> HolidayProvider::holidaysForYear(int year) const {
    std::vector<Holiday> holidays;
    forEachHoliday(year, [&holidays](const Holiday& holiday) {
        holidays.push_back(holiday);
    });
    return holidays;
}

bool HolidayProvider::isHoliday(const Date& date) const {
    bool found = false;
    forEachHoliday(date.year(), [&date, &found](const Holiday& holiday) {
        if (holiday.isOn(date)) {
            found = true;
        }
    });
    return found;
}

std::optional<Holiday> HolidayProvider::holidayOn(const Date& date) const {
    std::optional<Holiday> found;
    forEachHoliday(date.year(), [&date, &found](const Holiday& holiday) {
        if (holiday.isOn(date)) {
            found = holiday;
        }
    });
    return found;
}

} // namespace klend_ario::holidays
