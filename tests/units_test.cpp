#include "bafflewright/units.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"

using bw::units::Kind;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace u = bw::units;

TEST_CASE("bare numbers are in the held units") {
    CHECK_THAT(u::parse("0.15", Kind::length), WithinAbs(0.15, 1e-12));
    CHECK_THAT(u::parse("12", Kind::area), WithinAbs(12, 1e-12));
    CHECK_THAT(u::parse("6.3", Kind::volume), WithinAbs(6.3, 1e-12));
    CHECK_THAT(u::parse("11", Kind::temperature), WithinAbs(11, 1e-12));
    CHECK_THAT(u::parse("20", Kind::time), WithinAbs(20, 1e-12));
    CHECK_THAT(u::parse("3.4", Kind::mass), WithinAbs(3.4, 1e-12));
    CHECK_THAT(u::parse("0.25", Kind::flow), WithinAbs(0.25, 1e-12));
    CHECK_THAT(u::parse("1.7", Kind::speed), WithinAbs(1.7, 1e-12));
    CHECK_THAT(u::parse("450", Kind::power), WithinAbs(450, 1e-12));
    CHECK_THAT(u::parse("150", Kind::dissipation), WithinAbs(150, 1e-12));
}

TEST_CASE("units written with the number") {
    CHECK_THAT(u::parse("15 cm", Kind::length), WithinAbs(0.15, 1e-12));
    CHECK_THAT(u::parse("6in", Kind::length), WithinAbs(0.1524, 1e-12));
    CHECK_THAT(u::parse("2.5 ha", Kind::area), WithinAbs(25000, 1e-9));
    CHECK_THAT(u::parse("250 l/s", Kind::flow), WithinAbs(0.25, 1e-12));
    CHECK_THAT(u::parse("250 L/s", Kind::flow), WithinAbs(0.25, 1e-12));
    CHECK_THAT(u::parse("35 cfs", Kind::flow), WithinRel(0.99108, 1e-4));
    CHECK_THAT(u::parse("8.64 ML/d", Kind::flow), WithinAbs(0.1, 1e-12));
    CHECK_THAT(u::parse("50F", Kind::temperature), WithinAbs(10, 1e-12));
    CHECK_THAT(u::parse("283.15 K", Kind::temperature), WithinAbs(10, 1e-12));
    CHECK_THAT(u::parse("3 days", Kind::time), WithinAbs(3 * u::day, 1e-9));
    CHECK_THAT(u::parse("90 cm/s", Kind::speed), WithinAbs(0.9, 1e-12));
    CHECK_THAT(u::parse("10 ft/s", Kind::speed), WithinAbs(3.048, 1e-12));
    CHECK_THAT(u::parse("1.2 kW", Kind::power), WithinAbs(1200, 1e-9));
    CHECK_THAT(u::parse("0.2 kW/m3", Kind::dissipation), WithinAbs(200, 1e-9));
    CHECK_THAT(u::parse("450 g", Kind::mass), WithinAbs(0.45, 1e-12));
}

TEST_CASE("what is not a quantity of its kind") {
    CHECK_THROWS_WITH(u::parse("cm", Kind::length), ContainsSubstring("length needs a number"));
    CHECK_THROWS_WITH(u::parse("5 kg", Kind::flow), ContainsSubstring("kg is not a unit of flow"));
    CHECK_THROWS_WITH(u::parse("-300C", Kind::temperature),
                      ContainsSubstring("colder than absolute zero"));
    CHECK_THROWS_AS(u::parse("12 ha", Kind::length), bw::InputError);
    CHECK_THROWS_AS(u::parse("nan", Kind::speed), bw::InputError);
    CHECK(u::knows("cfs", Kind::flow));
    CHECK_FALSE(u::knows("cfs", Kind::speed));
}

TEST_CASE("quantities expressed and shown") {
    CHECK_THAT(u::express(0.25, "l/s", Kind::flow), WithinAbs(250, 1e-9));
    CHECK_THAT(u::express(10, "F", Kind::temperature), WithinAbs(50, 1e-12));
    CHECK(u::show(0.153, Kind::length) == "0.15 m");
    CHECK(u::show(0.25, Kind::flow) == "0.250 m3/s");
    CHECK(u::show(1.234, Kind::speed) == "1.23 m/s");
    CHECK(u::show(148.6, Kind::dissipation) == "149 W/m3");
    CHECK(u::figure(11.04, Kind::temperature) == "11.0");
    CHECK(std::string(u::name(Kind::dissipation)) == "power in a pool");
    CHECK_THROWS_AS(u::express(1, "m3", Kind::area), bw::InputError);
}

TEST_CASE("times read best in their own unit") {
    CHECK(u::duration(45) == "45 s");
    CHECK(u::duration(4.25) == "4.2 s");
    CHECK(u::duration(1080) == "18 min");
    CHECK(u::duration(6.5 * 3600) == "6.5 h");
    CHECK(u::duration(12 * u::day) == "12.0 d");
    CHECK(u::show(3 * u::day, Kind::time) == "3.0 d");
}

TEST_CASE("every kind's units, each of which it reads") {
    for (Kind k : u::kinds) {
        INFO(u::name(k));
        auto names = u::spellings(k);
        CHECK_FALSE(names.empty());
        for (const std::string& n : names) {
            CHECK(u::knows(n, k));
            CHECK_NOTHROW(u::parse("1 " + n, k));
        }
        CHECK(u::knows(u::bare_unit(k), k));
    }
    CHECK(u::spellings(Kind::flow) ==
          std::vector<std::string>{"m3/s", "L/s", "m3/h", "ML/d", "cfs", "cms", "lps"});
    CHECK(u::bare_unit(Kind::flow) == "m3/s");
    CHECK(u::bare_unit(Kind::temperature) == "C");
    CHECK(u::bare_unit(Kind::dissipation) == "W/m3");
}

TEST_CASE("a value in a unit taken to its held unit") {
    CHECK_THAT(u::held(50, "F", Kind::temperature), WithinAbs(10, 1e-12));
    CHECK_THAT(u::held(120, "l/s", Kind::flow), WithinAbs(0.12, 1e-12));
    CHECK_THROWS_AS(u::held(1, "kg", Kind::area), bw::InputError);
}
