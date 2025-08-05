#pragma once

#include <optional>
#include <string>
#include <vector>

#include "bafflewright/bypass.hpp"
#include "bafflewright/denil.hpp"
#include "bafflewright/ini.hpp"
#include "bafflewright/site.hpp"

namespace bw::pass {

/// The kinds of pass the program knows.
enum class Type { vertical_slot, pool_weir, bypass, denil };

/// A pass as a site file's [pass] section gives it: a channel of pools from the exit at its top,
/// in the water above the weir, to the entrance at its foot, in the water below. Slot k, from 0 at
/// the exit, has its sill at exit_floor less k steps, the last at entrance_floor. In a pool and
/// weir pass, each slot is the notch in a cross wall and its sill the notch's crest.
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
    /// How far a pool's floor lies below the crest of the weir at its foot, m: a pool and weir
    /// pass's pools are deeper than their notches. Nothing in a vertical slot pass, whose pools'
    /// floors are its slots' sills.
    double pool_depth;
    /// A nature-like bypass's channel: its bed, banks, slope and roughness; the exit is its inlet
    /// and the entrance its outfall, and it has two slots, one at either end, for the rest of the
    /// program to read its floors by.
    std::optional<bypass::Channel> channel;
    /// A Denil pass's baffled channel, climbed in `flights` flights with a resting pool between
    /// two; its slots are its baffles.
    std::optional<denil::Channel> baffles;
    int flights;
    /// The water an attraction channel lets out beside the entrance, m3/s: it draws fish to the
    /// pass as the pass's own flow does, though no fish climbs it.
    double attraction;

    /// The floor of the pool above slot k, k from 1.
    double floor(int k) const { return sill(k) - pool_depth; }

    /// The step between the sills of two slots, m.
    double step() const;

    /// The level of a slot's sill, m, 0 the exit.
    double sill(int k) const;

    /// The pools between the slots.
    int pools() const { return slots - 1; }

    /// The length over its pools, m.
    double length() const;

    /// The fall the pass climbs from the water in its entrance to the water at its exit, m.
    double climbs() const { return open() ? exit_floor - entrance_floor : slots * step(); }

    /// A pass without pools: a bypass or a Denil channel, its water alike all the way down.
    bool open() const { return channel.has_value() || baffles.has_value(); }

    /// The floor's slope, as a share.
    double slope() const;
};

/// The name of a type, as a site file writes it: vertical-slot, pool-weir.
const char* type_name(Type t);

/// Reads a [pass] section. Throws InputError naming the line of a key that is missing, cannot be
/// read, or makes no pass: fewer than two slots, an exit below the entrance.
Pass read(const ini::Section& s);

/// A pass written as a site file's [pass] section, which `read` reads back.
std::string section(const Pass& p);

/// The pass a site file gives; an InputError when it has no [pass] section.
Pass of(const site::File& f);

}  // namespace bw::pass
