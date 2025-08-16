// A site file that cannot be read is named with its line by every command that reads one, and
// the program exits 1 rather than faulting.
#include <cstdio>
#include <fstream>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using testing::Ran;
using testing::run;

namespace {

const char* weir =
    "[site]\ncrest = 12.9\nweir_width = 18\ntail_datum = 10.1\ntail_a = 6.5\ntail_b = 1.6\n";

// runs a command on a site file of the given text, in a file of its own: ctest runs the test
// cases side by side, and two writing one file would read each other's
Ran with_site(const std::string& command, const std::string& text) {
    static int made = 0;
    std::string path = "site-errors-" + command + "-" + std::to_string(++made) + ".ini";
    {
        std::ofstream out(path);
        out << text;
    }
    Ran r = run({command, path});
    std::remove(path.c_str());
    return r;
}

}  // namespace

TEST_CASE("every command that reads a site names the line of its mistake") {
    std::string bad_pass = std::string(weir) + "\n[pass]\ntype = vertical-slot\nslots = one\n";
    for (const char* command : {"site", "profile", "check", "cost", "report", "months"}) {
        INFO(command);
        Ran r = with_site(command, "[site]\ncrest = high\n");
        CHECK(r.code == bw::cli::failed);
        CHECK_THAT(r.err, ContainsSubstring(".ini, line 2: crest:"));
    }
    for (const char* command : {"profile", "check", "cost"}) {
        INFO(command);
        Ran r = with_site(command, bad_pass);
        CHECK(r.code == bw::cli::failed);
        CHECK_THAT(r.err, ContainsSubstring("line 10: slots is a number, not one"));
    }
}

TEST_CASE("a site without a pass is told how to size one") {
    Ran r = with_site("check", weir);
    CHECK(r.code == bw::cli::failed);
    CHECK_THAT(r.err, ContainsSubstring("has no [pass] section; bafflewright vslot SITE --ini"));
    CHECK(with_site("site", weir).code == bw::cli::ok);
}
