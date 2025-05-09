// The sample session in the README is run line by line: every "$ bafflewright" line is run and
// what it prints must be what the README shows under it, so the README cannot drift from the
// program.
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "run.hpp"

namespace {

struct Sample {
    std::vector<std::string> words;
    std::string shown;
};

std::vector<std::string> split_words(const std::string& line) {
    std::vector<std::string> out;
    std::istringstream in(line);
    std::string w;
    while (in >> w) {
        out.push_back(w);
    }
    return out;
}

std::vector<Sample> samples() {
    std::ifstream in(std::string(BAFFLEWRIGHT_EXAMPLES) + "/../README.md");
    std::vector<Sample> out;
    std::string line;
    bool fenced = false;
    Sample* current = nullptr;
    while (std::getline(in, line)) {
        if (line.rfind("```", 0) == 0) {
            fenced = !fenced;
            current = nullptr;
            continue;
        }
        if (!fenced) {
            continue;
        }
        if (line.rfind("$ bafflewright ", 0) == 0) {
            std::vector<std::string> words = split_words(line.substr(15));
            // example paths in the README are written from the repository's root
            for (std::string& w : words) {
                if (w.rfind("examples/", 0) == 0) {
                    w = testing::example(w.substr(9));
                }
            }
            out.push_back({words, ""});
            current = &out.back();
        } else if (current) {
            current->shown += line + "\n";
        }
    }
    // the blank line between samples belongs to neither
    for (Sample& s : out) {
        while (s.shown.size() >= 2 && s.shown.substr(s.shown.size() - 2) == "\n\n") {
            s.shown.pop_back();
        }
        if (s.shown == "\n") {
            s.shown.clear();
        }
    }
    return out;
}

}  // namespace

TEST_CASE("every sample in the README prints what the README shows") {
    std::vector<Sample> all = samples();
    REQUIRE(all.size() >= 3);
    for (const Sample& s : all) {
        INFO("bafflewright " << s.words.front());
        testing::Ran r = testing::run(s.words);
        CHECK((r.code == bw::cli::ok || r.code == bw::cli::findings));
        if (!s.shown.empty()) {
            CHECK(r.out == s.shown);
        }
    }
}
