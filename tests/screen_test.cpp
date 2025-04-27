#include "bafflewright/screen.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/units.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace sc = bw::screen;
namespace sp = bw::species;

TEST_CASE("a young fish's limits at a screen") {
    const sp::Species& salmon = sp::find("salmon");
    sc::Limit smolt = sc::limit(salmon, 0.12);
    // a smolt cruises at two lengths a second: about 0.24 m/s
    CHECK_THAT(smolt.approach, WithinAbs(0.24, 0.005));
    CHECK_THAT(smolt.approach, WithinRel(bw::swim::cruising_speed(salmon, 0.12), 1e-12));
    // and is 0.11 of its length thick: 13 mm
    CHECK_THAT(smolt.gap, WithinAbs(0.0132, 1e-12));
    CHECK_THROWS_AS(sc::limit(salmon, 0.005), bw::InputError);
    CHECK_THROWS_AS(sc::limit(salmon, 1.2), bw::InputError);
}

TEST_CASE("the strictest of several fish") {
    std::vector<sc::Limit> l{sc::limit(sp::find("salmon"), 0.12), sc::limit(sp::find("eel"), 0.07)};
    sc::Governing g = sc::strictest(l);
    CHECK(g.approach_by->key == "eel");
    CHECK(g.gap_by->key == "eel");
    CHECK(g.approach < 0.12);
    CHECK_THROWS_AS(sc::strictest({}), bw::InputError);
}

TEST_CASE("the screen a flow needs") {
    sc::Size s = sc::size_for(2.0, 0.25, 1.6);
    CHECK_THAT(s.area, WithinAbs(8, 1e-12));
    CHECK_THAT(s.width, WithinAbs(5, 1e-12));
    CHECK_THROWS_AS(sc::size_for(0, 0.25, 1), bw::InputError);
    CHECK_THROWS_AS(sc::size_for(1, 0.25, 0), bw::InputError);
}

TEST_CASE("a rack's open area, the speed through its gaps and the head it loses") {
    sc::Bars b{0.0125, 0.008, sc::Shape::rectangular, 90};
    CHECK_THAT(sc::open_share(b), WithinAbs(0.0125 / 0.0205, 1e-12));
    CHECK_THAT(sc::through_gaps(b, 0.25), WithinAbs(0.25 * 0.0205 / 0.0125, 1e-12));
    // 2.42 (8 / 12.5)^(4/3) 0.25^2 / 2g
    CHECK_THAT(sc::head_loss(b, 0.25),
               WithinRel(2.42 * std::pow(0.64, 4.0 / 3) * 0.0625 / 19.6133, 1e-9));
    // teardrop bars lose less, a leaning rack less still
    sc::Bars tear{0.0125, 0.008, sc::Shape::teardrop, 90};
    CHECK(sc::head_loss(tear, 0.25) < sc::head_loss(b, 0.25));
    sc::Bars lean{0.0125, 0.008, sc::Shape::rectangular, 30};
    CHECK_THAT(sc::head_loss(lean, 0.25), WithinRel(0.5 * sc::head_loss(b, 0.25), 1e-12));
    CHECK_THAT(sc::sweeping(lean, 0.5), WithinAbs(0.5 * std::cos(bw::units::pi / 6), 1e-12));
    CHECK_THAT(sc::pressing(lean, 0.5), WithinAbs(0.25, 1e-12));
    CHECK_THAT(sc::sweeping(b, 0.5), WithinAbs(0, 1e-12));
    CHECK_THROWS_AS(sc::open_share({0, 0.008, sc::Shape::rounded, 90}), bw::InputError);
    CHECK_THROWS_AS(sc::head_loss({0.01, 0.008, sc::Shape::rounded, 0}, 0.2), bw::InputError);
}

TEST_CASE("bar shapes by name") {
    CHECK(sc::shape_named("Teardrop") == sc::Shape::teardrop);
    CHECK(std::string(sc::shape_name(sc::Shape::rounded_front)) == "rounded-front");
    CHECK_THROWS_WITH(sc::shape_named("roundd"),
                      Catch::Matchers::ContainsSubstring("did you mean rounded?"));
}
