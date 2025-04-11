#include "bafflewright/culvert.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/error.hpp"
#include "bafflewright/swim.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace cu = bw::culvert;
namespace sp = bw::species;

TEST_CASE("how high a fish leaps, and the pool it leaps from") {
    const sp::Species& salmon = sp::find("salmon");
    double u = bw::swim::burst_speed(salmon, 10);
    CHECK_THAT(cu::leap_height(salmon, 10, 90), WithinRel(u * u / (2 * 9.80665), 1e-12));
    // 5.72 m/s at sixty degrees: about 1.25 m
    CHECK_THAT(cu::leap_height(salmon, 10), WithinAbs(1.25, 0.01));
    // colder water, a lower leap
    CHECK(cu::leap_height(salmon, 4) < cu::leap_height(salmon, 10));
    CHECK(cu::leap_height(sp::find("chub"), 10) == 0);
    CHECK_THROWS_AS(cu::leap_height(salmon, 10, 0), bw::InputError);
    CHECK_THAT(cu::take_off(0.8), WithinAbs(1.0, 1e-12));
    CHECK(cu::take_off(-0.2) == 0);
}

TEST_CASE("the water in a culvert's barrel") {
    cu::Box b{12, 2.0, 0.01, 0.015, 0, 1};
    double d = cu::depth(b, 1.5);
    // a rectangle carries (1/n) A R^(2/3) S^(1/2)
    double a = 2.0 * d;
    double r = a / (2.0 + 2 * d);
    CHECK_THAT(a * std::pow(r, 2.0 / 3) * 0.1 / 0.015, WithinRel(1.5, 1e-6));
    CHECK_THROWS_AS(cu::depth({0, 2, 0.01, 0.015, 0, 1}, 1), bw::InputError);
    CHECK_THROWS_AS(cu::depth({12, 2, 0.01, 0.015, -1, 1}, 1), bw::InputError);
}

TEST_CASE("a fish's way through a culvert") {
    const sp::Species& salmon = sp::find("salmon");
    const sp::Species& chub = sp::find("chub");
    cu::Box smooth{12, 1.5, 0.005, 0.015, 0, 1};
    CHECK(cu::through(smooth, 2.5, salmon, 10).verdict == "gets through");
    // a perched outlet holds back a fish that does not leap
    cu::Box perched{12, 1.5, 0.005, 0.015, 0.4, 1};
    CHECK(cu::through(perched, 2.5, chub, 10).verdict == "the fall");
    CHECK(cu::through(perched, 2.5, salmon, 10).verdict == "gets through");
    // and a leaper too when the pool below is shallow
    cu::Box shallow_pool{12, 1.5, 0.005, 0.015, 0.4, 0.3};
    CHECK(cu::through(shallow_pool, 2.5, salmon, 10).verdict == "the fall");
    // a thin film of water over a wide floor
    cu::Box wide{12, 4.0, 0.005, 0.015, 0, 1};
    CHECK(cu::through(wide, 0.1, salmon, 10).verdict == "too shallow");
    // a long steep barrel runs too fast for a small fish
    cu::Box steep{60, 1.2, 0.04, 0.013, 0, 1};
    cu::Passage p = cu::through(steep, 1.5, sp::find("dace"), 8);
    CHECK(p.verdict == "too fast");
    CHECK(p.speed > 2);
}
