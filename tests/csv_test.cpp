#include "bafflewright/csv.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace cv = bw::csv;

namespace {

std::string message(std::string_view text) {
    try {
        cv::parse(text);
    } catch (const bw::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("a table with a heading, comments and quotes") {
    cv::Table t = cv::parse(
        "\xEF\xBB\xBF# gaugings below the mill weir\r\nStation, Flow m3/s\r\n\r\nG1, 2.65\r\n"
        "\"G2, tail\", 2.7\r\n\"say \"\"low\"\"\",0.8\r\n");
    CHECK(t.heading() == std::vector<std::string>{"station", "flow m3/s"});
    REQUIRE(t.size() == 3);
    CHECK(t.text(0, 0) == "G1");
    CHECK(t.text(1, 0) == "G2, tail");
    CHECK(t.text(2, 0) == "say \"low\"");
    CHECK_THAT(t.number(1, t.column("Flow m3/s")), WithinAbs(2.7, 1e-12));
    CHECK(t.line(0) == 4);
    CHECK(t.has("station"));
    CHECK_FALSE(t.has("depth"));
}

TEST_CASE("what a table cannot hold") {
    CHECK_THAT(message(""), ContainsSubstring("needs a heading row"));
    CHECK_THAT(message("# only a note\n"), ContainsSubstring("needs a heading row"));
    CHECK_THAT(message("a,b\n1,2,3\n"), ContainsSubstring("line 2: a row has 3 fields"));
    CHECK_THAT(message("a,b\n\"1,2\n"), ContainsSubstring("line 2: a quote is opened"));
    cv::Table t = cv::parse("pool,depth\nP1,deep\nP2,\n");
    CHECK_THROWS_WITH(t.number(0, 1), ContainsSubstring("line 2: depth is a number, not deep"));
    CHECK_THROWS_WITH(t.number(1, 1), ContainsSubstring("not nothing"));
    CHECK_THROWS_WITH(t.column("area"),
                      ContainsSubstring("no column area; the columns are pool, depth"));

    CHECK_THROWS_WITH(t.column("dpeth"),
                      ContainsSubstring("no column dpeth; the table has depth, which may be"));
}

TEST_CASE("a file that is not there is named") {
    CHECK_THROWS_WITH(cv::load("no-such-table.csv"),
                      ContainsSubstring("cannot read no-such-table.csv"));
}
