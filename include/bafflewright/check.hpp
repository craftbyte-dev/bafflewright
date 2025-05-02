#pragma once

#include <optional>
#include <string>
#include <vector>

#include "bafflewright/flows.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/site.hpp"

namespace bw::check {

/// A rule a site and its pass are checked against.
struct Rule {
    std::string_view name;
    std::string_view says;
};

/// Every rule, in the order they are checked.
std::span<const Rule> rules();

/// A rule a site breaks, and how.
struct Finding {
    std::string_view rule;
    std::string message;
};

/// Checks a site and its pass against every rule, with the flow record when there is one; the
/// rules that need flows are passed over without one.
std::vector<Finding> run(const site::Site& s, const pass::Pass& p,
                         const std::optional<flows::Record>& record);

}  // namespace bw::check
