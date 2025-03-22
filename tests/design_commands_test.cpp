#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::example;
using testing::Ran;
using testing::run;

TEST_CASE("vslot sizes a vertical slot pass for a site's fish") {
    Ran r = run({"vslot", example("mill-brook.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("site            Mill Brook mill weir\n"
                                 "fish run        Feb to Dec\n"));
    CHECK_THAT(r.out, ContainsSubstring(" m\n\nslots           "));
    CHECK_THAT(r.out, ContainsSubstring("slot            0.30 m wide, 0.50 m of water"));
    CHECK_THAT(r.out, ContainsSubstring("W/m3 at most for grayling"));
    Ran j = run({"vslot", example("mill-brook.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"kind\": \"vertical-slot\""));
    CHECK_THAT(j.out, ContainsSubstring("\"slot_m\": 0.3"));
}

TEST_CASE("vslot for other fish and as a pass section") {
    Ran roach = run({"vslot", example("mill-brook.ini"), "--fish", "salmon,roach"});
    CHECK_THAT(roach.out, ContainsSubstring("for roach"));
    Ran ini = run({"vslot", example("mill-brook.ini"), "--ini"});
    CHECK_THAT(ini.out, StartsWith("[pass]\ntype = vertical-slot\nslots = "));
    CHECK_THAT(ini.out, ContainsSubstring("\nslot = 0.30\n"));
    CHECK(run({"vslot", example("mill-brook.ini"), "--fish", "cod"}).code == bw::cli::usage);
    CHECK(run({"vslot", example("mill-brook.ini"), "--low", "95", "--high", "10"}).code ==
          bw::cli::usage);
    CHECK(run({"vslot"}).code == bw::cli::usage);
}
