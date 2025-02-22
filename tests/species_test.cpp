#include "bafflewright/species.hpp"

#include <set>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::ContainsSubstring;
namespace sp = bw::species;

TEST_CASE("every fish has a key of its own and figures a pass can be built on") {
    std::set<std::string_view> keys;
    for (const sp::Species& s : sp::all()) {
        INFO(s.key);
        CHECK(keys.insert(s.key).second);
        CHECK(s.length > 0.05);
        CHECK(s.length < 1.5);
        CHECK(s.height > 0);
        CHECK(s.height < 0.5);
        CHECK(s.drop > 0);
        CHECK(s.drop <= 0.20);
        CHECK(s.dissipation >= 100);
        CHECK(s.endurance_b < 0);
        CHECK(s.months != 0);
        CHECK(s.months <= 0xFFFu);
        // only the fish that swim with their tails leap
        if (s.leaps) {
            CHECK(s.mode == sp::Mode::subcarangiform);
        }
    }
    CHECK(sp::all().size() == 17);
}

TEST_CASE("a fish found by its key, and a near miss named") {
    CHECK(sp::find("salmon").name == "Atlantic salmon");
    CHECK(sp::find(" Barbel ").latin == "Barbus barbus");
    CHECK_THROWS_WITH(sp::find("samlon"), ContainsSubstring("did you mean salmon?"));
    CHECK_THROWS_WITH(sp::find("sturgeon"), ContainsSubstring("see bafflewright species"));
}

TEST_CASE("a list of fish, each once") {
    auto fish = sp::list("salmon, eel,barbel");
    REQUIRE(fish.size() == 3);
    CHECK(fish[1]->key == "eel");
    CHECK_THROWS_WITH(sp::list("eel,salmon,eel"), ContainsSubstring("eel is named twice"));
    CHECK_THROWS_WITH(sp::list(" "), ContainsSubstring("at least one fish"));
}

TEST_CASE("the months a fish runs in") {
    const sp::Species& lamprey = sp::find("river-lamprey");
    CHECK(sp::migrates(lamprey, 1));
    CHECK(sp::migrates(lamprey, 11));
    CHECK_FALSE(sp::migrates(lamprey, 6));
    CHECK_THROWS_AS(sp::migrates(lamprey, 13), bw::InputError);
    // a run over the new year reads as one run
    CHECK(sp::months(lamprey.months) == "Oct to Mar");
    CHECK(sp::months(sp::find("barbel").months) == "Apr to Jun");
    CHECK(sp::months(0xFFFu) == "all year");
    CHECK(sp::months(0) == "no month");
    CHECK(sp::months((1u << 0) | (1u << 2) | (1u << 3)) == "Jan, Mar to Apr");
    CHECK(sp::months(1u << 11) == "Dec");
    CHECK(sp::months_of(sp::list("barbel,dace")) ==
          sp::find("barbel").months + (sp::find("dace").months & ~sp::find("barbel").months));
}

TEST_CASE("groups and modes have names") {
    CHECK(std::string(sp::group_name(sp::Group::limnophilic)) == "limnophilic");
    CHECK(std::string(sp::mode_name(sp::find("eel").mode)) == "anguilliform");
    CHECK(std::string(sp::mode_name(sp::find("chub").mode)) == "subcarangiform");
}
