#include "bafflewright/hydraulics.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace hy = bw::hydraulics;

TEST_CASE("a weir running free, and the head it holds") {
    // 2/3 * 0.62 * 18 * sqrt(2 * 9.80665) * 0.3^1.5
    CHECK_THAT(hy::weir_flow(18, 0.3), WithinRel(2.0 / 3 * 0.62 * 18 * 4.42869 * 0.164317, 1e-5));
    CHECK_THAT(hy::weir_flow(18, 0.3), WithinAbs(5.41, 0.01));
    CHECK(hy::weir_flow(18, 0) == 0);
    double q = hy::weir_flow(4.5, 0.42, 0.55);
    CHECK_THAT(hy::weir_head(4.5, q, 0.55), WithinRel(0.42, 1e-12));
    CHECK_THROWS_AS(hy::weir_flow(0, 0.3), bw::InputError);
    CHECK_THROWS_AS(hy::weir_flow(5, -0.1), bw::InputError);
    CHECK_THROWS_WITH(hy::weir_flow(5, 0.1, 1.4), ContainsSubstring("from 0.2 to 1"));
}

TEST_CASE("a weir drowned from below passes less") {
    CHECK(hy::submergence(0.3, 0) == 1);
    CHECK(hy::submergence(0.3, -0.2) == 1);
    CHECK_THAT(hy::submergence(0.3, 0.15),
               WithinRel(std::pow(1 - std::pow(0.5, 1.5), 0.385), 1e-12));
    // the higher the water below, the less goes over
    CHECK(hy::submergence(0.3, 0.25) < hy::submergence(0.3, 0.15));
    CHECK_THROWS_AS(hy::submergence(0.3, 0.3), bw::InputError);
    CHECK_THROWS_AS(hy::submergence(0, 0.1), bw::InputError);
}

TEST_CASE("an opening, a slot and the jet a drop gives") {
    CHECK_THAT(hy::jet_speed(0.2), WithinAbs(1.981, 0.001));
    CHECK_THAT(hy::orifice_flow(0.09, 0.2), WithinRel(0.65 * 0.09 * hy::jet_speed(0.2), 1e-12));
    // a 0.3 m slot 1.0 m deep with a 0.15 m step between pools
    CHECK_THAT(hy::slot_flow(0.3, 1.0, 0.15), WithinAbs(0.386, 0.001));
    CHECK(hy::slot_flow(0.3, 1.0, 0) == 0);
    CHECK_THROWS_AS(hy::slot_flow(0, 1, 0.1), bw::InputError);
    CHECK_THROWS_AS(hy::jet_speed(-0.1), bw::InputError);
    CHECK_THROWS_AS(hy::orifice_flow(0.1, std::nan(""), 0.6), bw::InputError);
}

TEST_CASE("the power a pool takes in") {
    // 0.386 m3/s falling 0.15 m into a pool of 2.6 x 2.1 x 1.0 m
    CHECK_THAT(hy::dissipation(0.386, 0.15, 2.6 * 2.1), WithinAbs(104, 0.5));
    CHECK(hy::dissipation(0, 0.15, 5) == 0);
    CHECK_THROWS_AS(hy::dissipation(0.3, 0.15, 0), bw::InputError);
    CHECK_THAT(hy::froude(1.0, 0.25), WithinAbs(0.639, 0.001));
}

TEST_CASE("slopes in every way they are written") {
    CHECK_THAT(hy::parse_slope("1:20"), WithinAbs(0.05, 1e-15));
    CHECK_THAT(hy::parse_slope(" 5% "), WithinAbs(0.05, 1e-15));
    CHECK_THAT(hy::parse_slope("0.05"), WithinAbs(0.05, 1e-15));
    CHECK_THAT(hy::parse_slope("2:30"), WithinAbs(1.0 / 15, 1e-15));
    CHECK_THROWS_WITH(hy::parse_slope("1:0"), ContainsSubstring("written 1:20"));
    CHECK_THROWS_WITH(hy::parse_slope("x%"), ContainsSubstring("written 5%"));
    CHECK_THROWS_WITH(hy::parse_slope("steep"), ContainsSubstring("0.05, 5% or 1:20"));
    CHECK_THROWS_AS(hy::parse_slope("0"), bw::InputError);
    CHECK_THROWS_AS(hy::parse_slope("1:1"), bw::InputError);
    CHECK(hy::show_slope(0.05) == "1:20 (5.0%)");
    CHECK(hy::show_slope(0.125) == "1:8.0 (12.5%)");
}
