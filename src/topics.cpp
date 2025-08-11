#include "bafflewright/topics.hpp"

#include <string>

#include "bafflewright/text.hpp"

namespace bw::topics {

const std::vector<Topic>& all() {
    static const std::vector<Topic> topics{
        {"burst", "How fast a fish swims",
         "A fish's fastest swimming is set by how quickly its swimming muscle contracts: each tail "
         "beat\n"
         "takes two contractions and moves it about seven tenths of its length, so its burst is "
         "0.7 L over\n"
         "twice the contraction time. The time grows with the fish's length, as L to the 0.26, and "
         "doubles\n"
         "for every ten degrees the water is colder than 15 C. A long fish is fast, a cold one "
         "slow; eels\n"
         "and lampreys, swimming with their whole bodies, move three tenths of a length a beat."},
        {"endurance", "How long a fish holds a speed",
         "Below its cruising speed a fish swims as long as it likes. Above it, it tires: the time "
         "it\n"
         "holds a speed falls away as exp(a + b U / L), U / L its speed in lengths a second. The "
         "program\n"
         "fits a and b for each guild through two points, the speed it holds for 200 minutes and "
         "the\n"
         "speed it holds for ten seconds."},
        {"reach", "How far a fish gets up fast water",
         "Against water running at V a fish swimming at U gets (U - V) T(U) metres before it "
         "tires. A\n"
         "faster fish gets on quicker but tires sooner, so there is a best speed between, where "
         "the\n"
         "distance is greatest: V less L over b, no faster than its burst. That farthest distance "
         "is what\n"
         "a culvert, a Denil flight or the face of a weir must not be longer than."},
        {"step", "The step between pools",
         "A pass breaks a weir's head into steps. Each step makes a jet of sqrt(2 g dh) the fish "
         "must\n"
         "swim through, so the step is set by the weakest swimmer the pass is for: 0.20 m for "
         "salmon and\n"
         "trout, 0.13 m for the barbel's fish, 0.10 m for the still water fish and shads, 0.05 m "
         "for eels\n"
         "and the small fish of the bed."},
        {"dissipation", "The power a pool takes in",
         "The water falling a step into a pool spends rho g Q dh watts in it. Spread over the "
         "pool's\n"
         "volume it is the power density, and a fish in a pool taking in too much cannot rest or "
         "find the\n"
         "way on. Passes are held to 200 W/m3 for salmon and trout, 150 for the barbel's fish and "
         "100 for\n"
         "the still water fish."},
        {"vertical-slot", "Vertical slot passes",
         "A vertical slot pass is a channel of pools whose cross walls are cut by a slot from "
         "floor to\n"
         "top. The floor steps down a step at each wall, so every slot passes the same flow at the "
         "same\n"
         "drop and fish of every size pass at every depth. The flow through a slot is Cd s h "
         "sqrt(2 g dh),\n"
         "with Cd near 0.75. The pools are about ten slots long and eight wide."},
        {"pool-weir", "Pool and weir passes",
         "A pool and weir pass is a stair of pools held up by cross walls, each with a notch. When "
         "the\n"
         "head over a notch is greater than the step the water streams through it and fish swim; "
         "when it\n"
         "is less it plunges and fish must leap or burst. A rising tailwater drowns the lower "
         "weirs and\n"
         "the levels are worked up from below, each weir passing the flow at the head Villemonte "
         "allows."},
        {"denil", "Denil passes",
         "A Denil pass is a steep channel lined with closely set baffles that turn the water back "
         "on\n"
         "itself and slow it. Larinier's fit gives its flow as 1.35 sqrt(g S b^5) (h / b)^1.584. "
         "Fish swim\n"
         "a Denil flight without rest, so a flight is no longer than the weakest fish's reach "
         "against its\n"
         "water, and resting pools break a long one."},
        {"bypass", "Nature-like bypasses",
         "A nature-like bypass is a stony channel round a weir at a gentle slope, a stream in all "
         "but\n"
         "name. Its water runs at the depth Manning's friction holds it to, its roughness from the "
         "stones\n"
         "by Strickler, and it spends rho g S V watts on each cubic metre. Fish rest behind the "
         "stones and\n"
         "swim from one to the next."},
        {"attraction", "How fish find a pass",
         "Fish find a pass by the water coming out of it. A pass that takes a few per cent of the "
         "river\n"
         "is found; one beside a weir spilling the rest of a flood is not, and a pass is often "
         "given an\n"
         "attraction channel beside its entrance. The jet from the entrance must be strong enough "
         "to be\n"
         "noticed and weak enough for the weakest fish to swim into."},
        {"duration", "Flow duration and the operating range",
         "A flow record's duration curve gives the flow exceeded on each share of its days: Q95 is "
         "the\n"
         "low flow the river is above on all but one day in twenty. A pass is built to work "
         "between a low\n"
         "and a high flow of the months its fish run, by custom Q95 and Q10."},
        {"rating", "Rating curves",
         "The water below a weir rises with the flow as Q = a (h - z)^b, z the level the river "
         "stops\n"
         "flowing at. The program fits a, b and z to gaugings by least squares on the logarithms, "
         "z by a\n"
         "golden section search. Above the weir the level is the crest and Poleni's head."},
        {"passability", "Scoring barriers",
         "A walkover survey scores each barrier for each fish as the share that get past: 1, 0.6, "
         "0.3 or\n"
         "none. A leaper clears an upright fall if its leap of (U sin a)^2 / 2g clears it from a "
         "pool a\n"
         "quarter as deep again; a swimmer gets up a sloping face if its reach is longer than the "
         "face."},
        {"connectivity", "The dendritic connectivity index",
         "Cote's index rates a river's barriers together. For sea fish it is the river's length "
         "each\n"
         "reach holds, weighted by the share of fish that reach it from the mouth. For fish that "
         "live in\n"
         "the river it weighs every pair of reaches by their lengths and the share that pass "
         "between."},
        {"kaplan-meier", "Kaplan and Meier's estimate",
         "Tagged fish that are never seen to get through a pass still say something: they were "
         "below it\n"
         "for as long as they were watched. Kaplan and Meier's estimate counts each such fish "
         "until it is\n"
         "last seen, giving the share of fish still below the top at each hour after they came."},
        {"screens", "Intake screens",
         "A screen keeps young fish out of an intake. The water may come at it no faster than the\n"
         "slowest of them cruises, so they swim away, and its gaps are no wider than the thinnest "
         "of them.\n"
         "A rack of bars loses beta (t / s)^(4/3) v^2 / 2g of head, by Kirschmer."},
        {"spates", "Spates",
         "Salmon and sea trout gather below a weir and wait for a spate, a rise of the river "
         "after\n"
         "rain, to run. The program takes a spate to start on a day the flow rises to twice the "
         "least\n"
         "of the week before, above the median, and to last while it stays above half way back "
         "down to\n"
         "that least. A pass must work at the high flows of a spate, as that is when most fish "
         "come."},
        {"base-flow", "Base flow and low flows",
         "A river's base flow is the water that comes from the ground rather than straight off "
         "the\n"
         "land. The Institute of Hydrology's method takes the least flow of each five days, keeps\n"
         "those well under their neighbours as turning points and draws the base flow between "
         "them. A\n"
         "chalk stream's base flow index is near 0.9, a flashy upland stream's near 0.3. The "
         "driest\n"
         "week of each year says how low the water above a weir falls, and so how high a pass's "
         "exit\n"
         "must not stand."},
        {"cold-water", "Cold water",
         "A fish's muscle is slow in cold water: its burst halves for every ten degrees colder "
         "than 15\n"
         "C. A pass whose jets a dace swims in May may hold it back in February. With a record of "
         "the\n"
         "water's daily temperatures in its site file, assess judges each day at that day's water "
         "and\n"
         "loses a day whose jets are faster than four fifths of the fish's burst."},
        {"eel-ramps", "Eel ramps",
         "Young eels climb rather than swim. An eel pass is a narrow ramp lined with bristles or\n"
         "studs, kept wet by a trickle, laid at up to 45 degrees for bristle and 35 for studs. "
         "Small\n"
         "studs serve elvers, large ones older eels; an eel rests every few metres, and a long "
         "ramp\n"
         "has resting places or is broken by boxes."},
        {"fish-locks", "Fish locks",
         "At a high dam a lock lifts fish rather than letting them climb. Its chamber stands open "
         "at\n"
         "the foot to draw them in, is filled through a valve until it stands level with the "
         "water\n"
         "above, and stands full while they swim out. The time to fill under a falling head is 2 "
         "A\n"
         "sqrt(H) over Cd a sqrt(2g), and the fish it lifts in a day are its cycles times the fish "
         "one\n"
         "holds."},
        {"channels", "Bypass channels in a site file",
         "A site's pass may be a bypass: a [pass] section of type bypass with its bed, banks, "
         "slope\n"
         "and stones, and the floors of its inlet and outfall. Its water runs as deep all the way "
         "down\n"
         "as it stands over the inlet, unless the water below backs up over the outfall, and the\n"
         "program judges its depth, speed and power, as it does a pool's."},
        {"attraction-channels", "Attraction channels",
         "A pass takes little of the river at high flows, and fish milling below a weir follow "
         "the\n"
         "strongest flow they find. An attraction channel lets more water out beside the pass's\n"
         "entrance to draw them to it. A site file gives its flow as attraction in the [pass] "
         "section;\n"
         "assess and attraction count it with the pass's own flow when they judge whether fish "
         "find\n"
         "the entrance."},
        {"surveys", "Walkover surveys",
         "A walkover survey goes up a river noting each weir, ford, culvert apron and sill: the "
         "fall\n"
         "over it, the water over its crest, the slope of its face and the pool below. barrier\n"
         "--survey scores every structure for every fish at once, and network takes the same "
         "figures\n"
         "for each reach of a river to rate it as a whole."},
        {"choosing", "Choosing a pass",
         "No kind of pass suits every weir. A vertical slot pass serves fish of every size at "
         "every\n"
         "level; a pool and weir pass is simpler but asks its fish to swim or leap its notches; a\n"
         "Denil channel is short and cheap but only strong swimmers get up it; a bypass serves\n"
         "everything but needs room. choose sizes each for a site and sets their seasons and "
         "costs\n"
         "side by side."},
    };
    return topics;
}

std::vector<Topic> search(std::string_view word) {
    std::string wanted = text::lower(text::trim(word));
    std::vector<Topic> out;
    if (wanted.empty()) {
        return out;
    }
    for (const Topic& t : all()) {
        if (text::lower(t.title).find(wanted) != std::string::npos ||
            text::lower(t.text).find(wanted) != std::string::npos) {
            out.push_back(t);
        }
    }
    return out;
}

std::optional<Topic> find(std::string_view name) {
    std::string wanted = text::lower(text::trim(name));
    for (const Topic& t : all()) {
        if (t.name == wanted) {
            return t;
        }
    }
    return std::nullopt;
}

}  // namespace bw::topics
