#include "bafflewright/eel.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace el = bw::eel;

TEST_CASE("the substrates and their names") {
    CHECK(el::kinds().size() == 4);
    CHECK(el::named(" Bristle ").substrate == el::Substrate::bristle);
    CHECK_THROWS_WITH(el::named("bristles"), ContainsSubstring("did you mean bristle?"));
    for (const el::Kind& k : el::kinds()) {
        CHECK(k.least < k.most);
        CHECK(k.steepest <= 45);
        CHECK(k.climb > 0);
    }
}

TEST_CASE("a bristle ramp over a weir") {
    el::Plan p = el::plan({2.0, 30, 0.3, el::Substrate::bristle}, 0.07, 0.4);
    // 2 m at thirty degrees is 4 m along the slope
    CHECK_THAT(p.length, WithinAbs(4.0, 1e-9));
    CHECK(p.rests == 0);
    CHECK_THAT(p.flow, WithinAbs(0.0012, 1e-12));
    CHECK_THAT(p.climb_time, WithinAbs(100, 1e-9));
    CHECK_FALSE(p.too_steep);
    CHECK(p.serves);
}

TEST_CASE("a long ramp rests its eels, and studs too steep or too small") {
    el::Plan p = el::plan({4.0, 20, 0.5, el::Substrate::small_studs}, 0.07, 0.3);
    CHECK_THAT(p.length, WithinAbs(4.0 / std::sin(20 * 3.14159265358979323846 / 180), 1e-9));
    CHECK(p.rests == 2);
    CHECK_FALSE(p.serves);
    CHECK(el::plan({1.0, 40, 0.3, el::Substrate::large_studs}, 0.15, 0.5).too_steep);
    // exactly five metres needs no rest
    CHECK(el::plan({2.5, 30, 0.3, el::Substrate::bristle}, 0.1, 0.2).rests == 0);
    CHECK_THROWS_AS(el::plan({0, 30, 0.3, el::Substrate::bristle}, 0.1, 0.2), bw::InputError);
    CHECK_THROWS_AS(el::plan({1, 90, 0.3, el::Substrate::bristle}, 0.1, 0.2), bw::InputError);
    CHECK_THROWS_AS(el::plan({1, 30, 0.01, el::Substrate::bristle}, 0.1, 0.2), bw::InputError);
    CHECK_THROWS_AS(el::plan({1, 30, 0.3, el::Substrate::bristle}, 0.3, 0.2), bw::InputError);
}
