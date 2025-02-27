#include "bafflewright/ini.hpp"

#include <catch2/catch_test_macros.hpp>

#include "bafflewright/error.hpp"

namespace {

std::string message(std::string_view text) {
    try {
        bw::ini::parse(text);
    } catch (const bw::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("sections and keys") {
    auto s = bw::ini::parse(
        "# the mill weir\n[Site]\nName = mill weir\ncrest = 12.4\n\n[pool P1]\nlength = 2.6 "
        "m\n");
    REQUIRE(s.size() == 2);
    CHECK(s[0].name() == "site");
    CHECK(s[0].written() == "Site");
    CHECK(s[1].written() == "pool P1");
    CHECK(s[0].get("name") == "mill weir");
    CHECK(s[0].line("crest") == 4);
    CHECK(s[0].line("missing") == 2);
    CHECK(s[0].keys() == std::vector<std::string>{"name", "crest"});
    CHECK(s[1].get("length") == "2.6 m");
    CHECK(s[1].get("depth", "0.5") == "0.5");
    CHECK(s[0].has("name"));
    CHECK_FALSE(s[0].has("depth"));
}

TEST_CASE("comments after a value, and a hash that belongs to it") {
    auto s = bw::ini::parse("[site]   # the order\nname = weir ; old name\npass = Pass #2\n");
    CHECK(s[0].get("name") == "weir");
    CHECK(s[0].get("pass") == "Pass #2");
    CHECK(bw::ini::uncomment("a #") == "a ");
}

TEST_CASE("a byte order mark and Windows line ends") {
    auto s = bw::ini::parse("\xEF\xBB\xBF[pool P1]\r\narea = 8\r\n");
    REQUIRE(s.size() == 1);
    CHECK(s[0].get("area") == "8");
}

TEST_CASE("only the keys a section takes") {
    auto s = bw::ini::parse("[pool P1]\narea = 8\ncolour = green\ndepht = 0.9\n");
    try {
        s[0].only({"area", "depth", "colour"});
        FAIL("no throw");
    } catch (const bw::InputError& e) {
        CHECK(std::string(e.what()) == "line 4: [pool p1] has no key depht; did you mean depth?");
    }
    try {
        s[0].only({"area", "feeds"});
        FAIL("no throw");
    } catch (const bw::InputError& e) {
        CHECK(std::string(e.what()) == "line 3: [pool p1] has no key colour; it takes area, feeds");
    }
}

TEST_CASE("mistakes say where they are") {
    CHECK(message("area = 8\n") == "line 1: a key before any [section]");
    CHECK(message("[pool\n") == "line 1: a section is written [name], not [pool");
    CHECK(message("[pool P1]\narea 8\n") == "line 2: a line is written key = value, not area 8");
    CHECK(message("[pool P1]\narea = 8\narea = 9\n") == "line 3: area is given twice in [pool p1]");
    CHECK(message("[pool P1]\n= 8\n") == "line 2: a line is written key = value, not = 8");
}
