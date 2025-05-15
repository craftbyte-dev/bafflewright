#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "bafflewright/version.hpp"
#include "commands.hpp"

namespace bw::cli {

void facts(std::ostream& out, const std::vector<std::pair<std::string, std::string>>& rows) {
    std::size_t width = 0;
    for (const auto& r : rows) {
        width = std::max(width, r.first.size());
    }
    for (const auto& r : rows) {
        // a row with neither label nor value is a gap between two groups of facts
        if (r.first.empty() && r.second.empty()) {
            out << "\n";
            continue;
        }
        out << r.first << std::string(width - r.first.size() + 2, ' ') << r.second << "\n";
    }
}

json::Value document(const std::string& kind) {
    json::Value v = json::Value::object();
    v.put("generator", std::string("bafflewright ") + version).put("kind", kind);
    return v;
}

void save(const std::string& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw InputError("cannot write " + path);
    }
    out << text;
    if (!out) {
        throw InputError("cannot write all of " + path);
    }
}

double percent(Args& args, std::string_view name, double fallback) {
    auto v = args.number(name);
    if (!v) {
        return fallback;
    }
    if (!(*v >= 0 && *v < 100)) {
        throw UsageError("--" + std::string(name) + " is a percentage from 0 up to 100");
    }
    return *v / 100;
}

std::optional<std::vector<const species::Species*>> optional_fish(Args& args) {
    auto keys = args.option("fish");
    if (!keys) {
        return std::nullopt;
    }
    try {
        return species::list(*keys);
    } catch (const InputError& e) {
        throw UsageError("--fish: " + e.detail());
    }
}

std::vector<const species::Species*> fish_option(Args& args, std::string_view fallback) {
    auto fish = optional_fish(args);
    return fish ? *fish : species::list(fallback);
}

double slope_option(Args& args, double fallback) {
    auto word = args.option("slope");
    if (!word) {
        return fallback;
    }
    try {
        return hydraulics::parse_slope(*word);
    } catch (const InputError& e) {
        throw UsageError("--slope: " + e.detail());
    }
}

double temperature_option(Args& args) {
    double t = args.quantity("temperature", units::Kind::temperature).value_or(10);
    if (!(t >= 0 && t <= 30)) {
        throw UsageError("--temperature is the water's, from 0 C to 30 C");
    }
    return t;
}

}  // namespace bw::cli
