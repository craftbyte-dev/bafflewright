#include "bafflewright/date.hpp"

#include <cstdio>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"

namespace bw::date {

bool leap(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in(int year, int month) {
    constexpr int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) {
        throw InputError("a month is 1 to 12, not " + std::to_string(month));
    }
    return month == 2 && leap(year) ? 29 : days[month - 1];
}

long Date::serial() const {
    // Howard Hinnant's days from civil
    long y = year - (month <= 2 ? 1 : 0);
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400;
    long mp = (month + 9) % 12;
    long doy = (153 * mp + 2) / 5 + day - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

Date from_serial(long z) {
    z += 719468;
    long era = (z >= 0 ? z : z - 146096) / 146097;
    long doe = z - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long y = yoe + era * 400;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long mp = (5 * doy + 2) / 153;
    long d = doy - (153 * mp + 2) / 5 + 1;
    long m = mp < 10 ? mp + 3 : mp - 9;
    return Date{static_cast<int>(y + (m <= 2 ? 1 : 0)), static_cast<int>(m), static_cast<int>(d)};
}

std::string Date::str() const {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", year, month, day);
    return buf;
}

Date parse(std::string_view input) {
    std::string_view t = text::trim(input);
    auto parts = text::split(t, '-');
    auto whole = [](const std::string& s) {
        auto v = text::number(s);
        return v && *v == static_cast<int>(*v) && s.find_first_not_of("0123456789") == s.npos
                   ? static_cast<int>(*v)
                   : -1;
    };
    if (parts.size() == 3 && parts[0].size() == 4 && parts[1].size() == 2 && parts[2].size() == 2) {
        int y = whole(parts[0]);
        int m = whole(parts[1]);
        int d = whole(parts[2]);
        if (y > 0 && m >= 1 && m <= 12 && d >= 1 && d <= days_in(y, m)) {
            return Date{y, m, d};
        }
    }
    throw InputError("a date is written as 2025-07-14, not " + std::string(t));
}

long between(const Date& from, const Date& to) {
    return to.serial() - from.serial();
}

}  // namespace bw::date
