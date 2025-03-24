#pragma once

#include <string>
#include <vector>

#include "bafflewright/ini.hpp"
#include "bafflewright/site.hpp"

namespace bw::pass {

/// The kinds of pass the program knows.
enum class Type { vertical_slot, pool_weir };

/// A pass as a site file's [pass] section gives it: a channel of pools from the exit at its top,
/// in the water above the weir, to the entrance at its foot, in the water below. Slot k, from 0 at
/// the exit, has its sill at exit_floor less k steps, the last at entrance_floor.
struct Pass {
    Type type;
    int slots;
    /// The width of each slot, or of each notch in a pool and weir pass, m.
    double slot;
    double pool_length;
    double pool_width;
    double exit_floor;
    double entrance_floor;
    double coefficient;

    /// The step between the sills of two slots, m.
    double step() const;

    /// The level of a slot's sill, m, 0 the exit.
    double sill(int k) const;

    /// The pools between the slots.
    int pools() const { return slots - 1; }

    /// The length over its pools, m.
    double length() const;
};

/// The name of a type, as a site file writes it: vertical-slot, pool-weir.
const char* type_name(Type t);

/// Reads a [pass] section. Throws InputError naming the line of a key that is missing, cannot be
/// read, or makes no pass: fewer than two slots, an exit below the entrance.
Pass read(const ini::Section& s);

/// The pass a site file gives; an InputError when it has no [pass] section.
Pass of(const site::File& f);

}  // namespace bw::pass
