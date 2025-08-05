#include "bafflewright/profile.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "run.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace pf = bw::profile;

namespace {

// eleven slots 0.2 m apart from a sill at 12.5 m, 0.3 m wide, in pools 3 by 2.4 m
bw::pass::Pass eleven() {
    return {bw::pass::Type::vertical_slot,
            11,
            0.3,
            3.0,
            2.4,
            12.5,
            10.5,
            0.75,
            0,
            std::nullopt,
            std::nullopt,
            1,
            0};
}

}  // namespace

TEST_CASE("at the design levels every slot drops alike") {
    // 0.5 m over the top sill and the water below a step under the last pool's level
    pf::Profile f = pf::through(eleven(), 13.0, 10.5 + 0.5 - 0.2);
    REQUIRE(f.slots.size() == 11);
    REQUIRE(f.pools.size() == 10);
    CHECK_THAT(f.flow, WithinRel(bw::hydraulics::slot_flow(0.3, 0.5, 0.2), 1e-6));
    for (const pf::Slot& s : f.slots) {
        CHECK_THAT(s.drop, WithinAbs(0.2, 1e-6));
        CHECK_THAT(s.depth, WithinAbs(0.5, 1e-6));
    }
    CHECK_THAT(f.most_drop(), WithinAbs(0.2, 1e-6));
    CHECK_THAT(f.least_depth(), WithinAbs(0.5, 1e-6));
    double power = bw::hydraulics::dissipation(f.flow, 0.2, 3.0 * 2.4 * 0.5);
    CHECK_THAT(f.most_dissipation(), WithinRel(power, 1e-5));
    CHECK_FALSE(f.dry);
    CHECK_FALSE(f.drowned);
}

TEST_CASE("high water below backs up the lower pools and shrinks their steps") {
    pf::Profile low = pf::through(eleven(), 13.0, 10.8);
    pf::Profile high = pf::through(eleven(), 13.0, 11.6);
    CHECK(high.flow < low.flow);
    // the last step is smaller with the tail backed up
    CHECK(high.slots.back().drop < low.slots.back().drop);
    // and less flows, so the top step, at the same depth, is smaller too
    CHECK(high.slots.front().drop <= low.slots.front().drop);
    // the levels fall through the pass to the tailwater
    CHECK_THAT(high.slots.back().below, WithinAbs(11.6, 1e-6));
}

TEST_CASE("low water below lets the last slot fall free") {
    pf::Profile f = pf::through(eleven(), 13.0, 9.0);
    CHECK_THAT(f.slots.back().below, WithinAbs(10.5, 1e-6));
    CHECK(f.slots.back().drop > 0.2);
}

TEST_CASE("a pass with the water under its exit, and one drowned") {
    pf::Profile dry = pf::through(eleven(), 12.4, 10);
    CHECK(dry.dry);
    CHECK(dry.flow == 0);
    CHECK(dry.least_depth() == 0);
    pf::Profile drowned = pf::through(eleven(), 13.0, 13.2);
    CHECK(drowned.drowned);
    CHECK(drowned.flow == 0);
    CHECK_THROWS_AS(pf::through(eleven(), std::nan(""), 10), bw::InputError);
}

TEST_CASE("the example pass at the river's middle flow") {
    auto file = bw::site::load(testing::example("mill-brook.ini"));
    auto p = bw::pass::of(file);
    pf::Profile f = pf::at(file.site, p, 4.0);
    CHECK(f.flow > 0.1);
    CHECK(f.flow < 0.4);
    CHECK(f.most_drop() < 0.2);
    CHECK(f.least_depth() > 0.4);
}

namespace {

// six weirs 0.15 m apart with 0.4 m notches, pools 2.5 by 2 m and 1 m deep under the crests
bw::pass::Pass weirs() {
    return {bw::pass::Type::pool_weir,
            6,
            0.4,
            2.5,
            2.0,
            12.5,
            11.75,
            0.62,
            1.0,
            std::nullopt,
            std::nullopt,
            1,
            0};
}

}  // namespace

