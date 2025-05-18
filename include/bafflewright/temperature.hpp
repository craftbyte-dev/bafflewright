#pragma once

#include <map>
#include <string>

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

  private:
    std::map<long, double> days_;
};

/// Reads a record from a table with a date and a temperature column. Temperatures run from 0 C to
/// 35 C; a day given twice is refused.
Record read(const csv::Table& table);

/// Reads a record from a file.
Record load(const std::string& path);

}  // namespace bw::temperature
