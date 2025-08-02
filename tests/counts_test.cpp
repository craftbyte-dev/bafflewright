#include "bafflewright/counts.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace ct = bw::counts;
namespace dt = bw::date;

namespace {

std::string message(const std::string& text) {
    try {
        ct::read(bw::csv::parse(text));
    } catch (const bw::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("counts read and put in date order") {
    auto c = ct::read(
        bw::csv::parse("date,species,up,down\n2024-06-03,salmon,2,0\n2024-06-01,Salmon,1,\n"
                       "2024-06-01,sea-trout,4,1\n"));
    REQUIRE(c.size() == 3);
    CHECK(c[0].date == dt::Date{2024, 6, 1});
    CHECK(c[0].fish->key == "salmon");
    CHECK(c[0].down == 0);
    CHECK(c[1].fish->key == "sea-trout");
    CHECK(c[2].up == 2);
    // a counter that counts only fish going up
    auto ups = ct::read(bw::csv::parse("date,species,up\n2024-06-01,chub,3\n"));
    CHECK(ups[0].down == 0);
}

TEST_CASE("a counter's mistakes are named with their lines") {
    CHECK_THAT(message("date,species,up\n2024-06-01,cod,3\n"),
               ContainsSubstring("line 2: no fish cod"));
    CHECK_THAT(message("date,species,up\n2024-06-01,chub,2.5\n"),
               ContainsSubstring("line 2: up is a whole number of fish"));
    CHECK_THAT(message("date,species,up\n2024-06-01,chub,-1\n"), ContainsSubstring("whole number"));
    CHECK_THAT(message("date,species,up\n2024-06-01,chub,1\n2024-06-01,chub,2\n"),
               ContainsSubstring("line 3: chub is counted twice on 2024-06-01"));
    CHECK_THAT(message("date,species,up\n2024-13-01,chub,1\n"),
               ContainsSubstring("line 2: a date is written"));
    CHECK_THAT(message("date,fish,up\n"), ContainsSubstring("no column species"));
}

TEST_CASE("a run's timing by the shares of it gone up") {
    // twenty fish over five days: 1, 4, 10, 4, 1
    std::vector<ct::Count> c;
    const auto* salmon = &bw::species::find("salmon");
    int ups[] = {1, 4, 10, 4, 1};
    for (int i = 0; i < 5; ++i) {
        c.push_back({{2024, 10, 10 + i}, salmon, ups[i], i == 4 ? 2 : 0});
    }
    CHECK(ct::by_share(c, 0.05) == dt::Date{2024, 10, 10});
    CHECK(ct::by_share(c, 0.5) == dt::Date{2024, 10, 12});
    CHECK(ct::by_share(c, 0.95) == dt::Date{2024, 10, 13});
    auto r = ct::runs(c);
    REQUIRE(r.size() == 1);
    CHECK(r[0].up == 20);
    CHECK(r[0].down == 2);
    CHECK(r[0].peak == dt::Date{2024, 10, 12});
    CHECK(r[0].peak_count == 10);
    CHECK(r[0].first == dt::Date{2024, 10, 10});
    CHECK(r[0].last == dt::Date{2024, 10, 14});
    CHECK(r[0].spread() == 4);
    CHECK_THROWS_AS(ct::by_share({{{2024, 1, 1}, salmon, 0, 1}}, 0.5), bw::InputError);
}

TEST_CASE("runs by fish and year, and a year with none going up left out") {
    const auto* salmon = &bw::species::find("salmon");
    const auto* trout = &bw::species::find("sea-trout");
    std::vector<ct::Count> c{{{2023, 7, 1}, trout, 3, 0},
                             {{2023, 8, 1}, salmon, 2, 0},
                             {{2024, 8, 1}, salmon, 0, 1},
                             {{2024, 9, 1}, trout, 1, 0}};
    auto r = ct::runs(c);
    REQUIRE(r.size() == 3);
    CHECK(r[0].fish == salmon);
    CHECK(r[0].year == 2023);
    CHECK(r[1].fish == trout);
    CHECK(r[2].year == 2024);
}

TEST_CASE("the example counter") {
    auto c = ct::load(testing::example("mill-brook-counts.csv"));
    auto r = ct::runs(c);
    CHECK(r.size() == 6);
    for (const ct::Run& run : r) {
        CHECK(run.early <= run.middle);
        CHECK(run.middle <= run.late);
        CHECK(run.first <= run.early);
        CHECK(run.late <= run.last);
    }
    CHECK_THROWS_WITH(ct::load("no-such-counts.csv"), ContainsSubstring("no-such-counts.csv"));
}

TEST_CASE("the fish that went up in each band of the river's flows") {
    // ten days of flow 1 to 10, and salmon going up on the two highest
    std::vector<bw::flows::Day> days;
    for (int i = 1; i <= 10; ++i) {
        days.push_back({{2024, 9, i}, static_cast<double>(i)});
    }
    bw::flows::Record record(days);
    const auto* salmon = &bw::species::find("salmon");
    std::vector<ct::Count> c{
        {{2024, 9, 1}, salmon, 1, 0}, {{2024, 9, 9}, salmon, 5, 0}, {{2024, 9, 10}, salmon, 10, 0}};
    auto bands = ct::by_flow(c, *salmon, record);
    REQUIRE(bands.size() == 6);
    int days_in = 0;
    int fish_in = 0;
    for (const auto& b : bands) {
        days_in += b.days;
        fish_in += b.fish;
    }
    CHECK(days_in == 10);
    CHECK(fish_in == 16);
    // the top band holds the highest day, exceeded on none: ten fish on one day of ten
    CHECK(bands[0].fish == 10);
    CHECK(bands[0].preference(10, 16) > 5);
    CHECK(bands[0].from_flow >= bands[0].to_flow);
    CHECK(ct::Band{0, 0.1, 1, 1, 0, 0}.preference(10, 16) == 0);
    CHECK_THROWS_AS(ct::by_flow(c, bw::species::find("chub"), record), bw::InputError);
}

TEST_CASE("the fish that went up on spates") {
    // a steady 2 with one spate on the 9th and 10th, when most fish came
    double q[] = {2, 2, 2, 2, 2, 2, 2, 2, 10, 12, 2, 2, 2, 2};
    std::vector<bw::flows::Day> days;
    for (int i = 0; i < 14; ++i) {
        days.push_back({{2024, 10, i + 1}, q[i]});
    }
    bw::flows::Record record(days);
    const auto* salmon = &bw::species::find("salmon");
    std::vector<ct::Count> c{{{2024, 10, 2}, salmon, 1, 0},
                             {{2024, 10, 9}, salmon, 6, 0},
                             {{2024, 10, 10}, salmon, 3, 0},
                             {{2024, 10, 12}, salmon, 2, 0}};
    ct::OnSpates s = ct::on_spates(c, *salmon, record);
    // the season runs from the 2nd to the 12th: eleven days, two of them a spate
    CHECK(s.days == 11);
    CHECK(s.spate_days == 2);
    CHECK(s.fish == 12);
    CHECK(s.fish_on_spates == 9);
    CHECK_THAT(s.lift(), WithinAbs((9.0 / 12) / (2.0 / 11), 1e-12));
    CHECK(ct::OnSpates{0, 0, 5, 1}.lift() == 0);
    CHECK_THROWS_AS(ct::on_spates(c, bw::species::find("eel"), record), bw::InputError);
}

TEST_CASE("the busiest days at a counter") {
    const auto* salmon = &bw::species::find("salmon");
    const auto* trout = &bw::species::find("sea-trout");
    std::vector<ct::Count> c{{{2024, 9, 1}, salmon, 4, 0},
                             {{2024, 9, 1}, trout, 3, 0},
                             {{2024, 9, 2}, salmon, 6, 0},
                             {{2024, 9, 3}, trout, 6, 0},
                             {{2024, 9, 4}, salmon, 0, 2}};
    auto all = ct::busiest(c, {}, 10);
    REQUIRE(all.size() == 3);
    CHECK(all[0].first == bw::date::Date{2024, 9, 1});
    CHECK(all[0].second == 7);
    // of two days alike, the earlier first
    CHECK(all[1].first == bw::date::Date{2024, 9, 2});
    auto salmon_only = ct::busiest(c, {salmon}, 1);
    REQUIRE(salmon_only.size() == 1);
    CHECK(salmon_only[0].second == 6);
}

TEST_CASE("the fish that went up in each band of the water's temperature") {
    const auto* salmon = &bw::species::find("salmon");
    bw::temperature::Record water = bw::temperature::read(
        bw::csv::parse("date,temperature\n2024-10-01,7.5\n2024-10-02,8.1\n2024-10-03,11\n"));
    std::vector<ct::Count> c{{{2024, 10, 1}, salmon, 3, 0},
                             {{2024, 10, 2}, salmon, 2, 0},
                             {{2024, 10, 3}, salmon, 5, 0},
                             {{2024, 12, 25}, salmon, 9, 0}};
    auto bands = ct::by_temperature(c, *salmon, water);
    REQUIRE(bands.size() == 3);
    CHECK(bands[0] == std::make_pair(6.0, 3));
    CHECK(bands[1] == std::make_pair(8.0, 2));
    CHECK(bands[2] == std::make_pair(10.0, 5));
    CHECK_THROWS_AS(ct::by_temperature(c, bw::species::find("eel"), water), bw::InputError);
    CHECK_THROWS_AS(ct::by_temperature(c, *salmon, bw::temperature::Record()), bw::InputError);
}
