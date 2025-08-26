#include "args.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using bw::cli::Args;
using bw::cli::UsageError;
using bw::units::Kind;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;

TEST_CASE("options taken in either spelling, and the words left") {
    Args a({"site.ini", "--flow", "4", "--drop=15cm", "--json", "extra"});
    CHECK(a.option("flow") == "4");
    CHECK_THAT(*a.quantity("drop", Kind::length), WithinAbs(0.15, 1e-12));
    CHECK(a.flag("json"));
    CHECK_FALSE(a.flag("csv"));
    CHECK_FALSE(a.option("width").has_value());
    CHECK(a.finish(1, 2) == std::vector<std::string>{"site.ini", "extra"});
}

TEST_CASE("numbers, whole numbers and required quantities") {
    Args a({"--steps", "8", "--month", "13", "--head", "0", "--share", "x"});
    CHECK(a.whole("steps", 2, 40) == 8);
    CHECK_THROWS_WITH(a.whole("month", 1, 12), ContainsSubstring("a whole number from 1 to 12"));
    CHECK_THROWS_WITH(a.required("head", Kind::length), ContainsSubstring("more than nothing"));
    CHECK_THROWS_WITH(a.number("share"), ContainsSubstring("--share takes a number, not x"));
    Args none({});
    CHECK_THROWS_WITH(none.required("width", Kind::length), ContainsSubstring("give --width"));
    CHECK_THROWS_AS(Args({"--flow"}).option("flow"), UsageError);
    CHECK_THROWS_AS(Args({"--flow="}).option("flow"), UsageError);
    CHECK_THROWS_WITH(Args({"--flow", "3 kg"}).quantity("flow", Kind::flow),
                      ContainsSubstring("--flow: kg is not a unit of flow"));
}

TEST_CASE("finish refuses options nobody asked for, and too few or many words") {
    Args a({"--widht", "3"});
    a.option("width");
    CHECK_THROWS_WITH(a.finish(0, 1),
                      ContainsSubstring("no option --widht; did you mean --width?"));
    CHECK_THROWS_WITH(Args({}).finish(1, 1, "the fish"), ContainsSubstring("give the fish"));
    CHECK_THROWS_WITH(Args({"a", "b"}).finish(0, 1), ContainsSubstring("too many words: b"));
    // a negative number is a value and a lone dash is standard input
    CHECK(Args({"-3", "-"}).finish(2, 2).size() == 2);
}
