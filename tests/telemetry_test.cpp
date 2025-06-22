#include "bafflewright/telemetry.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace te = bw::telemetry;

TEST_CASE("moments read and written") {
    CHECK(te::parse_time("1970-01-02") == 86400);
    CHECK(te::parse_time("1970-01-01 01:02:03") == 3723);
    CHECK(te::parse_time("1970-01-01T01:02") == 3720);
    CHECK(te::show_time(te::parse_time("2023-09-14 06:30:05")) == "2023-09-14 06:30:05");
    CHECK(te::show_time(-1) == "1969-12-31 23:59:59");
    for (const char* bad : {"2023-09-14 6:30", "2023-09-14 24:00", "2023-09-14 06:60",
                            "2023-09-14 06", "14/09/2023", "2023-09-14 06:30:00:00"}) {
        INFO(bad);
        CHECK_THROWS_WITH(te::parse_time(bad), ContainsSubstring("a time is written as"));
    }
}

TEST_CASE("each tag's way through the pass") {
    std::vector<te::Detection> d{
        {"A", "approach", 100}, {"A", "approach", 200}, {"A", "entrance", 3700},
        {"A", "exit", 5500},    {"B", "approach", 50},  {"B", "entrance", 900},
        {"B", "entrance", 950}, {"C", "approach", 400}, {"D", "exit", 9000},
        {"E", "counter", 10},
    };
    auto t = te::tracks(d, {});
    REQUIRE(t.size() == 4);
    // first seen first: B, A, C, D; E only at another antenna
    CHECK(t[0].tag == "B");
    CHECK(t[1].tag == "A");
    CHECK(*t[1].approached == 100);
    CHECK(*t[1].entered == 3700);
    CHECK(*t[1].exited == 5500);
    CHECK_FALSE(t[0].exited);
    CHECK(t[0].last == 950);
    CHECK_FALSE(t[2].entered);
    // a fish seen only leaving came to the weir and entered, unseen
    CHECK(*t[3].approached == 9000);
    CHECK(*t[3].entered == 9000);

    te::Efficiency e = te::efficiency(t);
    CHECK(e.approached == 4);
    CHECK(e.entered == 3);
    CHECK(e.exited == 2);
    CHECK_THAT(e.attraction, WithinAbs(0.75, 1e-12));
    CHECK_THAT(e.passage, WithinAbs(2.0 / 3, 1e-12));
    CHECK_THAT(e.overall, WithinAbs(0.5, 1e-12));
    REQUIRE(e.to_enter.size() == 3);
    CHECK_THAT(e.to_enter[1], WithinAbs(1.0, 1e-12));
    CHECK_THAT(e.to_pass[0], WithinAbs(0.5, 1e-12));
    CHECK_THROWS_AS(te::efficiency({}), bw::InputError);
}

TEST_CASE("antennas named otherwise") {
    te::Antennas a{"below", "a1", "a2"};
    auto t = te::tracks({{"A", "below", 0}, {"A", "a1", 10}, {"A", "a2", 20}}, a);
    CHECK(*t[0].exited == 20);
}

TEST_CASE("shares of a set of figures") {
    CHECK(te::quantile({3, 1, 2}, 0.5) == 2);
    CHECK_THAT(te::quantile({1, 2, 3, 4}, 0.5), WithinAbs(2.5, 1e-12));
    CHECK(te::quantile({5}, 0.9) == 5);
    CHECK(te::quantile({1, 9}, 1) == 9);
    CHECK_THROWS_AS(te::quantile({}, 0.5), bw::InputError);
    CHECK_THROWS_AS(te::quantile({1}, 2), bw::InputError);
}

