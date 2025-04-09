#include "bafflewright/bypass.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace bp = bw::bypass;

TEST_CASE("a trapezoid's area, wetted edge and top") {
    bp::Channel c{2.0, 1.5, 0.02, 0.05};
    CHECK_THAT(c.area(0.4), WithinAbs((2.0 + 0.6) * 0.4, 1e-12));
    CHECK_THAT(c.wetted(0.4), WithinAbs(2.0 + 0.8 * std::sqrt(3.25), 1e-12));
    CHECK_THAT(c.top(0.4), WithinAbs(3.2, 1e-12));
    CHECK(c.flow(0) == 0);
}

TEST_CASE("the depth a flow runs at, by Manning") {
    // a wide rectangle runs at q = h^(5/3) S^(1/2) / n for each metre of its width
    bp::Channel wide{100.0, 0, 0.01, 0.04};
    double h = wide.normal_depth(100 * std::pow(0.5, 5.0 / 3.0) * 0.1 / 0.04);
    CHECK_THAT(h, WithinAbs(0.5, 0.005));
    bp::Channel c{2.0, 1.5, 0.02, 0.05};
    double d = c.normal_depth(0.6);
    CHECK_THAT(c.flow(d), WithinRel(0.6, 1e-9));
    // more flow runs deeper, a steeper bed shallower
    CHECK(c.normal_depth(1.2) > d);
    bp::Channel steep{2.0, 1.5, 0.04, 0.05};
    CHECK(steep.normal_depth(0.6) < d);
    CHECK_THROWS_AS(c.normal_depth(0), bw::InputError);
    CHECK_THROWS_WITH(bp::Channel({0, 1, 0.02, 0.05}).normal_depth(1),
                      ContainsSubstring("bed is more than nothing"));
    CHECK_THROWS_WITH(bp::Channel({2, 1, 0.3, 0.05}).normal_depth(1),
                      ContainsSubstring("under one in five"));
    CHECK_THROWS_AS(bp::Channel({2, -1, 0.02, 0.05}).normal_depth(1), bw::InputError);
    CHECK_THROWS_AS(bp::Channel({2, 1, 0.02, 0.5}).normal_depth(1), bw::InputError);
}

TEST_CASE("roughness from the stones of the bed") {
    CHECK_THAT(bp::strickler(0.2), WithinAbs(std::pow(0.2, 1.0 / 6) / 21.1, 1e-12));
    CHECK(bp::strickler(0.4) > bp::strickler(0.1));
    CHECK_THROWS_AS(bp::strickler(0), bw::InputError);
    CHECK_THROWS_AS(bp::strickler(5), bw::InputError);
}

TEST_CASE("the water in a bypass at a flow") {
    bp::Channel c{2.0, 1.5, 0.02, 0.05};
    bp::Water w = bp::at(c, 0.6);
    CHECK_THAT(w.speed, WithinRel(0.6 / c.area(w.depth), 1e-12));
    CHECK_THAT(w.dissipation, WithinRel(999.7 * 9.80665 * 0.02 * w.speed, 1e-12));
    CHECK(w.froude < 1);
}
