#include "bafflewright/text.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::WithinAbs;
namespace tx = bw::text;

TEST_CASE("trimming and splitting") {
    CHECK(tx::trim("  pool 3 \t\r") == "pool 3");
    CHECK(tx::split("0.15, 12 ,2.4", ',') == std::vector<std::string>{"0.15", "12", "2.4"});
    CHECK(tx::split("a,,b", ',') == std::vector<std::string>{"a", "", "b"});
    CHECK(tx::split("  ", ',').empty());
    CHECK(tx::lower("Pool A2 North") == "pool a2 north");
}

TEST_CASE("plain numbers and what is not one") {
    CHECK_THAT(*tx::number(" 25.7 "), WithinAbs(25.7, 1e-15));
    CHECK_THAT(*tx::number("-0.25"), WithinAbs(-0.25, 1e-15));
    CHECK_THAT(*tx::number("1.5e-3"), WithinAbs(0.0015, 1e-15));
    CHECK_THAT(*tx::number("+3."), WithinAbs(3, 1e-15));
    CHECK_THAT(*tx::number(".5"), WithinAbs(0.5, 1e-15));
    for (const char* bad : {"", "nan", "inf", "Infinity", "0x1p3", "1e", "1e999", "1.2.3", "12B",
                            "--1", "1 2", "."}) {
        INFO(bad);
        CHECK_FALSE(tx::number(bad).has_value());
    }
}

TEST_CASE("fixed places without a negative zero") {
    CHECK(tx::fixed(1.2345, 2) == "1.23");
    CHECK(tx::fixed(-0.0001, 2) == "0.00");
    CHECK(tx::fixed(-1.5, 1) == "-1.5");
    CHECK(tx::fixed(1250, 0) == "1250");
}

TEST_CASE("a table lines up its columns") {
    tx::Table t({"pool", "drop m", "W/m3"});
    t.row({"P1", "0.15", "112"});
    t.row({"P2", "0.150", "-1"});
    t.row({"resting pool east", "0.08", ""});
    CHECK(t.str() ==
          "pool               drop m  W/m3\n"
          "P1                   0.15   112\n"
          "P2                  0.150    -1\n"
          "resting pool east    0.08\n");
    CHECK_THROWS_AS(t.row({"too", "few"}), bw::InputError);
}

TEST_CASE("the distance between words, and the one nearest a word mistyped") {
    CHECK(tx::edit_distance("kitten", "sitting") == 3);
    CHECK(tx::edit_distance("", "be") == 2);
    CHECK(tx::edit_distance("baffle", "baffle") == 0);
    std::vector<std::string> commands{"species", "culvert", "convert", "screen", "attraction"};
    CHECK(tx::nearest("speices", commands) == "species");
    CHECK(tx::nearest("culvret", commands) == "culvert");
    CHECK(tx::nearest("atraction", commands) == "attraction");
    CHECK(tx::nearest("Species", commands) == std::nullopt);
    CHECK(tx::nearest("weir", commands) == std::nullopt);
    // two equally near say nothing rather than guess
    CHECK(tx::nearest("ab", {"aa", "bb"}) == std::nullopt);
}

TEST_CASE("a table as comma separated values") {
    tx::Table t({"pool", "note"});
    t.row({"P1", "entrance, then turn"});
    t.row({"P2", "say \"rest\""});
    CHECK(t.csv() == "pool,note\nP1,\"entrance, then turn\"\nP2,\"say \"\"rest\"\"\"\n");
}
