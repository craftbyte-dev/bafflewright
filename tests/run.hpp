#pragma once

#include <sstream>
#include <string>
#include <vector>

#include "bafflewright/cli.hpp"

namespace testing {

/// What a run of the program gave: its exit code and what it wrote to each stream.
struct Ran {
    int code;
    std::string out;
    std::string err;
};

/// Runs the program on its words, with `input` as standard input.
inline Ran run(std::vector<std::string> words, const std::string& input = "") {
    std::istringstream in(input);
    std::ostringstream out;
    std::ostringstream err;
    int code = bw::cli::run(words, in, out, err);
    return {code, out.str(), err.str()};
}

/// The path of a file in the examples folder.
inline std::string example(const std::string& name) {
    return std::string(BAFFLEWRIGHT_EXAMPLES) + "/" + name;
}

}  // namespace testing
