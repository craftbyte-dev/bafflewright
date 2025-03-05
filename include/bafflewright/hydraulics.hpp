#pragma once

#include <string>
#include <string_view>

namespace bw::hydraulics {

/// The flow over a weir running free, m3/s, by Poleni: 2/3 Cd b sqrt(2g) h^1.5, with h the head
/// over the crest. A sharp crested weir has Cd near 0.62; a broad crest or a rounded notch less.
double weir_flow(double width, double head, double coefficient = 0.62);

/// The head over a weir that passes a flow, m: Poleni turned round.
double weir_head(double width, double flow, double coefficient = 0.62);

/// The share of its free flow a weir passes when the water below rises over its crest, by
/// Villemonte: (1 - (h2 / h1)^1.5)^0.385, h1 and h2 the heads above and below over the crest.
/// It is 1 while the water below is under the crest.
double submergence(double upstream_head, double downstream_head);

/// The flow through an opening under water, m3/s: Cd A sqrt(2g dh) with dh the drop across it.
double orifice_flow(double area, double drop, double coefficient = 0.65);

/// The flow through a vertical slot, m3/s: Cd s h sqrt(2g dh), with s the slot's width, h the
/// depth above it and dh the drop across it, as Larinier gives it.
double slot_flow(double width, double depth, double drop, double coefficient = 0.75);

/// The speed of the jet a drop of water gives, m/s: sqrt(2g dh).
double jet_speed(double drop);

/// The power a pool takes in for each cubic metre of its water, W/m3: rho g Q dh / V. It is what
/// makes a pool turbulent, and a fish loses its way and tires in a pool that takes in too much.
double dissipation(double flow, double drop, double volume);

/// The Froude number of water running at a speed and depth: under 1 it streams, over 1 it shoots.
double froude(double speed, double depth);

/// A slope written as a share (0.05), a percentage (5%) or one in so many (1:20), as a share.
/// Throws InputError when it is none of these, or is not more than nothing and less than 1.
double parse_slope(std::string_view text);

/// A slope for people, as "1:20 (5.0%)".
std::string show_slope(double slope);

}  // namespace bw::hydraulics
