#include "bafflewright/site.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace st = bw::site;

namespace {

const char* weir =
    "[site]\nname = the test weir\ncrest = 12.9\nweir_width = 18\ntail_datum = 10.1\n"
    "tail_a = 6.5\ntail_b = 1.6\nfish = salmon, chub\n";

std::string message(const std::string& text) {
    try {
        st::parse(text);
    } catch (const bw::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("a site read from its section") {
    st::File f = st::parse(weir, "here");
    const st::Site& s = f.site;
    CHECK(s.name == "the test weir");
    CHECK(s.weir.crest == 12.9);
    CHECK(s.weir.coefficient == 0.62);
    CHECK(s.fish.size() == 2);
    CHECK(s.temperature == 10);
    CHECK(s.flows.empty());
    CHECK(f.section("site") != nullptr);
    CHECK(f.section("pass") == nullptr);
}

TEST_CASE("the levels either side of the weir and the head it holds") {
    st::Site s = st::parse(weir).site;
    CHECK_THAT(s.headwater(5.414), WithinAbs(13.2, 0.001));
    CHECK_THAT(s.tailwater(6.5), WithinAbs(11.1, 1e-12));
    CHECK_THAT(s.head(6.5), WithinAbs(s.headwater(6.5) - 11.1, 1e-12));
    // a flood brings the water below over the water above, and the weir holds no head
    CHECK(s.head(400) == 0);
}

TEST_CASE("a site file's mistakes are named with their lines") {
    CHECK_THAT(message("[pass]\ntype = x\n"), ContainsSubstring("has a [site] section"));
    CHECK_THAT(message("[site]\ncrest = 12\n"),
               ContainsSubstring("line 1: [site] needs weir_width"));
    CHECK_THAT(message("[site]\ncrest = high\n"), ContainsSubstring("line 2: crest: length needs"));
    std::string bad = weir;
    CHECK_THAT(message(bad + "depth = 2\n"), ContainsSubstring("has no key depth"));
    CHECK_THAT(message(bad + "temperature = 40\n"), ContainsSubstring("line 9: temperature is"));
    std::string fish =
        "[site]\ncrest = 12.9\nweir_width = 18\ntail_datum = 10.1\ntail_a = 6.5\n"
        "tail_b = 1.6\nfish = salmon, cod\n";
    CHECK_THAT(message(fish), ContainsSubstring("line 7: fish: no fish cod"));
    std::string datum =
        "[site]\ncrest = 12.9\nweir_width = 18\ntail_datum = 13\ntail_a = 6.5\n"
        "tail_b = 1.6\n";
    CHECK_THAT(message(datum), ContainsSubstring("line 4: the river below stops flowing"));
    std::string rating = "[site]\ncrest = 12.9\nweir_width = 18\ntail_datum = 10\n";
    CHECK_THAT(message(rating), ContainsSubstring("needs tail_a and tail_b"));
}

TEST_CASE("the example site and its flows found beside it") {
    st::File f = st::load(testing::example("mill-brook.ini"));
    CHECK(f.site.name == "Mill Brook mill weir");
    CHECK_THAT(f.site.flows_path, ContainsSubstring("examples/mill-brook-flows.csv"));
    CHECK(f.path == testing::example("mill-brook.ini"));
    CHECK_THROWS_WITH(st::load("no-such-site.ini"),
                      ContainsSubstring("cannot read no-such-site.ini"));
}

TEST_CASE("the example's rating agrees with one fitted to its gaugings") {
    st::File f = st::load(testing::example("mill-brook.ini"));
    auto fit = bw::rating::fit(bw::rating::load(testing::example("mill-brook-gaugings.csv")));
    for (double q : {1.0, 3.0, 10.0, 25.0}) {
        INFO(q);
        // within a few centimetres at every flow the river runs at
        CHECK_THAT(f.site.tailwater(q), WithinAbs(fit.rating.level(q), 0.05));
    }  // and the rising water below never stands over the water above at the river's usual flows
    for (double q : {0.5, 2.0, 8.0}) {
        CHECK(f.site.tailwater(q) < f.site.headwater(q));
    }
}
