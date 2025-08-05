#include "bafflewright/pass.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace ps = bw::pass;

namespace {

const char* site =
    "[site]\ncrest = 12.9\nweir_width = 18\ntail_datum = 10.1\ntail_a = 6.5\ntail_b = 1.6\n";

ps::Pass read(const std::string& section) {
    return ps::of(bw::site::parse(std::string(site) + section));
}

std::string message(const std::string& section) {
    try {
        read(section);
    } catch (const bw::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("a pass read from its section") {
    ps::Pass p = read(
        "[pass]\ntype = vertical-slot\nslots = 11\nslot = 30 cm\npool_length = 3\n"
        "pool_width = 2.4\nexit_floor = 12.5\nentrance_floor = 10.5\n");
    CHECK(p.type == ps::Type::vertical_slot);
    CHECK(p.slots == 11);
    CHECK(p.pools() == 10);
    CHECK_THAT(p.slot, WithinAbs(0.3, 1e-12));
    CHECK_THAT(p.step(), WithinAbs(0.2, 1e-12));
    CHECK_THAT(p.sill(0), WithinAbs(12.5, 1e-12));
    CHECK_THAT(p.sill(10), WithinAbs(10.5, 1e-12));
    CHECK_THAT(p.length(), WithinAbs(32, 1e-12));
    CHECK(p.coefficient == 0.75);
    CHECK(std::string(ps::type_name(p.type)) == "vertical-slot");
}

TEST_CASE("a pass section's mistakes are named with their lines") {
    std::string good =
        "slot = 0.3\npool_length = 3\npool_width = 2.4\nexit_floor = 12.5\nentrance_floor = 10.5\n";
    CHECK_THAT(
        message("[pass]\ntype = vertical-slit\nslots = 11\n" + good),
        ContainsSubstring("line 8: no pass of type vertical-slit; did you mean vertical-slot?"));
    CHECK_THAT(message("[pass]\nslots = 1\n" + good),
               ContainsSubstring("line 8: slots is a whole"));
    CHECK_THAT(message("[pass]\nslots = 4.5\n" + good), ContainsSubstring("slots is a whole"));
    CHECK_THAT(message("[pass]\nslots = 5\nslot = 3\npool_length = 3\npool_width = 2.4\n"
                       "exit_floor = 12.5\nentrance_floor = 10.5\n"),
               ContainsSubstring("narrower than its pool"));
    CHECK_THAT(message("[pass]\nslots = 5\nslot = 0.3\npool_length = 3\npool_width = 2.4\n"
                       "exit_floor = 10\nentrance_floor = 10.5\n"),
               ContainsSubstring("line 13: the entrance's floor is below the exit's"));
    CHECK_THAT(message("[pass]\nslots = 5\nslot = 0.3\npool_length = 0\npool_width = 2.4\n"
                       "exit_floor = 12\nentrance_floor = 10.5\n"),
               ContainsSubstring("pool_length is more than nothing"));
    CHECK_THAT(message("[pass]\nslots = 5\n" + good + "coefficient = 3\n"),
               ContainsSubstring("coefficient is from 0.2 to 1"));
    CHECK_THAT(message(""), ContainsSubstring("has no [pass] section"));
}

TEST_CASE("the example site's pass") {
    ps::Pass p = ps::of(bw::site::load(testing::example("mill-brook.ini")));
    CHECK(p.type == ps::Type::vertical_slot);
    CHECK(p.slots == 20);
    CHECK_THAT(p.slot, WithinAbs(0.3, 1e-12));
}

TEST_CASE("a pool and weir pass's pools lie deeper than its notches") {
    std::string weirs =
        "[pass]\ntype = pool-weir\nslots = 6\nslot = 0.4\npool_length = 2.5\n"
        "pool_width = 2\nexit_floor = 12.5\nentrance_floor = 11.75\n";
    ps::Pass p = read(weirs + "pool_depth = 1.2\n");
    CHECK(p.type == ps::Type::pool_weir);
    CHECK(p.coefficient == 0.62);
    CHECK_THAT(p.floor(1), WithinAbs(12.35 - 1.2, 1e-12));
    CHECK(read(weirs).pool_depth == 1.0);
    CHECK_THAT(message(weirs + "pool_depth = 0\n"), ContainsSubstring("line 15: pool_depth is"));
    std::string slots =
        "[pass]\nslots = 6\nslot = 0.3\npool_length = 2.5\npool_width = 2\n"
        "exit_floor = 12.5\nentrance_floor = 11.75\npool_depth = 1\n";
    CHECK_THAT(message(slots), ContainsSubstring("no pool_depth"));
}

TEST_CASE("a bypass read from its section") {
    ps::Pass p = read(
        "[pass]\ntype = bypass\nbed = 1.2\nslope = 1:80\nstones = 0.2\n"
        "exit_floor = 12.6\nentrance_floor = 10.6\n");
    CHECK(p.type == ps::Type::bypass);
    REQUIRE(p.channel.has_value());
    CHECK_THAT(p.channel->slope, WithinAbs(1.0 / 80, 1e-12));
    CHECK_THAT(p.length(), WithinAbs(160, 1e-9));
    CHECK(p.channel->sides == 1.5);
    CHECK(std::string(ps::type_name(p.type)) == "bypass");
    CHECK_THAT(message("[pass]\ntype = bypass\nbed = 1\nstones = 0.2\nroughness = 0.04\n"
                       "exit_floor = 12\nentrance_floor = 11\n"),
               ContainsSubstring("stones or roughness, not both"));
    CHECK_THAT(message("[pass]\ntype = bypass\nbed = 1\nslope = flat\n"
                       "exit_floor = 12\nentrance_floor = 11\n"),
               ContainsSubstring("line 10: slope: a slope is written"));
    CHECK_THAT(message("[pass]\ntype = bypass\nbed = 1\nslots = 4\n"),
               ContainsSubstring("has no key slots"));
}

TEST_CASE("a Denil pass read from its section") {
    ps::Pass p = read(
        "[pass]\ntype = denil\nslope = 1:6\nopening = 0.5\nflights = 2\n"
        "exit_floor = 12.6\nentrance_floor = 10.6\n");
    CHECK(p.type == ps::Type::denil);
    REQUIRE(p.baffles.has_value());
    CHECK(p.open());
    CHECK(p.flights == 2);
    CHECK_THAT(p.slope(), WithinAbs(1.0 / 6, 1e-12));
    CHECK_THAT(p.length(), WithinAbs(2.0 / std::sin(std::atan(1.0 / 6)), 1e-9));
    CHECK_THAT(p.climbs(), WithinAbs(2.0, 1e-12));
    CHECK(p.slots > 10);
    CHECK_THAT(message("[pass]\ntype = denil\nslope = 40%\nopening = 0.5\nexit_floor = 12\n"
                       "entrance_floor = 11\n"),
               ContainsSubstring("from 5 to 25 per cent"));
    CHECK_THAT(message("[pass]\ntype = denil\nopening = 0.5\nflights = 0\nexit_floor = 12\n"
                       "entrance_floor = 11\n"),
               ContainsSubstring("flights is a whole number"));
}

TEST_CASE("every kind of pass written as a section and read back") {
    for (const char* text :
         {"[pass]\ntype = vertical-slot\nslots = 11\nslot = 0.30\npool_length = 3.00\n"
          "pool_width = 2.40\nexit_floor = 12.500\nentrance_floor = 10.500\n",
          "[pass]\ntype = pool-weir\nslots = 6\nslot = 0.40\npool_length = 2.50\n"
          "pool_width = 2.00\npool_depth = 1.20\nexit_floor = 12.500\nentrance_floor = 11.750\n",
          "[pass]\ntype = bypass\nbed = 1.20\nsides = 1.50\nslope = 1:80\nroughness = 0.0360\n"
          "exit_floor = 12.600\nentrance_floor = 10.600\n",
          "[pass]\ntype = denil\nslope = 16.7%\nopening = 0.45\nflights = 2\n"
          "exit_floor = 84.225\nentrance_floor = 82.444\n"}) {
        INFO(text);
        ps::Pass p = read(text);
        CHECK(ps::section(p) == text);
    }
}

TEST_CASE("a pass with an attraction channel beside its entrance") {
    std::string text =
        "[pass]\ntype = vertical-slot\nslots = 11\nslot = 0.30\npool_length = 3.00\n"
        "pool_width = 2.40\nattraction = 0.150\nexit_floor = 12.500\nentrance_floor = 10.500\n";
    ps::Pass p = read(text);
    CHECK_THAT(p.attraction, WithinAbs(0.15, 1e-12));
    CHECK(ps::section(p) == text);
    CHECK(read("[pass]\ntype = bypass\nbed = 1\nattraction = 200 l/s\nexit_floor = 12\n"
               "entrance_floor = 11\n")
              .attraction == 0.2);
    CHECK_THAT(message("[pass]\nslots = 5\nslot = 0.3\npool_length = 3\npool_width = 2.4\n"
                       "exit_floor = 12\nentrance_floor = 11\nattraction = -1\n"),
               ContainsSubstring("attraction is a flow of nothing or more"));
}
