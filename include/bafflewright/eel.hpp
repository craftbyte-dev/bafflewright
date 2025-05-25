#pragma once

#include <span>
#include <string_view>

namespace bw::eel {

/// What an eel climbs on a ramp: bristles set in a board, or studs cast in a tile, small for
/// elvers and large for older eels, or both, staggered.
enum class Substrate { bristle, small_studs, large_studs, mixed_studs };

/// A substrate's limits: the eels it serves, by length, the steepest it is laid at, the water it
/// is wetted with for each metre of its width, and how fast an eel climbs it.
struct Kind {
    Substrate substrate;
    std::string_view name;
    double least;
    double most;
    double steepest;
    double wetting;
    double climb;
};

/// Every substrate, in the order the program lists them.
std::span<const Kind> kinds();

/// The substrate of a name; an InputError naming the nearest when it is none.
const Kind& named(std::string_view name);

/// An eel ramp: a channel laid at an angle over a weir's head, as wide as its substrate.
struct Ramp {
    double head;
    double angle;
    double width;
    Substrate substrate;
};

/// A ramp worked out for the eels arriving at it: its length along its slope, the resting places
/// an eel needs on it, one every five metres, the water that wets it, the time an eel takes to
/// climb it, and whether its substrate serves eels from `least` to `most` long.
struct Plan {
    double length;
    int rests;
    double flow;
    double climb_time;
    bool too_steep;
    bool serves;
};

/// The longest an eel climbs without resting, m.
inline constexpr double between_rests = 5;

/// Works a ramp out. Throws InputError for a head, angle or width out of reason.
Plan plan(const Ramp& r, double least, double most);

}  // namespace bw::eel
