#include "bafflewright/svg.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::EndsWith;
using Catch::Matchers::StartsWith;
namespace sv = bw::svg;

TEST_CASE("ticks at round numbers") {
    CHECK(sv::ticks(0, 50) == std::vector<double>{0, 10, 20, 30, 40, 50});
    CHECK(sv::ticks(3.5, 33) == std::vector<double>{5, 10, 15, 20, 25, 30});
    auto fine = sv::ticks(0, 1.2);
    REQUIRE(fine.size() == 7);
    CHECK_THAT(fine[3], Catch::Matchers::WithinAbs(0.6, 1e-12));
    CHECK(sv::ticks(5, 5) == std::vector<double>{5});
    CHECK(sv::ticks(-10, 10).front() == -10);
}

TEST_CASE("text made safe for SVG") {
    CHECK(sv::escape("a < b & \"c\" > d") == "a &lt; b &amp; &quot;c&quot; &gt; d");
}

TEST_CASE("a chart with lines, a level and a legend") {
    sv::Chart c;
    c.title = "slots & pools";
    c.x_label = "slot";
    c.y_label = "level m";
    c.series.push_back({"water", {3.5, 10, 25.7}, {1, 0.33, 0.09}, "#1f6f8b", false, false});
    c.series.push_back({"floor", {3.5, 10, 25.7}, {0, 0.67, 0.91}, "#b0413e", true, false});
    c.levels.push_back({0.5, "half gone"});
    std::string s = c.str();
    CHECK_THAT(s, StartsWith("<svg xmlns=\"http://www.w3.org/2000/svg\""));
    CHECK_THAT(s, EndsWith("</svg>\n"));
    CHECK_THAT(s, ContainsSubstring("slots &amp; pools"));
    CHECK_THAT(s, ContainsSubstring("half gone"));
    CHECK_THAT(s, ContainsSubstring("stroke-dasharray=\"6 4\""));
    CHECK_THAT(s, ContainsSubstring("<polyline"));
    CHECK(s.find("<rect x=") != std::string::npos);
}

TEST_CASE("bars side by side over named months") {
    sv::Chart c;
    c.x_names = {"Jan", "Feb", "Mar"};
    c.series.push_back({"evaporation", {1, 2, 3}, {60, 80, 120}, "#d9822b", false, true});
    c.series.push_back({"rain", {1, 2, 3}, {62, 48, 40}, "#1f6f8b", false, true});
    std::string s = c.str();
    CHECK_THAT(s, ContainsSubstring(">Feb</text>"));
    // three bars of each and a key for each series
    std::size_t bars = 0;
    for (std::size_t at = s.find("fill=\"#d9822b\""); at != std::string::npos;
         at = s.find("fill=\"#d9822b\"", at + 1)) {
        ++bars;
    }
    CHECK(bars == 4);
    // a chart of bars stands on nothing
    CHECK_THAT(s, ContainsSubstring(">0</text>"));
}

TEST_CASE("a chart with nothing to draw") {
    CHECK_THROWS_AS(sv::Chart{}.str(), bw::InputError);
    sv::Chart nan;
    nan.series.push_back({"none", {std::nan("")}, {1}});
    CHECK_THROWS_AS(nan.str(), bw::InputError);
}

TEST_CASE("a palette of colours that goes round") {
    CHECK(sv::colour(0) == "#1f6f8b");
    CHECK(sv::colour(10) == sv::colour(0));
    CHECK(sv::colour(1) != sv::colour(0));
}

TEST_CASE("boxes joined by arrows") {
    sv::Diagram d;
    d.title = "a train";
    d.boxes = {{"A", "estuary", 0, 0}, {"B", "tributary", 1, 0}, {"C", "tributary", 1, 1}};
    d.arrows = {{0, 1}, {0, 2}};
    std::string s = d.str();
    CHECK_THAT(s, StartsWith("<svg xmlns"));
    CHECK_THAT(s, ContainsSubstring(">tributary</text>"));
    CHECK_THAT(s, ContainsSubstring("marker-end=\"url(#head)\""));
    std::size_t lines = 0;
    for (std::size_t at = s.find("<line"); at != std::string::npos; at = s.find("<line", at + 1)) {
        ++lines;
    }
    CHECK(lines == 2);
    d.arrows.push_back({0, 7});
    CHECK_THROWS_AS(d.str(), bw::InputError);
    CHECK_THROWS_AS(sv::Diagram{}.str(), bw::InputError);
}
