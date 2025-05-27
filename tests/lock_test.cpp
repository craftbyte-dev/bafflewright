#include "bafflewright/lock.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::WithinRel;
namespace lk = bw::lock;

TEST_CASE("a chamber fills under a falling head") {
    lk::Chamber c{20, 1.5, 6, 0.25};
    double t = lk::fill_time(c);
    CHECK_THAT(t,
               WithinRel(2 * 20 * std::sqrt(6.0) / (0.6 * 0.25 * std::sqrt(2 * 9.80665)), 1e-12));
    // four times the head takes twice as long; twice the valve half as long
    lk::Chamber high = c;
    high.head = 24;
    CHECK_THAT(lk::fill_time(high), WithinRel(2 * t, 1e-12));
    lk::Chamber wide = c;
    wide.valve = 0.5;
    CHECK_THAT(lk::fill_time(wide), WithinRel(t / 2, 1e-12));
    CHECK_THROWS_AS(lk::fill_time({20, 1.5, 0, 0.25}), bw::InputError);
    CHECK_THROWS_AS(lk::fill_time({0.2, 1.5, 6, 0.25}), bw::InputError);
    CHECK_THROWS_AS(lk::fill_time({20, 1.5, 6, 0.25, 1.5}), bw::InputError);
}

TEST_CASE("a lock's cycle and the fish it lifts in a day") {
    lk::Chamber c{20, 1.5, 6, 0.25};
    lk::Cycle cy = lk::cycle(c, 1800, 900);
    CHECK_THAT(cy.total(), WithinRel(2700 + 2 * lk::fill_time(c), 1e-12));
    double n = lk::cycles_a_day(cy);
    CHECK(n == std::floor(86400 / cy.total()));
    CHECK_THAT(lk::capacity(c, cy, 2), WithinRel(n * 30 * 2, 1e-12));
    CHECK_THROWS_AS(lk::capacity(c, cy, 0), bw::InputError);
    CHECK_THROWS_AS(lk::cycle(c, -1, 0), bw::InputError);
    CHECK_THROWS_AS(lk::cycles_a_day({0, 0, 0, 0}), bw::InputError);
}
