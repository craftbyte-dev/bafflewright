#include "bafflewright/assess.hpp"

#include <catch2/catch_test_macros.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

namespace as = bw::assess;
namespace pf = bw::profile;
namespace sp = bw::species;

namespace {

pf::Profile with(double drop, double depth, double power) {
    pf::Profile p{13, 11, 0.2, {}, {}, false, false, false, false, 0, false};
    p.slots.push_back({12.5, 13, 13 - drop, depth, drop, 1.5});
    p.pools.push_back({13 - drop, depth, 3.6, power});
    return p;
}

}  // namespace

TEST_CASE("a fish is judged by its own needs") {
    const sp::Species& salmon = sp::find("salmon");
    const sp::Species& roach = sp::find("roach");
    CHECK(as::judge(with(0.18, 0.6, 120), salmon, 10) == as::Fault::none);
    CHECK(as::judge(with(0.18, 0.6, 120), roach, 10) == as::Fault::steep);
    CHECK(as::judge(with(0.08, 0.6, 120), roach, 10) == as::Fault::rough);
    CHECK(as::judge(with(0.08, 0.6, 90), roach, 10) == as::Fault::none);
    CHECK(as::judge(with(0.18, 0.4, 120), salmon, 10) == as::Fault::shallow);
    // a hair over the step is still within it
    CHECK(as::judge(with(0.2005, 0.6, 120), salmon, 10) == as::Fault::none);
    pf::Profile dry = with(0.1, 0.6, 50);
    dry.dry = true;
    CHECK(as::judge(dry, salmon, 10) == as::Fault::dry);
    pf::Profile drowned = with(0.1, 0.6, 50);
    drowned.drowned = true;
    CHECK(as::judge(drowned, salmon, 10) == as::Fault::drowned);
    CHECK(std::string(as::fault_name(as::Fault::shallow)) == "too shallow");
    // a jet of 1.5 m/s is beyond a bullhead, but not beyond a salmon in cold water
    pf::Profile jet = with(0.04, 0.6, 50);
    CHECK(as::judge(jet, sp::find("bullhead"), 4) == as::Fault::fast);
    CHECK(as::judge(jet, salmon, 2) == as::Fault::none);
    CHECK(std::string(as::fault_name(as::Fault::fast)) == "too fast");
}

TEST_CASE("the example pass over its fish's seasons") {
    auto file = bw::site::load(testing::example("mill-brook.ini"));
    auto pass = bw::pass::of(file);
    auto record = bw::flows::load(file.site.flows_path);
    auto seasons = as::season(file.site, pass, record);
    REQUIRE(seasons.size() == file.site.fish.size());
    for (const as::Season& s : seasons) {
        INFO(s.fish->key);
        CHECK(s.days > 0);
        CHECK(s.works <= s.days);
        CHECK(s.found <= s.works);
        int sum = 0;
        for (int f : s.faults) {
            sum += f;
        }
        CHECK(sum == s.days);
        CHECK(s.faults[0] == s.works);
    }
    // the salmon runs nine months of three years
    CHECK(seasons[0].fish->key == "salmon");
    CHECK(seasons[0].days == 3 * 275);
    // asking for none of the river finds it on every working day
    auto none = as::season(file.site, pass, record, 0);
    CHECK(none[0].found == none[0].works);
    CHECK_THROWS_AS(as::season(file.site, pass, record, 1.5), bw::InputError);
}

TEST_CASE("cold water through the season holds a weak swimmer back") {
    auto file = bw::site::load(testing::example("mill-brook.ini"));
    auto pass = bw::pass::of(file);
    auto record = bw::flows::load(file.site.flows_path);
    auto water = bw::temperature::load(file.site.temperatures_path);
    auto warm = as::season(file.site, pass, record, 0.05);
    auto daily = as::season(file.site, pass, record, 0.05, water);
    REQUIRE(daily.size() == warm.size());
    for (std::size_t i = 0; i < daily.size(); ++i) {
        CHECK(daily[i].days == warm[i].days);
    }
}

TEST_CASE("a fish must swim a channel's run without rest") {
    pf::Profile p{13, 11, 0.3, {}, {}, false, false, false, true, 40, false};
    p.slots.push_back({12.5, 13, 11.5, 0.5, 0, 1.3});
    p.pools.push_back({13, 0.5, 20, 60});
    // a salmon cruises faster than the water; a chub tires short of forty metres
    CHECK(as::judge(p, sp::find("salmon"), 10) == as::Fault::none);
    CHECK(as::judge(p, sp::find("dace"), 6) == as::Fault::fast);
}

TEST_CASE("a pass's year month by month") {
    auto file = bw::site::load(testing::example("ford-weir.ini"));
    auto pass = bw::pass::of(file);
    auto record = bw::flows::load(file.site.flows_path);
    auto year = as::by_month(file.site, pass, record);
    REQUIRE(year.size() == 12);
    CHECK(year[0].month == 1);
    // no fish of the ford runs in July or August
    CHECK(year[6].running.empty());
    CHECK_FALSE(year[6].share.has_value());
    CHECK(year[4].share.has_value());
    CHECK(*year[4].share >= 0);
    CHECK(*year[4].share <= 1);
    // a record of July alone has one month
    std::vector<bw::flows::Day> days{{{2024, 7, 1}, 1.2}, {{2024, 7, 2}, 1.3}};
    CHECK(as::by_month(file.site, pass, bw::flows::Record(days)).size() == 1);
}

TEST_CASE("a Denil channel is judged by the water in its openings, not by its power") {
    pf::Profile p{13, 11, 0.3, {}, {}, false, false, false, true, 10, true};
    p.slots.push_back({12.6, 13, 11.5, 0.4, 0, 1.3});
    p.pools.push_back({13, 0.4, 5, 1400});
    // 0.4 m in the openings is enough for a sea trout, and the power no matter
    CHECK(as::judge(p, sp::find("sea-trout"), 10) == as::Fault::none);
    p.baffled = false;
    CHECK(as::judge(p, sp::find("sea-trout"), 10) == as::Fault::shallow);
}

TEST_CASE("an attraction channel draws fish on more days") {
    auto file = bw::site::load(testing::example("mill-brook.ini"));
    auto pass = bw::pass::of(file);
    auto record = bw::flows::load(file.site.flows_path);
    auto without = as::season(file.site, pass, record);
    pass.attraction = 0.3;
    auto with_channel = as::season(file.site, pass, record);
    for (std::size_t i = 0; i < without.size(); ++i) {
        CHECK(with_channel[i].works == without[i].works);
        CHECK(with_channel[i].found >= without[i].found);
    }
    CHECK(with_channel[0].found > without[0].found);
}
