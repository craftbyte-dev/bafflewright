#include "bafflewright/pass.hpp"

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
