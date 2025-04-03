#include "bafflewright/assess.hpp"

#include <catch2/catch_test_macros.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

namespace as = bw::assess;
namespace pf = bw::profile;
namespace sp = bw::species;

namespace {

pf::Profile with(double drop, double depth, double power) {
    pf::Profile p{13, 11, 0.2, {}, {}, false, false, false};
    p.slots.push_back({12.5, 13, 13 - drop, depth, drop, 1.5});
    p.pools.push_back({13 - drop, depth, 3.6, power});
    return p;
}

}  // namespace

TEST_CASE("a fish is judged by its own needs") {
    const sp::Species& salmon = sp::find("salmon");
    const sp::Species& roach = sp::find("roach");
    CHECK(as::judge(with(0.18, 0.6, 120), salmon) == as::Fault::none);
    CHECK(as::judge(with(0.18, 0.6, 120), roach) == as::Fault::steep);
    CHECK(as::judge(with(0.08, 0.6, 120), roach) == as::Fault::rough);
    CHECK(as::judge(with(0.08, 0.6, 90), roach) == as::Fault::none);
    CHECK(as::judge(with(0.18, 0.4, 120), salmon) == as::Fault::shallow);
    // a hair over the step is still within it
    CHECK(as::judge(with(0.2005, 0.6, 120), salmon) == as::Fault::none);
    pf::Profile dry = with(0.1, 0.6, 50);
    dry.dry = true;
    CHECK(as::judge(dry, salmon) == as::Fault::dry);
    pf::Profile drowned = with(0.1, 0.6, 50);
    drowned.drowned = true;
    CHECK(as::judge(drowned, salmon) == as::Fault::drowned);
    CHECK(std::string(as::fault_name(as::Fault::shallow)) == "too shallow");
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
