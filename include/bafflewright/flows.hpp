#pragma once

#include <array>
#include <string>
#include <utility>
#include <vector>

#include "bafflewright/csv.hpp"
#include "bafflewright/date.hpp"

namespace bw::flows {

/// A day's mean flow in the river, m3/s.
struct Day {
    date::Date date;
    double flow;
};

/// A river's daily flows, in date order, each day once. Days may be missing, as when a gauge was
/// out of order, and are then left out of every figure rather than guessed.
class Record {
  public:
    Record() = default;
    explicit Record(std::vector<Day> days, std::string name = "");

    const std::vector<Day>& days() const { return days_; }
    const std::string& name() const { return name_; }
    std::size_t size() const { return days_.size(); }

    /// The days from the first to the last, gaps and all.
    long span() const;

    /// The flow exceeded on a share of the days, m3/s: Q95 is exceeded(0.95), the low flow the
    /// river is above on all but one day in twenty. Days are ranked by Weibull's plotting position
    /// and the flow between two ranks read off the line between them.
    double exceeded(double share) const;

    /// The share of the days a flow is exceeded on.
    double exceedance(double flow) const;

    double mean() const;
    double least() const;
    double most() const;

    /// The mean flow in each month, January first; nothing (NaN) for a month with no day in it.
    std::array<double, 12> monthly_means() const;

    /// The days in a set of months, bit 0 for January.
    Record months(unsigned mask) const;

    /// The record with every flow times a factor, as a drier or wetter future would give it, and
    /// its low flows times a second factor more, as a drought deepens them most: a flow below the
    /// record's median is scaled by `factor` and then by `low` in proportion to how far below.
    Record scaled(double factor, double low = 1) const;

  private:
    std::vector<Day> days_;
    std::vector<double> sorted_;
    std::string name_;
};

/// The column of a table whose name starts with "flow", and the unit its name gives, m3/s when
/// it gives none. An InputError when there is no such column or its unit is not one of flow.
std::pair<std::size_t, std::string> flow_column(const csv::Table& table);

/// Reads a record from a table with a date column and a column whose name starts with "flow",
/// perhaps naming its unit as "flow l/s"; m3/s unless it does.
Record read(const csv::Table& table, const std::string& name = "");

/// Reads a record from a file.
Record load(const std::string& path);

/// A spate: a rise of the river that salmon and sea trout wait for to run, from the day it rose
/// above its threshold to the last day before it fell back below it.
struct Spate {
    date::Date start;
    date::Date peak;
    date::Date end;
    double base;
    double most;
    long days() const { return date::between(start, end) + 1; }
};

/// The spates in a record: a day whose flow rises from the day before to `rise` times the least
/// of the week before it or more, and above the record's median, starts one; it lasts while the
/// flow stays above half way between that least and its peak. Days missing from the record end a
/// spate.
std::vector<Spate> spates(const Record& r, double rise = 2);

/// Each year's least mean flow over `days` days running, the dry spell a river's fish and its
/// pass's exit must come through, for the years the record holds all of such a run in.
std::vector<std::pair<int, double>> annual_minima(const Record& r, int days = 7);

/// The share of a river's flow that comes from the ground rather than straight off the land after
/// rain, by the Institute of Hydrology's method: the least flow of each five days, those well
/// under their neighbours taken as turning points of the base flow, and the base flow the line
/// between them, never above the flow. Throws InputError for a record without a gap-free run long
/// enough for two turning points.
double base_flow_index(const Record& r);

/// The flow exceeded on each share as a curve, for a chart: pairs of share and flow.
std::vector<std::pair<double, double>> duration_curve(const Record& r, int points = 21);

}  // namespace bw::flows
