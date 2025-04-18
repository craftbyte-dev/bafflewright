#include <algorithm>
#include <array>
#include <string>

#include "bafflewright/counts.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"
#include "commands.hpp"

namespace bw::cli {
namespace {

// a date as day and month, the year being the run's
std::string day(const date::Date& d) {
    constexpr std::array<const char*, 12> months{"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    return std::to_string(d.day) + " " + months[static_cast<std::size_t>(d.month - 1)];
}

}  // namespace

int counts_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto fish_word = args.option("fish");
    std::vector<std::string> words = args.finish(1, 1, "the counts");
    std::vector<const species::Species*> fish;
    if (fish_word) {
        try {
            fish = species::list(*fish_word);
        } catch (const InputError& e) {
            throw UsageError("--fish: " + e.detail());
        }
    }
    auto all = counts::runs(counts::load(words[0]));
    std::vector<counts::Run> runs;
    for (const counts::Run& r : all) {
        if (fish.empty() || std::find(fish.begin(), fish.end(), r.fish) != fish.end()) {
            runs.push_back(r);
        }
    }
    if (runs.empty()) {
        throw InputError("the counts hold no run of those fish");
    }
    text::Table t(
        {"fish", "year", "up", "down", "first", "5%", "half", "95%", "last", "peak", "days"});
    json::Value list = json::Value::array();
    for (const counts::Run& r : runs) {
        t.row({std::string(r.fish->key), std::to_string(r.year), std::to_string(r.up),
               std::to_string(r.down), day(r.first), day(r.early), day(r.middle), day(r.late),
               day(r.last), day(r.peak) + " (" + std::to_string(r.peak_count) + ")",
               std::to_string(r.spread())});
        json::Value v = json::Value::object();
        v.put("fish", std::string(r.fish->key))
            .put("year", r.year)
            .put("up", r.up)
            .put("down", r.down)
            .put("first", r.first.str())
            .put("five_percent", r.early.str())
            .put("half", r.middle.str())
            .put("ninety_five_percent", r.late.str())
            .put("last", r.last.str())
            .put("peak", r.peak.str())
            .put("peak_count", r.peak_count)
            .put("spread_days", static_cast<int>(r.spread()));
        list.add(v);
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    if (as_json) {
        json::Value v = document("counts");
        v.put("runs", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str();
    return ok;
}

}  // namespace bw::cli
