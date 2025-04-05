#include "bafflewright/design.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "run.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace ds = bw::design;
namespace sp = bw::species;

TEST_CASE("lengths are rounded up to five centimetres") {
    CHECK_THAT(ds::round_up(0.297), WithinAbs(0.30, 1e-12));
    CHECK_THAT(ds::round_up(0.30), WithinAbs(0.30, 1e-12));
    CHECK_THAT(ds::round_up(0.301), WithinAbs(0.35, 1e-12));
    CHECK_THAT(ds::round_up(2.7), WithinAbs(2.7, 1e-12));
}

TEST_CASE("a vertical slot pass for salmon and trout") {
    auto needs = bw::needs::of(sp::list("salmon,brown-trout"));
    ds::SlotPass p = ds::vertical_slot(needs, 2.59, 13.0);
    // 2.59 m in steps of no more than 0.20 m is 13 steps of 0.199 m
    CHECK(p.slots == 13);
    CHECK(p.pools == 12);
    CHECK_THAT(p.drop, WithinAbs(2.59 / 13, 1e-12));
    CHECK_THAT(p.slot, WithinAbs(0.30, 1e-12));
    CHECK_THAT(p.depth, WithinAbs(0.50, 1e-12));
    CHECK_THAT(p.flow, WithinRel(bw::hydraulics::slot_flow(0.3, 0.5, p.drop), 1e-12));
    // three salmon lengths, longer than ten slots
    CHECK_THAT(p.pool_length, WithinAbs(3.0, 1e-12));
    CHECK(p.dissipation <= 200);
    CHECK_THAT(p.exit_floor, WithinAbs(12.5, 1e-12));
    CHECK_THAT(p.entrance_floor, WithinAbs(12.5 - 12 * 2.59 / 13, 1e-12));
    CHECK_THAT(p.length, WithinAbs(12 * 3.2, 1e-9));
    CHECK_THAT(p.slope, WithinRel(2.59 / 38.4, 1e-12));
}

TEST_CASE("pools grow until the water in them is calm enough") {
    // a narrow slot for a small trout makes a small pool, too rough at a 0.2 m step
    auto needs = bw::needs::of(sp::list("brown-trout"));
    ds::SlotPass p = ds::vertical_slot(needs, 1.0, 13.0);
    CHECK(p.slots == 5);
    CHECK_THAT(p.slot, WithinAbs(0.15, 1e-12));
    double first = bw::hydraulics::dissipation(p.flow, p.drop, 1.5 * 1.2 * 0.5);
    CHECK(first > 200);
    CHECK(p.dissipation <= 200);
    CHECK(p.pool_length > 1.5);
    // and keep their shape as they grow
    CHECK_THAT(p.pool_width / p.pool_length, WithinAbs(0.8, 0.05));
    CHECK_THROWS_AS(ds::vertical_slot(needs, 0, 13), bw::InputError);
}

TEST_CASE("the operating range over the months the fish run") {
    auto file = bw::site::load(testing::example("mill-brook.ini"));
    auto record = bw::flows::load(file.site.flows_path);
    unsigned months = sp::months_of(file.site.fish);
    ds::Range r = ds::operating_range(file.site, record, months);
    CHECK(r.low_flow < r.high_flow);
    CHECK(r.headwater_low < r.headwater_high);
    CHECK(r.tailwater_low < r.tailwater_high);
    CHECK(r.head_least <= r.head_most);
    // on this river the head is greatest at low flow
    CHECK_THAT(r.head_most, WithinAbs(file.site.head(r.low_flow), 1e-9));
    CHECK_THROWS_AS(ds::operating_range(file.site, record, months, 0.1, 0.95), bw::InputError);
}

TEST_CASE("a pool and weir pass for the fish of a lowland river") {
    auto needs = bw::needs::of(sp::list("chub,roach,dace"));
    ds::WeirPass p = ds::pool_weir(needs, 0.78, 21.3);
    // steps of no more than the roach's 0.10 m
    CHECK(p.weirs == 8);
    CHECK(p.pools == 7);
    CHECK_THAT(p.drop, WithinAbs(0.0975, 1e-12));
    CHECK_THAT(p.notch, WithinAbs(0.20, 1e-12));
    CHECK_THAT(p.head, WithinAbs(0.25, 1e-12));
    CHECK_THAT(p.pool_depth, WithinAbs(1.0, 1e-12));
    CHECK(p.streaming);
    CHECK_THAT(p.flow, WithinRel(bw::hydraulics::weir_flow(0.2, 0.25, 0.62), 1e-12));
    CHECK(p.dissipation <= 100);
    CHECK_THAT(p.exit_crest, WithinAbs(21.05, 1e-12));
    CHECK_THAT(p.entrance_crest, WithinAbs(21.05 - 7 * 0.0975, 1e-12));
    CHECK_THROWS_AS(ds::pool_weir(needs, -1, 21), bw::InputError);
}

TEST_CASE("a step larger than the head over the notch plunges") {
    auto needs = bw::needs::of(sp::list("brown-trout"));
    ds::WeirPass p = ds::pool_weir(needs, 1.0, 13);
    CHECK_THAT(p.drop, WithinAbs(0.2, 1e-12));
    CHECK_THAT(p.head, WithinAbs(0.2, 1e-12));
    CHECK_FALSE(p.streaming);
}
