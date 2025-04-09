#pragma once

namespace bw::bypass {

/// A nature-like bypass: a stony channel round the weir at a gentle slope, as a stream would run,
/// of trapezoidal section. Its water runs at the depth friction holds it to, by Manning.
struct Channel {
    /// The bed's width, m.
    double bed;
    /// The banks' slope, so many across for one up.
    double sides;
    /// The bed's slope, as a share.
    double slope;
    /// Manning's roughness, s/m^(1/3).
    double roughness;

    double area(double depth) const;
    double wetted(double depth) const;
    double top(double depth) const;

    /// The flow at a depth, m3/s: A R^(2/3) S^(1/2) / n.
    double flow(double depth) const;

    /// The depth a flow runs at, m, found by halving. Throws InputError for a flow of nothing.
    double normal_depth(double flow) const;
};

/// Manning's roughness of a bed of stones of a median size by Strickler: d50^(1/6) / 21.1.
double strickler(double d50);

/// The water in a bypass at a flow.
struct Water {
    double depth;
    double speed;
    double froude;
    /// The power the water spends on each cubic metre of the channel, rho g S V, W/m3.
    double dissipation;
};

/// The water in a channel at a flow. Throws InputError for a channel with a bed or slope of
/// nothing, or banks steeper than upright.
Water at(const Channel& c, double flow);

}  // namespace bw::bypass
