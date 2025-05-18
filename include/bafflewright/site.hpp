#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "bafflewright/ini.hpp"
#include "bafflewright/rating.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/units.hpp"

namespace bw::site {

/// A weir and the river at it, as a site file's [site] section gives them: the weir's crest and
/// width, the rating of the water below it, the fish the river has, the record of its flows.
struct Site {
    std::string name;
    /// The flow record's path, as the file gives it and as found from the file's folder.
    std::string flows;
    std::string flows_path;
    /// The daily water temperature record's path, found the same way; empty when none is named.
    std::string temperatures_path;
    rating::Weir weir;
    rating::Power tail;
    std::vector<const species::Species*> fish;
    /// The water's temperature the fish are judged at, C.
    double temperature;

    /// The level above the weir and below it at a river flow, m.
    double headwater(double flow) const { return weir.level(flow); }
    double tailwater(double flow) const { return tail.level(flow); }

    /// The head the weir holds at a flow, m; nothing once the water below rises over the water
    /// above, as in a flood that drowns the weir.
    double head(double flow) const;
};

/// A site file read: the site, and the other sections for the readers of a pass to take.
struct File {
    Site site;
    std::vector<ini::Section> sections;
    std::string path;

    /// The section of a name, if the file has one.
    const ini::Section* section(std::string_view name) const;
};

/// Reads a site file's text; `folder` is where the paths it gives are found from.
File parse(std::string_view text, const std::string& folder = "");

/// Reads a site file.
File load(const std::string& path);

/// A key's value read as a quantity of a kind, an InputError naming its line when it is not or
/// when the key is not given.
double quantity(const ini::Section& s, const std::string& key, units::Kind kind);

/// A key's value read as a plain number, the fallback when it is not given.
double number(const ini::Section& s, const std::string& key, double fallback);

}  // namespace bw::site
