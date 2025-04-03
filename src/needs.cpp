#include "bafflewright/needs.hpp"

#include <algorithm>
#include <functional>

#include "bafflewright/error.hpp"

namespace bw::needs {
namespace {

// a figure and the fish that sets it, kept as the most demanding fish is found
struct Governed {
    double value;
    std::string by;

    // takes the fish's figure when it asks more, by `more` comparing the two
    template <typename More>
    void offer(double v, const species::Species& s, More more) {
        if (by.empty() || more(v, value)) {
            value = v;
            by = std::string(s.key);
        }
    }
};

}  // namespace

Needs of(const std::vector<const species::Species*>& fish) {
    if (fish.empty()) {
        throw InputError("a pass is built for one fish or more");
    }
    Governed drop{0, ""};
    Governed power{0, ""};
    Governed slot{0, ""};
    Governed pool{0, ""};
    Governed depth{0, ""};
    for (const species::Species* s : fish) {
        drop.offer(s->drop, *s, std::less<>());
        power.offer(s->dissipation, *s, std::less<>());
        slot.offer(3 * s->width * s->length, *s, std::greater<>());
        pool.offer(s->length, *s, std::greater<>());
        depth.offer(2.5 * s->height * s->length, *s, std::greater<>());
    }
    Needs n;
    n.drop = drop.value;
    n.drop_by = drop.by;
    n.dissipation = power.value;
    n.dissipation_by = power.by;
    n.slot = std::max(slot.value, least_slot);
    n.slot_by = slot.value >= least_slot ? slot.by : "the least slot";
    n.pool_length = 3 * pool.value;
    n.pool_width = 2 * pool.value;
    n.pool_by = pool.by;
    n.depth = std::max(depth.value, least_depth);
    n.depth_by = depth.value >= least_depth ? depth.by : "the least depth";
    n.notch = std::max(0.8 * depth.value, least_notch);
    return n;
}

}  // namespace bw::needs
