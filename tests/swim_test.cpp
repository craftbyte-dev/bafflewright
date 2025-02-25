#include "bafflewright/swim.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace sp = bw::species;
namespace sw = bw::swim;

TEST_CASE("muscle is slower in cold water and in a longer fish") {
    // 0.040 L^0.26 at 15 C
    CHECK_THAT(sw::contraction_time(1.0, 15), WithinAbs(0.040, 1e-12));
    CHECK_THAT(sw::contraction_time(1.0, 5), WithinAbs(0.080, 1e-12));
    CHECK_THAT(sw::contraction_time(0.5, 15), WithinRel(0.040 * std::pow(0.5, 0.26), 1e-12));
    CHECK(sw::contraction_time(0.9, 15) > sw::contraction_time(0.3, 15));
    CHECK_THROWS_AS(sw::contraction_time(0, 10), bw::InputError);
    CHECK_THROWS_AS(sw::contraction_time(0.5, 35), bw::InputError);
    CHECK_THROWS_AS(sw::contraction_time(0.5, -1), bw::InputError);
}

TEST_CASE("a salmon's burst and an eel's") {
    const sp::Species& salmon = sp::find("salmon");
    // 0.7 * 0.9 / (2 * 0.040 * 0.9^0.26 * 2^0.5) at 10 C
    double tc = 0.040 * std::pow(0.9, 0.26) * std::sqrt(2.0);
    CHECK_THAT(sw::burst_speed(salmon, 10), WithinRel(0.63 / (2 * tc), 1e-12));
    CHECK_THAT(sw::burst_speed(salmon, 10), WithinAbs(5.72, 0.01));
    // a smaller fish of the kind is slower
    CHECK(sw::burst_speed(salmon, 10, 0.5) < sw::burst_speed(salmon, 10));
    const sp::Species& eel = sp::find("eel");
    CHECK_THAT(sw::burst_speed(eel, 15),
               WithinAbs(0.3 * 0.15 / (2 * 0.040 * std::pow(0.15, 0.26)), 1e-12));
    CHECK(sw::burst_speed(eel, 15) < 1.0);
    CHECK_THROWS_AS(sw::burst_speed(eel, 15, -0.1), bw::InputError);
}

TEST_CASE("a fish cruises without end and tires above its cruising speed") {
    const sp::Species& trout = sp::find("brown-trout");
    double cruise = sw::cruising_speed(trout);
    // two lengths a second for the salmon and trout
    CHECK_THAT(cruise / trout.length, WithinAbs(2.0, 0.01));
    CHECK(std::isinf(sw::endurance(trout, cruise * 0.9)));
    CHECK_THAT(sw::endurance(trout, cruise * 1.0001), WithinRel(200 * 60.0, 0.01));
    // and holds eight lengths a second for about ten seconds
    CHECK_THAT(sw::endurance(trout, 8 * trout.length), WithinAbs(10, 0.2));
}

TEST_CASE("the farthest a fish gets against running water") {
    const sp::Species& salmon = sp::find("salmon");
    sw::Ascent slow = sw::best_ascent(salmon, 1.0, 10);
    CHECK(slow.unlimited);
    CHECK(std::isinf(slow.distance));

    sw::Ascent a = sw::best_ascent(salmon, 4.0, 10);
    CHECK_FALSE(a.unlimited);
    CHECK_FALSE(a.stopped);
    // the best speed is the water's and a length over |b|
    CHECK_THAT(a.speed, WithinRel(4.0 + 0.9 / 1.18, 1e-12));
    CHECK_THAT(a.distance, WithinRel((a.speed - 4.0) * a.time, 1e-12));
    // swimming a little faster or slower gets it less far
    for (double dv : {-0.2, 0.2}) {
        double u = a.speed + dv;
        double t = std::exp(salmon.endurance_a + salmon.endurance_b * u / salmon.length);
        CHECK((u - 4.0) * t < a.distance);
    }

    // near its burst the best speed is the burst itself
    double burst = sw::burst_speed(salmon, 10);
    sw::Ascent fast = sw::best_ascent(salmon, burst - 0.3, 10);
    CHECK_THAT(fast.speed, WithinAbs(burst, 1e-12));

    sw::Ascent none = sw::best_ascent(salmon, burst + 0.1, 10);
    CHECK(none.stopped);
    CHECK(none.distance == 0);
    CHECK_THROWS_AS(sw::best_ascent(salmon, -1, 10), bw::InputError);
}

TEST_CASE("the fastest water a fish gets a distance up") {
    const sp::Species& chub = sp::find("chub");
    double v = sw::fastest_water(chub, 10, 12);
    CHECK_THAT(sw::best_ascent(chub, v, 12).distance, WithinRel(10, 1e-6));
    // a longer run must be slower water
    CHECK(sw::fastest_water(chub, 50, 12) < v);
    // and colder water slows the fish
    CHECK(sw::fastest_water(chub, 10, 6) < v);
    CHECK_THROWS_AS(sw::fastest_water(chub, 0, 12), bw::InputError);
}
