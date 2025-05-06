#pragma once

#include <optional>
#include <string_view>
#include <vector>

namespace bw::topics {

/// A short note on an idea the program rests on.
struct Topic {
    std::string_view name;
    std::string_view title;
    std::string_view text;
};

/// Every topic, in the order a newcomer to fish passage might read them.
const std::vector<Topic>& all();

/// The topics whose title or note mentions a word, in any case.
std::vector<Topic> search(std::string_view word);

/// The topic of a name, if there is one.
std::optional<Topic> find(std::string_view name);

}  // namespace bw::topics
