#include "bafflewright/cost.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace co = bw::cost;

namespace {

// eleven slots, ten pools of 3 by 2.4 m
bw::pass::Pass slots() {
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

TEST_CASE("the quantities of a vertical slot pass") {
    co::Quantities q = co::of(slots(), 0.9);
    CHECK_THAT(q.length, WithinAbs(32, 1e-12));
    CHECK_THAT(q.height, WithinAbs(1.2, 1e-12));
    // dug 32 m long, 3 m wide plus a metre, 1.5 m deep
    CHECK_THAT(q.dig, WithinAbs(32 * 4.0 * 1.5, 1e-9));
    CHECK_THAT(q.floor, WithinAbs(32 * 3.0 * 0.3, 1e-9));
    CHECK_THAT(q.sides, WithinAbs(2 * 32 * 1.2 * 0.3, 1e-9));
    // eleven cross walls of 2.4 x 1.2 less a 0.3 x 1.2 slot, 0.2 m thick
    CHECK_THAT(q.cross, WithinAbs(11 * (2.88 - 0.36) * 0.2, 1e-9));
    CHECK_THAT(q.concrete(), WithinAbs(q.floor + q.sides + q.cross, 1e-12));
    CHECK_THAT(q.shutters, WithinAbs(4 * 32 * 1.2 + 2 * 11 * 2.52, 1e-9));
    CHECK_THROWS_AS(co::of(slots(), 0), bw::InputError);
}

TEST_CASE("a pool and weir pass is the deeper for its pools") {
    bw::pass::Pass weirs{bw::pass::Type::pool_weir,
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
    co::Quantities q = co::of(weirs, 0.3);
    CHECK_THAT(q.height, WithinAbs(1.6, 1e-12));
    CHECK_THAT(q.cross, WithinAbs(6 * (2.0 * 1.6 - 0.2) * 0.2, 1e-9));
}

TEST_CASE("a pass priced") {
    co::Quantities q = co::of(slots(), 0.9);
    co::Rates r;
    co::Price p = co::price(q, r);
    CHECK_THAT(p.dig, WithinAbs(q.dig * 25, 1e-9));
    CHECK_THAT(p.concrete, WithinAbs(q.concrete() * 420, 1e-9));
    CHECK_THAT(p.works, WithinAbs(p.dig + p.concrete + p.shutters, 1e-9));
    CHECK_THAT(p.total, WithinRel(1.3 * p.works, 1e-12));
    r.contingency = -0.1;
    CHECK_THROWS_AS(co::price(q, r), bw::InputError);
}

TEST_CASE("a bypass is dug, lined with stone and given a sill") {
    bw::pass::Pass p{};
    p.type = bw::pass::Type::bypass;
    p.slots = 2;
    p.channel = bw::bypass::Channel{0.5, 1, 1.0 / 150, 0.0376};
    p.exit_floor = 30.69;
    p.entrance_floor = 29.16;
    co::Quantities q = co::of(p, 0.5);
    CHECK_THAT(q.length, WithinAbs(1.53 * 150, 1e-6));
    CHECK(q.stone > 0);
    CHECK(q.cross == 0);
    co::Price price = co::price(q, co::Rates{});
    CHECK_THAT(price.stone, WithinAbs(q.stone * 85, 1e-9));
    CHECK_THAT(price.works,
               WithinAbs(price.dig + price.concrete + price.shutters + price.stone, 1e-9));
}
