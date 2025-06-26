#include "bafflewright/check.hpp"

#include <set>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
namespace ck = bw::check;

namespace {

std::set<std::string> broken(const std::vector<ck::Finding>& f) {
    std::set<std::string> out;
    for (const ck::Finding& x : f) {
        out.emplace(x.rule);
    }
    return out;
}

}  // namespace

TEST_CASE("every rule has a name of its own") {
    std::set<std::string_view> names;
    for (const ck::Rule& r : ck::rules()) {
        CHECK(names.insert(r.name).second);
        CHECK_FALSE(r.says.empty());
    }
    CHECK(ck::rules().size() == 11);
}

TEST_CASE("the example passes keep every rule") {
    for (const char* name : {"mill-brook.ini", "ford-weir.ini", "lowmoor.ini"}) {
        INFO(name);
        auto f = bw::site::load(testing::example(name));
        auto p = bw::pass::of(f);
        auto record = bw::flows::load(f.site.flows_path);
        CHECK(ck::run(f.site, p, record).empty());
    }
}

TEST_CASE("a pass built too small and too steep for its fish") {
    auto f = bw::site::load(testing::example("mill-brook.ini"));
    auto p = bw::pass::of(f);
    p.slot = 0.2;
    p.pool_length = 2.0;
    p.slots = 10;
    auto found = ck::run(f.site, p, std::nullopt);
    CHECK(broken(found) == std::set<std::string>{"step", "slot", "pools"});
    CHECK_THAT(found[0].message, ContainsSubstring("chub climbs 0.130 m"));
}

TEST_CASE("a pass set too high or too low against the water") {
    auto f = bw::site::load(testing::example("mill-brook.ini"));
    auto record = bw::flows::load(f.site.flows_path);
    auto p = bw::pass::of(f);
    auto high = p;
    high.exit_floor += 1;
    high.entrance_floor += 1;
    auto too_high = broken(ck::run(f.site, high, record));
    CHECK(too_high.count("exit") == 1);
    CHECK(too_high.count("entrance") == 1);
    // and, dry at the low flow, it is dry at the median too and draws no fish
    CHECK(too_high.count("attraction") == 1);
    auto short_pass = p;
    short_pass.slots = 12;
    short_pass.entrance_floor = p.exit_floor - 11 * p.step();
    CHECK(broken(ck::run(f.site, short_pass, record)).count("head") == 1);
}

TEST_CASE("a pass too narrow to draw fish and too rough at high water") {
    auto f = bw::site::load(testing::example("mill-brook.ini"));
    auto record = bw::flows::load(f.site.flows_path);
    auto p = bw::pass::of(f);
    p.slot = 0.02;
    auto found = broken(ck::run(f.site, p, record));
    CHECK(found.count("attraction") == 1);
    auto rough = bw::pass::of(f);
    rough.pool_length = 0.6;
    rough.pool_width = 0.5;
    CHECK(broken(ck::run(f.site, rough, record)).count("power") == 1);
}

TEST_CASE("a flow record too short for the season") {
    auto f = bw::site::load(testing::example("mill-brook.ini"));
    auto p = bw::pass::of(f);
    std::vector<bw::flows::Day> days{{{2024, 7, 1}, 3}, {{2024, 7, 2}, 3}};
    auto found = broken(ck::run(f.site, p, bw::flows::Record(days)));
    CHECK(found.count("record") == 1);
    CHECK(found.count("season") == 1);
}
