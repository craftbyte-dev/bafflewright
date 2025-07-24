// Every command that takes --json is run with it, and what it prints is read back by a small JSON
// reader of the tests' own, so a document that would not parse, or that forgets to say what wrote
// it, fails here.
#include <cctype>
#include <set>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "run.hpp"

namespace {

// A strict reader: one value, then nothing but white space. It checks the shape and gives the
// top level object's keys.
class Reader {
  public:
    explicit Reader(const std::string& text) : s_(text) {}

    bool document(std::vector<std::string>& keys) {
        skip();
        if (peek() != '{') {
            return false;
        }
        if (!object(&keys)) {
            return false;
        }
        skip();
        return i_ == s_.size();
    }

  private:
    char peek() const { return i_ < s_.size() ? s_[i_] : '\0'; }

    void skip() {
        while (i_ < s_.size() && std::isspace(static_cast<unsigned char>(s_[i_]))) {
            ++i_;
        }
    }

    bool literal(const char* word) {
        std::string w(word);
        if (s_.compare(i_, w.size(), w) != 0) {
            return false;
        }
        i_ += w.size();
        return true;
    }

    bool string(std::string* out) {
        if (peek() != '"') {
            return false;
        }
        ++i_;
        std::string text;
        while (i_ < s_.size() && s_[i_] != '"') {
            if (static_cast<unsigned char>(s_[i_]) < 0x20) {
                return false;
            }
            if (s_[i_] == '\\') {
                ++i_;
                if (i_ >= s_.size()) {
                    return false;
                }
                char e = s_[i_];
                if (e == 'u') {
                    if (i_ + 4 >= s_.size()) {
                        return false;
                    }
                    i_ += 4;
                } else if (std::string("\"\\/bfnrt").find(e) == std::string::npos) {
                    return false;
                }
            }
            text += s_[i_];
            ++i_;
        }
        if (peek() != '"') {
            return false;
        }
        ++i_;
        if (out) {
            *out = text;
        }
        return true;
    }

    bool number() {
        std::size_t start = i_;
        if (peek() == '-') {
            ++i_;
        }
        while (std::isdigit(static_cast<unsigned char>(peek())) || peek() == '.' || peek() == 'e' ||
               peek() == 'E' || peek() == '+' || peek() == '-') {
            ++i_;
        }
        return i_ > start;
    }

    bool value() {
        skip();
        char c = peek();
        if (c == '{') {
            return object(nullptr);
        }
        if (c == '[') {
            ++i_;
            skip();
            if (peek() == ']') {
                ++i_;
                return true;
            }
            while (true) {
                if (!value()) {
                    return false;
                }
                skip();
                if (peek() == ',') {
                    ++i_;
                    continue;
                }
                if (peek() == ']') {
                    ++i_;
                    return true;
                }
                return false;
            }
        }
        if (c == '"') {
            return string(nullptr);
        }
        if (c == 't') {
            return literal("true");
        }
        if (c == 'f') {
            return literal("false");
        }
        if (c == 'n') {
            return literal("null");
        }
        return number();
    }

    bool object(std::vector<std::string>* keys) {
        ++i_;
        skip();
        if (peek() == '}') {
            ++i_;
            return true;
        }
        while (true) {
            skip();
            std::string key;
            if (!string(&key)) {
                return false;
            }
            if (keys) {
                keys->push_back(key);
            }
            skip();
            if (peek() != ':') {
                return false;
            }
            ++i_;
            if (!value()) {
                return false;
            }
            skip();
            if (peek() == ',') {
                ++i_;
                continue;
            }
            if (peek() == '}') {
                ++i_;
                return true;
            }
            return false;
        }
    }

    const std::string& s_;
    std::size_t i_ = 0;
};

}  // namespace

