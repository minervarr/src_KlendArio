// Peru (PE) — national *feriados* under Decreto Legislativo N.° 713, art. 6.
//
// # Legal basis
//
// The consolidated list of national holidays of Decreto Legislativo N.° 713
// ("Consolidan la legislación sobre descansos remunerados de los trabajadores
// sujetos al régimen laboral de la actividad privada"), art. 6, as amended by:
//
//   Ley N.° 31381 (2021-12-31)  -> Batalla de Ayacucho (Dec 9)
//   Ley N.° 31530 (2022-07-26)  -> Batalla de Junín (Aug 6)
//   Ley N.° 31788 (2023-06-15)  -> Batalla de Arica y Día de la Bandera (Jun 7)
//   Ley N.° 31822 (2023-07-08)  -> Día de la Fuerza Aérea del Perú (Jul 23)
//
// Because a law cannot apply before it exists, each added date only appears
// from its first full year onward: Aug 6 and Dec 9 from 2022, Jul 23 from
// 2023, Jun 7 from 2024 (the law was published after 2023-06-07 had passed).
//
// # No "puente" / Monday shifting
//
// DL 713 art. 7 originally moved some holidays to the following Monday, but the
// article was replaced by Ley N.° 26331 (1994) with:
//
//   "Los feriados establecidos en el artículo anterior se celebrarán en la
//    fecha respectiva."
//
// Every national feriado is therefore celebrated on its statutory date
// (Saturdays and Sundays included), and Holiday::observed is always empty.
// A proposal to shift holidays to Mondays was announced for 2027 but was not
// law as of 2026-10-11 (Congress did not grant the corresponding faculties).
//
// # What is deliberately *not* modelled
//
//   * Días no laborables declared yearly by decreto supremo (public sector
//     only, hours are made up). They are not general holidays; see the README
//     for how to represent them if needed.
//   * Regional and local feriados (e.g. Tacna, Huánuco) and feriados
//     regionales compensables.
//   * One-off non-working days (elections, census days, ...).
//
// # Supported years
//
// Every year in 1..9999. The Easter-dependent holidays are only produced for
// 1583..4099, the documented validity range of the Gregorian computus.

#include <klend_ario/holidays/countries/pe.hh>

#include <functional>
#include <limits>
#include <string_view>
#include <vector>

#include <klend_ario/holidays/date.hh>
#include <klend_ario/holidays/easter.hh>
#include <klend_ario/holidays/holiday.hh>

namespace klend_ario::holidays::countries::pe {
namespace {

// Sentinel `since` value: the holiday has always been part of DL 713.
constexpr int kAlways = std::numeric_limits<int>::min();

// How to compute a holiday's date for a given year.
enum class Kind {
    Fixed,
    HolyThursday,
    GoodFriday,
};

struct Rule {
    Kind kind;
    // Month/day for Kind::Fixed; ignored for the movable Easter entries.
    unsigned month;
    unsigned day;
    // Official name from DL 713 art. 6 (as amended).
    std::string_view name;
    // First year in which the holiday applies (the year the law took effect).
    int since;
};

// Every national feriado, in chronological order.
//
// Easter always falls between March 22 and April 25, so the two movable
// entries are correctly placed between Año Nuevo and Día del Trabajo.
constexpr Rule kRules[] = {
    {Kind::Fixed, 1, 1, "Año Nuevo", kAlways},
    {Kind::HolyThursday, 0, 0, "Jueves Santo", kAlways},
    {Kind::GoodFriday, 0, 0, "Viernes Santo", kAlways},
    {Kind::Fixed, 5, 1, "Día del Trabajo", kAlways},
    {Kind::Fixed, 6, 7, "Batalla de Arica y Día de la Bandera", 2024},
    {Kind::Fixed, 6, 29, "San Pedro y San Pablo", kAlways},
    {Kind::Fixed, 7, 23, "Día de la Fuerza Aérea del Perú", 2023},
    {Kind::Fixed, 7, 28, "Fiestas Patrias", kAlways},
    {Kind::Fixed, 7, 29, "Fiestas Patrias", kAlways},
    {Kind::Fixed, 8, 6, "Batalla de Junín", 2022},
    {Kind::Fixed, 8, 30, "Santa Rosa de Lima", kAlways},
    {Kind::Fixed, 10, 8, "Combate de Angamos", kAlways},
    {Kind::Fixed, 11, 1, "Todos los Santos", kAlways},
    {Kind::Fixed, 12, 8, "Inmaculada Concepción", kAlways},
    {Kind::Fixed, 12, 9, "Batalla de Ayacucho", 2022},
    {Kind::Fixed, 12, 25, "Navidad del Señor", kAlways},
};

} // namespace

void Peru::forEachHoliday(
    int year, const std::function<void(const Holiday&)>& visit) const {
    if (year < kMinYear || year > kMaxYear) {
        return;
    }

    const bool easterUsable = year >= kEasterMinYear && year <= kEasterMaxYear;
    for (const Rule& rule : kRules) {
        if (year < rule.since) {
            continue;
        }
        switch (rule.kind) {
            case Kind::Fixed:
                visit(Holiday(Date::create(year, rule.month, rule.day), rule.name));
                break;
            case Kind::HolyThursday:
                if (easterUsable) {
                    visit(Holiday(holyThursday(year), rule.name));
                }
                break;
            case Kind::GoodFriday:
                if (easterUsable) {
                    visit(Holiday(goodFriday(year), rule.name));
                }
                break;
        }
    }
}

const Peru& peru() {
    static const Peru instance;
    return instance;
}

std::vector<Holiday> holidaysForYear(int year) {
    return peru().holidaysForYear(year);
}

void forEachHoliday(int year, const std::function<void(const Holiday&)>& visit) {
    peru().forEachHoliday(year, visit);
}

bool isHoliday(const Date& date) {
    return peru().isHoliday(date);
}

std::optional<Holiday> holidayOn(const Date& date) {
    return peru().holidayOn(date);
}

} // namespace klend_ario::holidays::countries::pe
