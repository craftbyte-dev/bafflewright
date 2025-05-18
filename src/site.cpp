#include "bafflewright/site.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"

namespace bw::site {

double Site::head(double flow) const {
    double h = headwater(flow) - tailwater(flow);
    return h > 0 ? h : 0;
}

const ini::Section* File::section(std::string_view name) const {
    for (const ini::Section& s : sections) {
        if (s.name() == name) {
            return &s;
        }
    }
    return nullptr;
}

double quantity(const ini::Section& s, const std::string& key, units::Kind kind) {
    if (!s.has(key)) {
        throw InputError("[" + s.written() + "] needs " + key, s.line());
    }
    try {
        return units::parse(s.get(key), kind);
    } catch (const InputError& e) {
        throw InputError(key + ": " + e.detail(), s.line(key));
    }
}

double number(const ini::Section& s, const std::string& key, double fallback) {
    if (!s.has(key)) {
        return fallback;
    }
    auto v = text::number(s.get(key));
    if (!v) {
        throw InputError(key + " is a number, not " + s.get(key), s.line(key));
    }
    return *v;
}

File parse(std::string_view text, const std::string& folder) {
    File f;
    f.sections = ini::parse(text);
    const ini::Section* s = f.section("site");
    if (!s) {
        throw InputError("a site file has a [site] section");
    }
    s->only({"name", "flows", "crest", "weir_width", "weir_coefficient", "tail_datum", "tail_a",
             "tail_b", "fish", "temperature", "temperatures"});
    Site& site = f.site;
    site.name = s->get("name", "the weir");
    site.flows = s->get("flows");
    if (!site.flows.empty()) {
        std::filesystem::path p(site.flows);
        site.flows_path =
            (p.is_relative() && !folder.empty() ? std::filesystem::path(folder) / p : p)
                .generic_string();
    }
    if (s->has("temperatures")) {
        std::filesystem::path p(s->get("temperatures"));
        site.temperatures_path =
            (p.is_relative() && !folder.empty() ? std::filesystem::path(folder) / p : p)
                .generic_string();
    }
    double crest = quantity(*s, "crest", units::Kind::length);
    double width = quantity(*s, "weir_width", units::Kind::length);
    double c = number(*s, "weir_coefficient", 0.62);
    if (!(width > 0)) {
        throw InputError("weir_width is more than nothing", s->line("weir_width"));
    }
    if (!(c > 0.2 && c <= 1)) {
        throw InputError("weir_coefficient is from 0.2 to 1", s->line("weir_coefficient"));
    }
    site.weir = {crest, width, c};
    double datum = quantity(*s, "tail_datum", units::Kind::length);
    double a = number(*s, "tail_a", 0);
    double b = number(*s, "tail_b", 0);
    if (!(a > 0) || !(b > 0)) {
        throw InputError("the tailwater rating needs tail_a and tail_b, both more than nothing",
                         s->line());
    }
    if (!(datum < crest)) {
        throw InputError(
            "the river below stops flowing under the weir's crest, so tail_datum is "
            "below crest",
            s->line("tail_datum"));
    }
    site.tail = {datum, a, b};
    try {
        site.fish = species::list(s->get("fish", "salmon,brown-trout"));
    } catch (const InputError& e) {
        throw InputError("fish: " + e.detail(), s->line("fish"));
    }
    site.temperature = number(*s, "temperature", 10);
    if (!(site.temperature >= 0 && site.temperature <= 30)) {
        throw InputError("temperature is the water's, from 0 C to 30 C", s->line("temperature"));
    }
    return f;
}

File load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw InputError("cannot read " + path);
    }
    std::ostringstream text;
    text << in.rdbuf();
    try {
        File f = parse(text.str(), std::filesystem::path(path).parent_path().generic_string());
        f.path = path;
        return f;
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

}  // namespace bw::site