TEST_CASE("the reader takes good JSON and refuses bad") {
    std::vector<std::string> keys;
    CHECK(Reader("{\"a\": [1, 2.5, -3e2, true, null], \"b\": {\"c\": \"d\\n\"}}\n").document(keys));
    CHECK(keys == std::vector<std::string>{"a", "b"});
    for (const char* bad : {"[1]", "{\"a\": 1,}", "{\"a\" 1}", "{\"a\": 1} x", "{\"a\": tru}",
                            "{\"a\": \"line\nbreak\"}"}) {
        INFO(bad);
        std::vector<std::string> k;
        CHECK_FALSE(Reader(bad).document(k));
    }
}

TEST_CASE("every command's document parses and says what wrote it") {
    using testing::example;
    std::string site = example("mill-brook.ini");
    std::string ford = example("ford-weir.ini");
    std::string river = example("mill-brook-river.csv");
    std::vector<std::vector<std::string>> runs{
        {"convert", "35cfs"},
        {"species"},
        {"species", "salmon"},
        {"swim", "grayling"},
        {"reach", "salmon", "--water", "4"},
        {"reach", "chub", "--distance", "10"},
        {"leap", "salmon", "--fall", "0.8"},
        {"needs"},
        {"weir", "--width", "18", "--head", "0.3"},
        {"slot", "--width", "0.3", "--depth", "1", "--drop", "0.15"},
        {"opening", "--area", "0.09", "--drop", "0.2"},
        {"pool", "--length", "3", "--width", "2.4", "--depth", "1", "--flow", "0.3", "--drop",
         "0.15"},
        {"screen", "--flow", "2", "--depth", "1.6", "--bars", "8mm"},
        {"site", site},
        {"flows", example("mill-brook-flows.csv")},
        {"rating", example("mill-brook-gaugings.csv")},
        {"spates", example("mill-brook-flows.csv")},
        {"lowflow", example("mill-brook-flows.csv")},
        {"water", example("mill-brook-temperatures.csv")},
        {"vslot", site},
        {"weirs", ford},
        {"denil", "--head", "3"},
        {"eel", "--head", "2"},
        {"lock", "--head", "6"},
        {"bypass", "--head", "2.4", "--flow", "1.1", "--bed", "1"},
        {"profile", site},
        {"profile", ford},
        {"assess", site},
        {"months", site},
        {"attraction", site},
        {"cost", site},
        {"barrier", "--drop", "0.6", "--pool", "1"},
        {"culvert", "--length", "12", "--span", "1.5", "--flow", "2.5"},
        {"network", river},
        {"priority", river, "--budget", "100000"},
        {"counts", example("mill-brook-counts.csv")},
        {"counts", example("mill-brook-counts.csv"), "--flows", example("mill-brook-flows.csv")},
        {"tags", example("mill-brook-tags.csv")},
        {"tags", example("mill-brook-tags.csv"), "--survival"},
        {"check", site},
        {"check", "--rules"},
        {"compare", site, ford},
        {"choose", example("garth-beck.ini")},
        {"sensitivity", example("lowmoor.ini")},
        {"explain"},
        {"units"},
    };
    // every command whose usage offers --json is run here, so a new one cannot be forgotten
    std::set<std::string> covered;
    for (const auto& words : runs) {
        covered.insert(words.front());
    }
    for (const std::string& name : bw::cli::all_commands()) {
        testing::Ran help = testing::run({"help", name});
        std::string usage = help.out.substr(0, help.out.find('\n'));
        INFO(name << ": " << usage);
        CHECK((usage.find("--json") == std::string::npos || covered.count(name) == 1));
    }
    for (std::vector<std::string> words : runs) {
        words.push_back("--json");
        INFO(words.front());
        testing::Ran r = testing::run(words);
        CHECK((r.code == bw::cli::ok || r.code == bw::cli::findings));
        std::vector<std::string> keys;
        CHECK(Reader(r.out).document(keys));
        REQUIRE(keys.size() >= 2);
        CHECK(keys[0] == "generator");
        CHECK(keys[1] == "kind");
    }
}
