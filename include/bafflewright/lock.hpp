#pragma once

namespace bw::lock {

/// A fish lock: a chamber fish swim into at the foot of a dam, filled through a valve until its
/// water stands level with the water above, when they swim out, then emptied again.
struct Chamber {
    /// The chamber's plan area, m2, and the depth of water in it when it is empty, m.
    double area;
    double depth;
    /// The head between the water below and above, m.
    double head;
    /// The filling valve's area, m2, and its discharge coefficient.
    double valve;
    double coefficient = 0.6;
};

/// The time a chamber takes to fill through its valve, s: the head across the valve falls as the
/// chamber fills, so the time is 2 A sqrt(H) / (Cd a sqrt(2g)). Emptying takes as long.
double fill_time(const Chamber& c);

/// A lock's cycle: the minutes the chamber stands open to draw fish in, the minutes it stands
/// full for them to swim out, and its filling and emptying between.
struct Cycle {
    double attract;
    double fill;
    double exit;
    double empty;
    double total() const { return attract + fill + exit + empty; }
};

/// A lock's cycle with the given minutes to attract and to let fish out, in seconds.
Cycle cycle(const Chamber& c, double attract, double exit);

/// The fish a lock lifts in a day at a density in its water when empty, fish to the cubic metre,
/// and the cycles it runs.
double cycles_a_day(const Cycle& c);
double capacity(const Chamber& c, const Cycle& cy, double density);

}  // namespace bw::lock
