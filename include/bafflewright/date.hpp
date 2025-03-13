#pragma once

#include <string>
#include <string_view>

namespace bw::date {

/// A day of the Gregorian calendar.
struct Date {
    int year;
    int month;
    int day;

    /// Days since 1 January 1970, negative before it.
    long serial() const;

    /// The day as "2025-07-14".
    std::string str() const;

    friend bool operator==(const Date&, const Date&) = default;
    friend auto operator<=>(const Date&, const Date&) = default;
};

/// Whether a year has a 29 February.
bool leap(int year);

/// Days in a month of a year.
int days_in(int year, int month);

/// Reads a date written as 2025-07-14. Throws InputError for anything else, or a day that is not
/// in its month.
Date parse(std::string_view text);

/// The date so many days after 1 January 1970.
Date from_serial(long serial);

/// Days from one date to another, negative when the second is earlier.
long between(const Date& from, const Date& to);

}  // namespace bw::date