TEST_CASE("detections read from a table, and the example's") {
    auto d = te::read(bw::csv::parse("time,tag,antenna\n2023-09-01 04:00,X1,Approach\n"));
    CHECK(d[0].antenna == "approach");
    CHECK_THROWS_WITH(te::read(bw::csv::parse("tag,antenna,time\nX1,,2023-09-01\n")),
                      ContainsSubstring("line 2: a detection names its tag and antenna"));
    CHECK_THROWS_WITH(te::read(bw::csv::parse("tag,antenna,time\nX1,exit,noon\n")),
                      ContainsSubstring("line 2: a time is written"));
    auto e = te::efficiency(te::tracks(te::load(testing::example("mill-brook-tags.csv")), {}));
    CHECK(e.approached == 54);
    CHECK(e.entered == 49);
    CHECK(e.exited == 41);
}

TEST_CASE("the share still below the top, by Kaplan and Meier") {
    // four fish: two pass at 1 h and 3 h, one is last seen at 2 h, one passes at 3 h too
    std::vector<te::Track> t{
        {"A", 0, 1800, 3600, 3600},
        {"B", 0, std::nullopt, std::nullopt, 7200},
        {"C", 0, 3600, 10800, 10800},
        {"D", 0, 3600, 10800, 10800},
        {"E", std::nullopt, std::nullopt, std::nullopt, 0},
    };
    auto steps = te::kaplan_meier(t);
    REQUIRE(steps.size() == 2);
    CHECK(steps[0].hours == 1);
    CHECK(steps[0].at_risk == 4);
    CHECK_THAT(steps[0].below, WithinAbs(0.75, 1e-12));
    // B leaves the watch at 2 h, so two are at risk at 3 h and both pass
    CHECK(steps[1].hours == 3);
    CHECK(steps[1].at_risk == 2);
    CHECK(steps[1].passed == 2);
    CHECK_THAT(steps[1].below, WithinAbs(0, 1e-12));
    CHECK(te::median_time(steps) == 3);
    CHECK_FALSE(te::median_time({{1, 4, 1, 0.75}}).has_value());
    CHECK_THROWS_AS(te::kaplan_meier({}), bw::InputError);
}

TEST_CASE("how well each antenna sees the fish that pass it") {
    std::vector<te::Detection> d{
        {"A", "approach", 1}, {"A", "entrance", 2}, {"A", "exit", 3}, {"B", "entrance", 4},
        {"B", "exit", 5},     {"C", "approach", 6}, {"C", "exit", 7}, {"D", "approach", 8},
    };
    auto seen = te::antenna_efficiency(d, {});
    REQUIRE(seen.size() == 2);
    // A, B and C went by the approach; it saw A and C
    CHECK(seen[0].antenna == "approach");
    CHECK(seen[0].known == 3);
    CHECK(seen[0].seen == 2);
    CHECK_THAT(seen[0].share(), WithinAbs(2.0 / 3, 1e-12));
    // A, B and C left the top, so went by the entrance; it saw A and B
    CHECK(seen[1].known == 3);
    CHECK(seen[1].seen == 2);
    CHECK(te::Seen{"x", 0, 0}.share() == 0);
}

TEST_CASE("the hours of the day fish enter and leave the pass") {
    CHECK(te::hour_of(te::parse_time("2023-09-01 23:59:59")) == 23);
    CHECK(te::hour_of(te::parse_time("2023-09-02 00:00:00")) == 0);
    CHECK(te::hour_of(-1) == 23);
    std::vector<te::Track> t{
        {"A", 0, te::parse_time("2023-09-01 21:10"), te::parse_time("2023-09-01 22:40"), 0},
        {"B", 0, te::parse_time("2023-09-01 09:05"), te::parse_time("2023-09-01 11:00"), 0},
        {"C", 0, te::parse_time("2023-09-02 03:00"), std::nullopt, 0},
    };
    te::Hours h = te::by_hour(t);
    CHECK(h.entered[21] == 1);
    CHECK(h.entered[9] == 1);
    CHECK(h.entered[3] == 1);
    CHECK(h.exited[22] == 1);
    CHECK(h.exited[11] == 1);
    CHECK_THAT(h.night_share(), WithinAbs(0.5, 1e-12));
    CHECK(te::Hours{}.night_share() == 0);
}
