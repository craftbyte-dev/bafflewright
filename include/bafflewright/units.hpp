#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace bw::units {

/// What a quantity measures, and so which units it may be written in. Every quantity is held in
/// SI: metres, square metres, cubic metres, degrees Celsius, seconds, kilograms, cubic metres a
/// second, metres a second, watts, and watts for each cubic metre of a pool.
enum class Kind { length, area, volume, temperature, time, mass, flow, speed, power, dissipation };

/// A quantity read into its held unit. A bare number is taken in the held unit, but for a time,
/// which is taken in seconds too. Throws InputError naming the text when it is neither a number
/// nor a number with a unit of the kind.
double parse(std::string_view text, Kind kind);

/// Whether a unit is one a kind may be written in, as "cfs" for a flow.
bool knows(std::string_view unit, Kind kind);

/// A value in a unit of a kind, taken to its held unit. Throws InputError for a unit the kind
/// is not written in.
double held(double value, std::string_view unit, Kind kind);

/// A quantity in its held unit, expressed in another unit of the same kind.
double express(double held, std::string_view unit, Kind kind);

/// Every kind, in order.
inline constexpr Kind kinds[] = {Kind::length, Kind::area,       Kind::volume, Kind::temperature,
                                 Kind::time,   Kind::mass,       Kind::flow,   Kind::speed,
                                 Kind::power,  Kind::dissipation};

/// The units a kind may be written in, as spelt, and the one a bare number is taken in.
std::vector<std::string> spellings(Kind kind);
std::string bare_unit(Kind kind);

/// The name of a kind, as "flow".
const char* name(Kind kind);

/// The unit a kind is shown in: m, m2, m3, C, s, kg, m3/s, m/s, W, W/m3.
const char* unit_of(Kind kind);

/// The number alone, in the unit of its kind, to the places that unit is read to.
std::string figure(double held, Kind kind);

/// A quantity for people, its figure and unit, as "0.45 m" or "0.250 m3/s".
std::string show(double held, Kind kind);

/// A time for people in the unit that reads best: seconds under two minutes, minutes under two
/// hours, hours under two days and days after, as "45 s", "18 min", "6.5 h" or "12.0 d".
std::string duration(double seconds);

/// Seconds in a day.
inline constexpr double day = 86400;

/// Pi, kept here so every file reads it the same way.
inline constexpr double pi = 3.14159265358979323846;

/// The acceleration of gravity, m/s2.
inline constexpr double gravity = 9.80665;

/// The density of fresh water near 10 C, kg/m3.
inline constexpr double water = 999.7;

}  // namespace bw::units
