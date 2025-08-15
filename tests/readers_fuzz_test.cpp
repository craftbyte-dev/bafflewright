// Every reader is given random text built from the pieces its files are made of, and must either
// read it or refuse it with an InputError: never another exception, never a crash.
#include <functional>
#include <random>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "bafflewright/barrier.hpp"
#include "bafflewright/counts.hpp"
#include "bafflewright/csv.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/ini.hpp"
#include "bafflewright/network.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/rating.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/telemetry.hpp"
#include "bafflewright/temperature.hpp"

namespace {

std::mt19937 engine(9131);

// text of `n` pieces drawn from a pool
std::string scramble(const std::vector<std::string>& pool, int n) {
    std::string out;
    std::uniform_int_distribution<std::size_t> pick(0, pool.size() - 1);
    for (int i = 0; i < n; ++i) {
        out += pool[pick(engine)];
    }
    return out;
}

// reads a text, counting a clean refusal as a pass and anything else as a fault
bool survives(const std::function<void()>& read) {
    try {
        read();
    } catch (const bw::InputError&) {
    } catch (...) {
        return false;
    }
    return true;
}

}  // namespace

TEST_CASE("the table readers read or refuse random tables") {
    const std::vector<std::string> pool{
        "date",       "flow",        "flow l/s", "level",        "species", "up",     "down",
        "tag",        "antenna",     "time",     "reach",        "parent",  "length", "drop",
        "name",       "temperature", ",",        "\n",           "\"",      "#",      "-",
        "2024-05-01", "2024-13-40",  "12:30",    "salmon",       "0",       "-1",     "1e300",
        "nan",        "3.5",         "x",        "\xEF\xBB\xBF", "\r\n",    " ",      "upright",
        "1:10"};
    int read = 0;
    for (int i = 0; i < 3000; ++i) {
        std::string text = scramble(pool, 1 + i % 40);
        auto table = [&]() { return bw::csv::parse(text); };
        INFO(text);
        CHECK(survives([&]() { bw::flows::read(table()); }));
        CHECK(survives([&]() { bw::rating::read(table()); }));
        CHECK(survives([&]() { bw::counts::read(table()); }));
        CHECK(survives([&]() { bw::telemetry::read(table()); }));
        CHECK(survives([&]() { bw::network::read(table()); }));
        CHECK(survives([&]() { bw::barrier::read(table()); }));
        CHECK(survives([&]() { bw::temperature::read(table()); }));
        read += survives([&]() { table(); }) ? 1 : 0;
    }
    CHECK(read == 3000);
}

TEST_CASE("the site reader reads or refuses random site files") {
    const std::vector<std::string> pool{"[site]\n",
                                        "[pass]\n",
                                        "crest = 12.9\n",
                                        "weir_width = 18\n",
                                        "tail_datum = 10.1\n",
                                        "tail_a = 6.5\n",
                                        "tail_b = 1.6\n",
                                        "fish = salmon\n",
                                        "type = bypass\n",
                                        "type = denil\n",
                                        "type = pool-weir\n",
                                        "slots = 5\n",
                                        "slot = 0.3\n",
                                        "pool_length = 3\n",
                                        "pool_width = 2\n",
                                        "exit_floor = 12.5\n",
                                        "entrance_floor = 11\n",
                                        "bed = 1\n",
                                        "slope = 1:20\n",
                                        "opening = 0.5\n",
                                        "flights = 2\n",
                                        "attraction = 0.1\n",
                                        "pool_depth = 1\n",
                                        "= 3\n",
                                        "crest = \n",
                                        "slots = 0\n",
                                        "slope = 40%\n",
                                        "; note\n",
                                        "temperature = 99\n",
                                        "weir_width = -1\n",
                                        "x = y\n",
                                        "\n"};
    for (int i = 0; i < 3000; ++i) {
        std::string text = scramble(pool, 1 + i % 25);
        INFO(text);
        CHECK(survives([&]() {
            bw::site::File f = bw::site::parse(text);
            bw::pass::of(f);
        }));
    }
}
