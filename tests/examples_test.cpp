// Every file in the examples folder is read the way its kind is read, so an example that drifts
// from the program fails here before it misleads anyone.
#include <filesystem>
#include <set>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include "bafflewright/assess.hpp"
#include "bafflewright/barrier.hpp"
#include "bafflewright/check.hpp"
#include "bafflewright/counts.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/network.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/rating.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/telemetry.hpp"
#include "bafflewright/temperature.hpp"
#include "run.hpp"

namespace fs = std::filesystem;

namespace {

// the kind of an example table, by the last word of its name
std::string kind_of(const std::string& name) {
    auto dash = name.find_last_of('-');
    auto dot = name.find_last_of('.');
    return dash == std::string::npos ? "" : name.substr(dash + 1, dot - dash - 1);
}

}  // namespace

TEST_CASE("every example site file reads with its pass and its flows") {
    std::set<std::string> flows;
    int read = 0;
    for (const fs::directory_entry& e : fs::directory_iterator(BAFFLEWRIGHT_EXAMPLES)) {
        if (e.path().extension() != ".ini") {
            continue;
        }
        std::string name = e.path().filename().string();
        INFO(name);
        bw::site::File f = bw::site::load(e.path().string());
        bw::pass::Pass p = bw::pass::of(f);
        REQUIRE_FALSE(f.site.flows_path.empty());
        // compare file names, as MSVC joins a folder and a file with a backslash
        flows.insert(fs::path(f.site.flows_path).filename().string());
        bw::flows::Record r = bw::flows::load(f.site.flows_path);
        CHECK(bw::check::run(f.site, p, r).empty());
        ++read;
    }
    CHECK(read == 4);
    CHECK(flows == std::set<std::string>{"mill-brook-flows.csv", "ford-weir-flows.csv",
                                         "lowmoor-flows.csv", "garth-beck-flows.csv"});
}

TEST_CASE("every example table reads as its kind") {
    std::set<std::string> kinds;
    for (const fs::directory_entry& e : fs::directory_iterator(BAFFLEWRIGHT_EXAMPLES)) {
        if (e.path().extension() != ".csv") {
            continue;
        }
        std::string name = e.path().filename().string();
        std::string path = e.path().string();
        std::string kind = kind_of(name);
        INFO(name);
        kinds.insert(kind);
        if (kind == "flows") {
            CHECK(bw::flows::load(path).size() >= 365);
        } else if (kind == "gaugings") {
            CHECK(bw::rating::fit(bw::rating::load(path)).scatter < 0.1);
        } else if (kind == "river") {
            CHECK(bw::network::load(path).reaches().size() >= 2);
        } else if (kind == "counts") {
            CHECK_FALSE(bw::counts::runs(bw::counts::load(path)).empty());
        } else if (kind == "temperatures") {
            CHECK(bw::temperature::load(path).size() >= 365);
        } else if (kind == "survey") {
            CHECK_FALSE(bw::barrier::load(path).empty());
        } else if (kind == "tags") {
            CHECK_FALSE(bw::telemetry::load(path).empty());
        } else {
            FAIL("an example table of no kind the program reads: " << name);
        }
    }
    CHECK(kinds == std::set<std::string>{"counts", "flows", "gaugings", "river", "survey", "tags",
                                         "temperatures"});
}

TEST_CASE("every example site runs through the commands that take one") {
    for (const fs::directory_entry& e : fs::directory_iterator(BAFFLEWRIGHT_EXAMPLES)) {
        if (e.path().extension() != ".ini") {
            continue;
        }
        std::string path = e.path().string();
        INFO(path);
        CHECK(testing::run({"site", path}).code == bw::cli::ok);
        CHECK(testing::run({"check", path}).code == bw::cli::ok);
        for (const char* command : {"profile", "assess", "attraction"}) {
            int code = testing::run({command, path, "--json"}).code;
            CHECK((code == bw::cli::ok || code == bw::cli::findings));
        }
        CHECK(testing::run({"cost", path, "--json"}).code == bw::cli::ok);
        CHECK(testing::run({"report", path}).code == bw::cli::ok);
    }
}

TEST_CASE("every example site's report has every section") {
    for (const fs::directory_entry& e : fs::directory_iterator(BAFFLEWRIGHT_EXAMPLES)) {
        if (e.path().extension() != ".ini") {
            continue;
        }
        std::string report = testing::run({"report", e.path().string()}).out;
        INFO(e.path().filename().string());
        for (const char* section :
             {"## The fish", "## The river", "## The water through the pass", "## The season",
              "## The year", "## Checks", "## Other kinds of pass", "## Cost"}) {
            CHECK(report.find(section) != std::string::npos);
        }
        // the sections come in the order a reader takes them
        CHECK(report.find("## The fish") < report.find("## The river"));
        CHECK(report.find("## Checks") < report.find("## Cost"));
    }
}

TEST_CASE("every example site's pass keeps every rule and lets every fish up on some days") {
    for (const fs::directory_entry& e : fs::directory_iterator(BAFFLEWRIGHT_EXAMPLES)) {
        if (e.path().extension() != ".ini") {
            continue;
        }
        bw::site::File f = bw::site::load(e.path().string());
        bw::pass::Pass p = bw::pass::of(f);
        bw::flows::Record r = bw::flows::load(f.site.flows_path);
        INFO(e.path().filename().string());
        CHECK(bw::check::run(f.site, p, r).empty());
        for (const auto& s : bw::assess::season(f.site, p, r)) {
            // a cold spring holds back the weakest swimmers on some sites, but no fish is shut
            // out of an example's pass, and the trout and salmon get up it most days
            INFO(s.fish->key);
            CHECK(s.share_working() > 0);
            CHECK(s.found <= s.works);
            if (s.fish->group == bw::species::Group::salmonid) {
                CHECK(s.share_working() > 0.5);
            }
        }
    }
}
