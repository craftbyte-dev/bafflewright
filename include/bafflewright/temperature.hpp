#pragma once

#include <map>
#include <string>
#include <utility>

#include "bafflewright/csv.hpp"
#include "bafflewright/date.hpp"

namespace bw::temperature {

/// A river's daily mean water temperatures, C. A day the record does not hold is read as the
/// nearest day it does within a week, and beyond that as the fallback a caller gives.
class Record {
  public:
    Record() = default;
    explicit Record(std::map<long, double> days) : days_(std::move(days)) {}

    std::size_t size() const { return days_.size(); }

    /// The water's temperature on a day.
    double on(const date::Date& d, double fallback) const;

    /// The mean of the days in a month, 1 to 12, or the fallback when none is held.
    double monthly_mean(int month, double fallback) const;

    /// The least and most of the days in a set of months, bit 0 for January; the fallback for
    /// both when none is held.
    std::pair<double, double> range(unsigned months, double fallback) const;

    /// The first and last day held. Throws InputError for an empty record.
    date::Date first() const;
    date::Date last() const;

  private:
    std::map<long, double> days_;
};

/// Reads a record from a table with a date and a temperature column. Temperatures run from 0 C to
/// 35 C; a day given twice is refused.
Record read(const csv::Table& table);

/// Reads a record from a file.
Record load(const std::string& path);

}  // namespace bw::temperature