TEST_CASE("over free weirs each pool stands the notch's head over the next crest") {
    // a head over each notch less than the step, and the water below well under the last crest,
    // so every weir falls free into the pool below it
    pf::Profile f = pf::through(weirs(), 12.6, 11.0);
    CHECK(f.notches);
    REQUIRE(f.slots.size() == 6);
    double head = 12.6 - 12.5;
    CHECK_THAT(f.flow, WithinRel(bw::hydraulics::weir_flow(0.4, head, 0.62), 1e-6));
    for (std::size_t k = 0; k < 5; ++k) {
        CHECK_THAT(f.slots[k].depth, WithinAbs(head, 1e-6));
        CHECK_THAT(f.slots[k].drop, WithinAbs(0.15, 1e-6));
    }
    CHECK_THAT(f.least_notch(), WithinAbs(head, 1e-6));
    // the pools are a metre deeper than the notches
    CHECK_THAT(f.least_depth(), WithinAbs(1.0 + head, 1e-6));
    CHECK(f.most_dissipation() > 0);
}

TEST_CASE("a head over the notches greater than the step drowns each weir from below") {
    // streaming flow: each pool stands over the crest above it
    pf::Profile f = pf::through(weirs(), 12.8, 11.0);
    for (std::size_t k = 0; k + 1 < f.slots.size(); ++k) {
        CHECK(f.slots[k].below > f.slots[k].sill);
    }
    CHECK(f.flow < bw::hydraulics::weir_flow(0.4, 0.3, 0.62));
    CHECK_THAT(f.slots.front().above, WithinAbs(12.8, 1e-6));
}

TEST_CASE("high water below drowns the lower weirs") {
    pf::Profile free = pf::through(weirs(), 12.8, 11.0);
    pf::Profile drowned = pf::through(weirs(), 12.8, 12.1);
    CHECK(drowned.flow < free.flow);
    CHECK(drowned.slots.back().drop < 0.15);
    CHECK_THAT(drowned.slots.back().below, WithinAbs(12.1, 1e-9));
    // the levels still reach the headwater at the top
    CHECK_THAT(drowned.slots.front().above, WithinAbs(12.8, 1e-6));
    pf::Profile flood = pf::through(weirs(), 12.8, 12.9);
    CHECK(flood.drowned);
    pf::Profile dry = pf::through(weirs(), 12.4, 11.0);
    CHECK(dry.dry);
    CHECK(dry.least_notch() == 0);
}

TEST_CASE("the water down a bypass") {
    bw::pass::Pass p{};
    p.type = bw::pass::Type::bypass;
    p.slots = 2;
    p.channel = bw::bypass::Channel{1.2, 1.5, 0.0125, 0.036};
    p.exit_floor = 12.6;
    p.entrance_floor = 10.6;
    pf::Profile f = pf::through(p, 13.1, 10.9);
    CHECK(f.channel);
    REQUIRE(f.slots.size() == 1);
    CHECK_THAT(f.flow, WithinRel(p.channel->flow(0.5), 1e-12));
    CHECK_THAT(f.least_depth(), WithinAbs(0.5, 1e-12));
    CHECK(f.most_drop() == 0);
    CHECK_THAT(f.most_dissipation(),
               WithinRel(999.7 * 9.80665 * 0.0125 * f.flow / p.channel->area(0.5), 1e-12));
    CHECK(pf::through(p, 12.5, 10).dry);
    CHECK(pf::through(p, 13.1, 13.2).drowned);
}

TEST_CASE("the water down a Denil channel, and the flight a fish must swim") {
    bw::pass::Pass p{};
    p.type = bw::pass::Type::denil;
    p.baffles = bw::denil::Channel{0.15, 0.5, 0.5};
    p.flights = 2;
    p.exit_floor = 12.6;
    p.entrance_floor = 10.6;
    p.pool_width = 0.5 / 0.6;
    pf::Profile f = pf::through(p, 13.1, 10.9);
    CHECK(f.channel);
    CHECK_THAT(f.flow, WithinRel(bw::denil::flow({0.15, 0.5, 0.5}), 1e-12));
    CHECK_THAT(f.run, WithinRel(p.length() / 2, 1e-12));
    CHECK_THAT(f.slots.front().jet, WithinRel(bw::denil::speed({0.15, 0.5, 0.5}), 1e-12));
    CHECK(pf::through(p, 12.5, 10).dry);
}
