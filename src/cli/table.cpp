#include <array>

#include "commands.hpp"

namespace bw::cli {
namespace {

constexpr std::array<Command, 42> commands{{
    {"assess", "the days of each fish's run the pass works for it and draws it in",
     "SITE [--attraction PCT] [--target PCT] [--scale FACTOR] [--low-flows FACTOR] [--svg FILE] "
     "[--csv] [--json]",
     "Works out the water through the site file's pass on every day of its flow record, and for\n"
     "each of its fish over the days of the months it runs, counts the days the pass lets it "
     "through\n"
     "and the days it also takes --attraction per cent of the river or more, 5 unless given, so "
     "the\n"
     "fish finds its entrance. Gives the days lost to each fault: dry, drowned, too steep, too "
     "shallow\n"
     "or too rough. Exits 3 when a fish finds it working on fewer than --target per cent, 90.\n"
     "--csv gives each fish's days and the days lost to each fault for a spreadsheet.\n"
     "When the site file names a record of the water's daily temperatures, a fish is judged each\n"
     "day at that day's temperature, and a day whose jets are faster than four fifths of its burst "
     "is\n"
     "lost as too fast.\n"
     "--scale takes every flow in the record times a factor, as a drier or wetter future would "
     "give\n"
     "it, and --low-flows takes the flows under the median down by a second factor more, most at "
     "the\n"
     "lowest, as a drought deepens them.\n"
     "--svg draws each fish's share of its days the pass works and draws it in, against the "
     "target.",
     assess_command},
    {"attraction",
     "the pass's share of the river at its flows, the water it lacks to draw fish, and its "
     "entrance jet",
     "SITE [--share PCT] [--svg FILE] [--json]",
     "Works out the flow through the site file's pass at seven of the river's flows over the "
     "months\n"
     "its fish run, from the one it is above on 95 per cent of their days to the one on 10, and\n"
     "the more the pass needs to take --share per cent of the river, 5 unless given, as fish find\n"
     "an entrance by the flow from it. Says whether the jet from the entrance is one every fish\n"
     "notices, half its cruising speed, and the weakest swims into, four fifths of its burst.\n"
     "Exits 3 when the pass lacks water at a flow.\n"
     "--svg draws the pass's share of the river from the season's least flow to its high flow.",
     attraction_command},
    {"barrier", "how well each fish gets past a weir, a ford or a sill, as a survey scores it",
     "(--drop LENGTH | --survey SURVEY) [--depth LENGTH] [--slope SLOPE] [--pool LENGTH] [--name "
     "NAME] [--fish LIST] [--temperature TEMP] [--json]",
     "Scores a structure for each of --fish as a coarse walkover survey does, the share of them\n"
     "that get past it: 1, 0.6, 0.3 or 0. A fish leaps an upright fall of --drop if its leap "
     "clears\n"
     "it with room and the --pool under it is deep enough to take off from; it swims a face at\n"
     "--slope, upright unless given, if it gets up the face's water before it tires; and it needs\n"
     "--depth of water over the crest, 0.3 m unless given, to swim over it. Exits 3 when a fish "
     "does\n"
     "not get past at all.\n"
     "--survey, a table of structures with a name, a drop and perhaps a depth, slope and pool, "
     "scores\n"
     "every one of them for every fish at once.",
     barrier_command},
    {"bypass", "the water down a nature-like bypass and the fish it lets up",
     "--head LENGTH --flow FLOW --bed LENGTH [--slope SLOPE] [--sides N] [--stones LENGTH | "
     "--roughness N] [--fish LIST] [--temperature TEMP] [--json]",
     "Gives the depth and speed of --flow down a stony channel of trapezoidal section round the\n"
     "weir, its --bed wide with banks --sides across for one up, 1.5 unless given, at --slope, 1 "
     "per\n"
     "cent, by Manning, its roughness from stones of median size --stones, 0.25 m, by Strickler "
     "or\n"
     "given as --roughness. The channel is as long as climbing --head at its slope takes. Says "
     "for\n"
     "each of --fish whether the water is deep and calm enough and slow enough to swim from one\n"
     "stone to the next; exits 3 when one is held back.",
     bypass_command},
    {"check", "a site's pass checked against the rules a pass must keep",
     "SITE... [--rules] [--csv] [--json]",
     "Checks the site file's pass against each rule: its steps, slots and pools against what its\n"
     "fish need; its exit and entrance sills against the water above and below the weir at the "
     "low\n"
     "flow of the months they run; the head it climbs; the share of the river it takes at their\n"
     "median flow and the power its pools take in at their high flow; and that the flow record "
     "holds\n"
     "a year and every month the fish run. --rules lists the rules. Exits 3 when the pass breaks "
     "one.\n"
     "--csv gives every rule and whether the pass keeps it, for a register of a river's passes.\n"
     "Given several site files, up to twelve, gives a register instead: each site's pass, the "
     "rules\n"
     "it keeps and those it breaks.",
     check_command},
    {"choose", "each kind of pass sized for a site and its fish, and how each would do",
     "SITE [--svg FILE] [--csv] [--json]",
     "Sizes a vertical slot pass, a pool and weir pass and, where every fish swims up its water, "
     "a\n"
     "Denil pass for the site file's weir and fish, as vslot, weirs and denil do, and gives for "
     "each\n"
     "its length, the mean share of its fish's days it would work and draw them in, the rules it\n"
     "would break and what it would cost.\n"
     "--svg draws what each would cost; --csv gives the table for a spreadsheet.",
     choose_command},
    {"compare", "several sites' passes side by side: their length, flow, season, rules and cost",
     "SITE SITE... [--svg FILE] [--csv] [--json]",
     "Sets the passes of two site files or more, up to twelve, side by side: each pass's kind, "
     "its\n"
     "length and the fall it climbs, the river's median flow and the flow through the pass at it,\n"
     "the mean share of its fish's days it works, the rules it breaks and what it costs at the\n"
     "program's standing rates.\n"
     "--svg draws the share of their fish's days each pass works, side by side.",
     compare_command},
    {"completion", "a bash completion script for the program", "[bash]",
     "Writes a script that completes the program's commands and each command's options in bash.\n"
     "Load it with: source <(bafflewright completion)",
     completion_command},
    {"convert", "a quantity in every unit of its kind", "QUANTITY [--kind KIND] [--json]",
     "Reads a quantity, as 35cfs or 15cm, and gives it in every unit the program reads for its\n"
     "kind. A bare number needs --kind, one of the kinds bafflewright units lists. A slope, "
     "written\n"
     "one in so many as 1:20 or with --kind slope as a share or a percentage, is given as a share, "
     "a\n"
     "percentage, one in so many and degrees.",
     convert_command},
    {"cost", "what a site's pass takes to build and what it costs",
     "SITE [--dig PRICE] [--concrete PRICE] [--shutters PRICE] [--stone PRICE] [--contingency PCT] "
     "[--csv] [--json]",
     "Works out the quantities of the site file's pass as a concrete channel: the ground dug out,\n"
     "the concrete of its floor, side walls and cross walls, and the shuttering, its walls as high "
     "as\n"
     "the deepest water over its flows and a freeboard of 0.3 m. Prices them at --dig a cubic "
     "metre,\n"
     "25 unless given, --concrete, 420, and --shutters a square metre, 55, and adds --contingency\n"
     "per cent, 30, for design and what is not foreseen. Gives the cost for each metre of head.\n"
     "--csv gives the priced items as a table for a spreadsheet.\n"
     "--stone prices a bypass's stone lining a cubic metre, 85 unless given.",
     cost_command},
    {"counts", "the runs a fish counter saw: how many fish went up each year, and when",
     "COUNTS [--flows RECORD | --spates RECORD | --temperatures RECORD | --busiest N] [--fish "
     "LIST] [--svg FILE] [--csv] [--json]",
     "Reads a fish counter's daily counts, a date, a species and the fish that went up and came\n"
     "down, and gives each fish's run in each year: the fish up and down, the first and last up, "
     "the\n"
     "days by which 5 per cent, half and 95 per cent of the run had gone up, the busiest day and\n"
     "the days the run lasted between its 5 and 95 per cent. --fish keeps the runs of those fish.\n"
     "With --flows, a flow record of the same days, gives instead the fish that went up in each "
     "band\n"
     "of the river's flows over the days of each year's run, beside the band's days: a preference\n"
     "over 1 says fish go up more readily at those flows than the days alone would bring.\n"
     "--spates, a flow record, gives instead the share of each fish's run that went up on spates\n"
     "beside the share of the days that were spates; --svg draws each run as the share of it gone "
     "up\n"
     "by each day of its year.\n"
     "--busiest gives instead the N busiest days, all the fish named together.\n"
     "--temperatures, a record of the water's daily temperatures, gives instead the fish that went "
     "up\n"
     "in each band of two degrees: the water each fish runs in.",
     counts_command},
    {"culvert", "each fish's way through a road culvert at a flow",
     "--length LENGTH --span LENGTH (--flow FLOW | --flows RECORD) [--share PCT] [--slope SLOPE] "
     "[--roughness N] [--perch LENGTH] [--pool LENGTH] [--fish LIST] [--temperature TEMP] [--json]",
     "Gives the depth and speed of --flow in a box culvert's barrel of --length and --span at\n"
     "--slope, 1 per cent unless given, by Manning with --roughness 0.015, concrete's. Says for "
     "each\n"
     "of --fish whether it gets through: it must leap the --perch its outlet stands over the "
     "water\n"
     "below from --pool deep enough, find water deep enough, and swim the barrel's length before "
     "it\n"
     "tires. Exits 3 when one is held back.\n"
     "--flows, a flow record, gives instead the share of the days of each fish's run it gets "
     "through,\n"
     "the culvert taking --share per cent of the river, all of it unless given; exits 3 when a "
     "fish\n"
     "gets through on fewer than nine days in ten.",
     culvert_command},
    {"denil", "a Denil pass laid out in flights the weakest fish swims up",
     "(--head LENGTH | --site SITE) [--slope SLOPE] [--opening LENGTH] [--depth LENGTH] [--fish "
     "LIST] [--temperature TEMP] [--ini] [--json]",
     "Gives the flow down a plane Denil channel at --slope, 15 per cent unless given, with baffle\n"
     "openings of --opening, 0.6 m, and --depth of water over their bottoms, 0.6 m, by Larinier's\n"
     "fit, and the water's speed through the openings. Lays the channel out to climb --head in\n"
     "flights, each no longer than four fifths of how far the weakest of --fish swims up its "
     "water\n"
     "before tiring at --temperature, with a resting pool between two flights.\n"
     "--site takes the head from a site file instead, the most its weir holds over its fish's "
     "flows,\n"
     "and --ini writes the pass as a [pass] section for it, its exit's floor an opening's depth "
     "under\n"
     "the water above.",
     denil_command},
    {"eel", "an eel ramp over a weir: its length, substrate, resting places and wetting flow",
     "--head LENGTH [--angle DEGREES] [--width LENGTH] [--substrate NAME] [--least LENGTH] [--most "
     "LENGTH] [--json]",
     "Lays a ramp eels climb over --head at --angle degrees, 30 unless given, --width wide, 0.3 "
     "m,\n"
     "lined with --substrate: bristle, small-studs, large-studs or mixed-studs. Gives its length\n"
     "along its slope, the resting places an eel needs on it, the water that wets it and the time "
     "an\n"
     "eel takes to climb it. Says whether the substrate serves eels from --least to --most long,\n"
     "7 to 40 cm, at that angle; exits 3 when it does not.",
     eel_command},
    {"explain", "short notes on the ideas the program rests on",
     "[TOPIC] [--search WORD] [--all] [--json]",
     "With no topic lists the topics; with one prints its note: how fast a fish swims and how "
     "long\n"
     "it holds a speed, the step between pools and the power a pool takes in, each kind of pass, "
     "how\n"
     "fish find a pass, flow duration and rating curves, spates, low and base flows and cold "
     "water,\n"
     "barrier scores and the connectivity index, Kaplan and Meier's estimate, intake screens, eel\n"
     "ramps and fish locks. --search lists the topics that mention a word; --all prints every "
     "note.",
     explain_command},
    {"flows", "a river's flow record: its mean, the flows it is above and its months",
     "RECORD [--fish LIST] [--scale FACTOR] [--low-flows FACTOR] [--svg FILE] [--csv] [--json]",
     "Reads a record of daily mean flows, a date column and a flow column whose name may give its\n"
     "unit as flow l/s, and gives its mean, least and most, the flows exceeded on 5 to 95 per "
     "cent\n"
     "of its days and the mean of each month. With --fish, the figures are of the days in the "
     "months\n"
     "those fish migrate, the flows a pass must work at. --csv gives the duration curve alone.\n"
     "--svg draws the duration curve to a file, with the mean, Q95 and Q10 marked.\n"
     "--scale and --low-flows take the record drier or wetter as assess does.",
     flows_command},
    {"leap", "how high a fish leaps, and whether it clears a fall",
     "FISH [--fall LENGTH | --curve] [--angle DEGREES] [--temperature TEMP] [--json]",
     "Gives how high a fish that leaps throws itself out of the water: its burst at "
     "--temperature,\n"
     "10 C unless given, thrown up at --angle degrees, 60. With --fall, says whether it clears it "
     "and\n"
     "how deep the pool under the fall must be for it to take off, one and a quarter times the "
     "fall.\n"
     "Exits 3 when the fall is too high, or the fish does not leap at all.\n"
     "--curve gives instead how high it leaps in water from 2 C to 20 C, and the pool it needs.",
     leap_command},
    {"lock", "a fish lock's cycle and the fish it lifts in a day",
     "--head LENGTH [--area AREA] [--depth LENGTH] [--valve AREA] [--attract TIME] [--exit TIME] "
     "[--density N] [--peak N | --counts COUNTS] [--json]",
     "Works out a fish lock lifting fish --head from the water below a dam to the water above: a\n"
     "chamber of --area, 20 m2 unless given, with --depth of water when empty, 1.5 m, filled and\n"
     "emptied through a valve of --valve, 0.25 m2, under a falling head. Its cycle stands open\n"
     "--attract seconds to draw fish in, 1800, and full --exit seconds to let them out, 900. Gives "
     "the\n"
     "cycles a day and the fish it lifts at --density fish to the cubic metre, 2; with --peak, "
     "the\n"
     "busiest day's fish, exits 3 when it lifts fewer.\n"
     "--counts takes the busiest day from a fish counter's record.",
     lock_command},
    {"lowflow",
     "a river's low flows: its driest spells each year and the share of its flow from the ground",
     "RECORD [--days N] [--svg FILE] [--csv] [--json]",
     "Gives the flows a record is above on 95 and 99 per cent of its days, each year's least mean\n"
     "flow over --days days running, 7 unless given, and their mean, and the base flow index by "
     "the\n"
     "Institute of Hydrology's method: the share of the river's flow from the ground rather than\n"
     "straight off the land after rain, high in a chalk stream and low in a flashy upland one.\n"
     "--svg draws each year's least mean flow beside Q95.\n"
     "--csv gives each year's least mean flow as a table for a spreadsheet.",
     lowflow_command},
    {"months",
     "a site's pass month by month: the fish running, the flows, the water and the days it works",
     "SITE [--svg FILE] [--csv] [--json]",
     "Gives for each month the fish of the site file that run in it, the river's median flow and\n"
     "the flow through the pass at it, the water's mean temperature, from the site's record when "
     "it\n"
     "names one, and the share of the month's days the pass lets every running fish through.\n"
     "--svg draws the share of each month's days the pass works.",
     months_command},
    {"needs", "what a pass must give the fish it is built for, and the fish that sets each figure",
     "[--fish LIST] [--pass TYPE] [--csv] [--json]",
     "Gives the largest step between pools, the most power a pool may take in, the narrowest\n"
     "slot, the shortest and narrowest pool and the shallowest water a pass may have for every "
     "one\n"
     "of --fish to use it, and the fish that sets each: the weakest swimmer the step and the "
     "power,\n"
     "the largest fish the slot and the pool. A slot is 0.15 m and water 0.5 m deep at the least.\n"
     "--pass gives instead the figures a pass of a kind is judged by for these fish: "
     "vertical-slot,\n"
     "pool-weir, bypass or denil.",
     needs_command},
    {"network",
     "every barrier on a river scored for each fish, and how connected the river is for it",
     "RIVER [--fish LIST] [--temperature TEMP] [--to REACH] [--svg FILE] [--csv] [--json]",
     "Reads a river as a table of reaches, each with the reach it runs into and the barrier at "
     "its\n"
     "foot, and scores each barrier for each of --fish as barrier does. Gives for each fish the\n"
     "length of river it reaches from the sea and Cote's dendritic connectivity indexes, out of "
     "100:\n"
     "for fish that come in from the sea, and for fish that live their lives in the river and "
     "move\n"
     "between any two of its reaches.\n"
     "--svg draws the river to a file as a tree of reaches from its mouth, each barrier marked "
     "with\n"
     "its passability for the first of --fish.\n"
     "--csv gives the barriers and their passabilities as a table for a spreadsheet.\n"
     "--to gives instead the way from the mouth up to a reach: each barrier on it and the share "
     "of\n"
     "each fish still coming on above it.",
     network_command},
    {"opening", "the flow and the jet through an opening under water",
     "--area AREA --drop LENGTH [--coefficient C] [--fish LIST] [--temperature TEMP] [--json]",
     "Gives the flow through a drowned opening of --area, a notch or a pipe through a baffle, "
     "with\n"
     "--drop across it and a discharge --coefficient of 0.65 unless given, and the jet it makes.\n"
     "Says for each of --fish whether its burst beats the jet; exits 3 when one does not.",
     opening_command},
    {"pool", "the power a pool takes in, against what each fish rests in",
     "(--length LENGTH --width LENGTH | --size) --depth LENGTH --flow FLOW --drop LENGTH [--fish "
     "LIST] [--json]",
     "Gives the power the water falling --drop into a pool of --length, --width and --depth takes\n"
     "in for each cubic metre at --flow, and says for each of --fish whether it is calm enough\n"
     "to rest and find the way on: under 200 W/m3 for the salmon and trout, 150 for the barbel's\n"
     "fish and 100 for the still water fish. Gives the smallest pool all of them rest in.\n"
     "Exits 3 when the pool is too rough for one.\n"
     "--size gives instead the least pool, four long for every three wide, as long and wide as "
     "the\n"
     "fish need and calm enough for the calmest of them.",
     pool_command},
    {"priority", "the barriers on a river to ease first for the most river within a budget",
     "RIVER (--budget MONEY | --budgets LIST) [--to SHARE] [--exact] [--fish LIST] [--temperature "
     "TEMP] [--json]",
     "Reads a river as network does, with a cost column giving what easing each barrier would\n"
     "cost, and chooses the barriers to ease within --budget for the most river: each eased "
     "barrier\n"
     "lets through --to of every fish, 0.9 unless given, and a river's worth is the mean over "
     "--fish\n"
     "of its index for sea fish. Chooses greedily, the barrier adding most worth for its cost "
     "first,\n"
     "or with --exact tries every set of barriers for the best, on rivers of twenty or fewer.\n"
     "--budgets, a list of sums, gives instead the river's worth with the barriers each would "
     "ease.",
     priority_command},
    {"profile", "the water through a site's pass at a river flow, slot by slot",
     "SITE [--flow FLOW | --exceeded PCT | --range] [--svg FILE] [--csv] [--json]",
     "Finds the flow through the site file's pass with the water above and below the weir at\n"
     "--flow, or at the flow the river is above on --exceeded per cent of its days, 50 unless "
     "given,\n"
     "and gives each slot's sill, the level above it, the depth over it, its step and its jet, "
     "and\n"
     "the power each pool takes in. Exits 3 when a step, a depth or a pool falls outside what the\n"
     "site's fish need, or the pass is dry or drowned.\n"
     "--svg draws the pass along its length to a file: its floor, the water over it and the "
     "levels\n"
     "either side of the weir.\n"
     "--range gives instead the flow through the pass, its largest step, its shallowest water and\n"
     "its roughest pool at the flows the river is above on 95 to 5 per cent of its days.",
     profile_command},
    {"rating", "the rise of the water below a weir with the flow, fitted to gaugings",
     "GAUGINGS [--datum LEVEL] [--at FLOWS] [--residuals] [--svg FILE] [--json]",
     "Fits a rating of the form Q = a (h - z)^b to gaugings, a table with a level column and a\n"
     "flow column, by least squares on their logarithms, and gives the level of the water at each\n"
     "of --at flows, 0.5,1,2,5,10,20 m3/s unless given. The datum z, the level the river stops\n"
     "flowing at, is the one that fits best unless --datum gives it.\n"
     "--svg draws the rating through the gaugings to a file.\n"
     "--residuals gives instead each gauging beside the flow the rating gives at its level.",
     rating_command},
    {"reach", "how far a fish gets up running water, or the fastest water it gets up a run",
     "FISH (--water SPEED | --distance LENGTH | --curve) [--length LENGTH] [--temperature TEMP] "
     "[--svg FILE] [--json]",
     "With --water, gives the speed the fish best swims at against water running that fast, how\n"
     "long it holds it and how far it gets before it tires; a fish swims faster and tires sooner, "
     "so\n"
     "the farthest is where the two balance. Exits 3 when even its burst does not beat the water.\n"
     "With --distance, gives the fastest water it gets that far up, as through a culvert or a "
     "slot.\n"
     "--curve gives instead the fastest water it gets up runs from a metre to two hundred; --svg\n"
     "draws them at the water's temperature and five degrees either side.",
     reach_command},
    {"report",
     "a site's pass written up in Markdown: its fish, river, water, season, checks and cost",
     "SITE [--out FILE]",
     "Writes up the site file's pass as a Markdown document: the fish it is for and what they "
     "need\n"
     "of it, the flows it must work over, the water through it at the low, middle and high flows,\n"
     "the days of each fish's run it works and draws it in, the rules it breaks and what it "
     "costs.\n"
     "--out writes it to a file.",
     report_command},
    {"screen", "the screen an intake needs to keep young fish out",
     "--flow FLOW --depth LENGTH [--fish LIST] [--bars LENGTH] [--shape SHAPE] [--angle DEGREES] "
     "[--json]",
     "Sizes the screen across an intake taking --flow with --depth of water at it, for young fish\n"
     "written as key:length, salmon:12cm,brown-trout:6cm,eel:7cm unless given: the water may come\n"
     "at the screen no faster than the slowest of them cruises, so they swim away from it, and "
     "its\n"
     "gaps are no wider than the thinnest of them. Gives the wetted area and width that asks for.\n"
     "--bars, a bar's thickness, makes the screen a rack with the gaps the fish ask for: gives "
     "its\n"
     "open area, the speed through its gaps and the head it loses by Kirschmer for bars of "
     "--shape,\n"
     "rectangular, rounded-front, rounded or teardrop. A rack leaning at --angle degrees to the "
     "flow,\n"
     "90 unless given, is the longer for it and sweeps fish along it to a bypass.",
     screen_command},
    {"sensitivity", "how the days a site's pass works move with each input taken on a guess",
     "SITE [--by PCT] [--json]",
     "Works out the mean share of its fish's days the site file's pass works, as assess does, and\n"
     "again with each input a site file gives on a guess taken down and up by --by per cent, 10\n"
     "unless given: the weir's coefficient, the tailwater rating, the river's flows, the pass's\n"
     "coefficient and the water's temperature. The input with the widest swing is the one to\n"
     "measure better.",
     sensitivity_command},
    {"site", "a weir's levels above and below it, and the head it holds, over the river's flows",
     "(SITE | --template) [--gaugings GAUGINGS] [--svg FILE] [--csv] [--json]",
     "Reads a site file, its weir, the rating of the water below it and the fish the river has,\n"
     "and gives the level of the water above the weir and below it and the head it holds at the\n"
     "flows its record is above on 5 to 95 per cent of the days; at 0.5 to 20 m3/s when the file\n"
     "names no record.\n"
     "--csv gives the levels as a table for a spreadsheet; --svg draws them over the flows to a "
     "file,\n"
     "the weir's crest across them.\n"
     "--template writes a site file with every key explained, to copy and fill in.\n"
     "--gaugings checks the site's rating of the water below the weir against gaugings, the level "
     "it\n"
     "gives at each gauged flow beside the level gauged; exits 3 when it is 5 cm off or more.",
     site_command},
    {"slot", "the flow and the jet through a vertical slot, and the fish that beat it",
     "--width LENGTH --depth LENGTH --drop LENGTH [--coefficient C] [--fish LIST] [--temperature "
     "TEMP] [--json]",
     "Gives the flow through a vertical slot of --width with --depth of water above its floor and\n"
     "--drop between the pools either side, with a discharge --coefficient of 0.75 unless given,\n"
     "and the speed of the jet the drop gives. Says for each of --fish whether its burst at\n"
     "--temperature beats the jet. Exits 3 when one does not.",
     slot_command},
    {"spates",
     "the spates in a river's flow record, the rises salmon and sea trout wait for to run",
     "RECORD [--rise FACTOR] [--fish LIST] [--svg FILE] [--csv] [--json]",
     "Finds each spate in a flow record: a day the river rises to --rise times the least flow of\n"
     "the week before or more, 2 unless given, and above its median, and the days it stays above "
     "half\n"
     "way between that least and its peak. Gives each spate's days and flows, and how many came "
     "each\n"
     "month and each year. --fish keeps the spates that rose in the months those fish run.\n"
     "--svg draws the flows day by day with the spates' peaks marked.",
     spates_command},
    {"species", "the fish a pass is built for, or one of them in full",
     "[FISH] [--group GROUP] [--month MONTH] [--speeds] [--temperature TEMP] [--csv] [--json]",
     "With no fish, lists every fish the program knows: its design length, the step between\n"
     "pools it climbs and the power a pool may take in for it, and the months it migrates. "
     "--group\n"
     "keeps one guild, as salmonid or rheophilic, and --month the fish that run in a month, 1 to "
     "12.\n"
     "With a fish, gives it in full with its burst and cruising speeds in water at --temperature,\n"
     "10 C unless given.\n"
     "--speeds gives instead each fish's burst and cruising speed in water at --temperature, and "
     "how\n"
     "long it holds half its burst.",
     species_command},
    {"swim", "a fish's burst, its cruising speed and how long it holds each speed between",
     "FISH [--length LENGTH] [--temperature TEMP] [--steps N] [--svg FILE] [--json]",
     "Gives how fast the fish's muscle contracts in water at --temperature, 10 C unless given,\n"
     "and so its burst; the speed it cruises at without tiring; and for --steps speeds from the "
     "one\n"
     "to the other, 8 unless given, how long it holds each and how far that takes it in still "
     "water.\n"
     "--length is the fish's own length, its kind's design length unless given.\n"
     "--svg draws how far it swims in still water at each speed before it tires.",
     swim_command},
    {"tags", "how well tagged fish found the pass and got through it, and how long it took them",
     "DETECTIONS [--approach NAME] [--entrance NAME] [--exit NAME] [--survival] [--antennas] "
     "[--hours] [--flows RECORD] [--svg FILE] [--csv] [--json]",
     "Reads detections of tagged fish, a tag, an antenna and a time, and follows each tag past "
     "the\n"
     "antenna below the weir, the one in the pass's entrance and the one at its exit, named "
     "approach,\n"
     "entrance and exit unless given. Gives the share of the fish that came to the weir that "
     "found\n"
     "the entrance, the share of those that got out of the top, and the hours they took to enter "
     "and\n"
     "the minutes to climb the pass. --csv gives each tag's track.\n"
     "--survival gives instead Kaplan and Meier's estimate of the share of fish still below the "
     "top\n"
     "over the hours after they came to the weir, those never seen to pass watched until last "
     "seen;\n"
     "--svg draws it to a file.\n"
     "--antennas gives instead how well the approach and entrance antennas see the fish that go "
     "by\n"
     "them: of the tags an antenna further up saw, the share it saw too.\n"
     "--hours gives instead the fish that entered the pass and left its top in each hour of the "
     "day,\n"
     "and the share that left it between dusk and dawn.\n"
     "--flows, a flow record of the same days, gives instead the fish that entered and left the "
     "top\n"
     "in each band of the river's flows.",
     tags_command},
    {"units", "the units every kind of quantity may be written in", "[--json]",
     "Lists each kind of quantity the program reads, the unit a bare number is taken in, and\n"
     "every unit it may be written in.",
     units_command},
    {"vslot", "a vertical slot pass sized for a site and its fish",
     "SITE [--fish LIST] [--low PCT] [--high PCT] [--svg FILE] [--ini] [--json]",
     "Finds the flows the pass must work over, from the flow the river is above on all but --low\n"
     "per cent of the days its fish run, 5 unless given, to the one it is above on --high per "
     "cent,\n"
     "10, and the most head the weir holds between them. Sizes a vertical slot pass to climb it:\n"
     "the slots and the step at each, the slot and the water in it, the pools, the flow and the "
     "power,\n"
     "and the floor's levels and slope. --fish takes other fish than the site file's; --ini gives\n"
     "the design as a [pass] section for the site file.\n"
     "--svg draws the pass along its length at the flow it was designed for.",
     vslot_command},
    {"water",
     "a river's water temperatures through the year, and what the cold does to each fish's burst",
     "TEMPERATURES [--fish LIST] [--svg FILE] [--csv] [--json]",
     "Reads a record of the water's daily temperatures and gives its coldest and warmest days, "
     "the\n"
     "mean of each month, and for each of --fish the coldest water of the months it runs and its\n"
     "burst in it beside its burst at 15 C: how much slower a pass's jets find it in the cold.\n"
     "--svg draws the mean of each month; --csv gives the months as a table.",
     water_command},
    {"weir", "the flow over a weir, or the head a flow stands at over it",
     "--width LENGTH (--head LENGTH | --flow FLOW | --heads LIST) [--below LENGTH] [--coefficient "
     "C] [--json]",
     "Gives the flow over a weir of --width running free with --head over its crest, by Poleni's\n"
     "formula with a discharge --coefficient of 0.62 unless given, or the head a --flow stands "
     "at.\n"
     "--below, the water's height over the crest on the weir's lower side, drowns it, and the "
     "flow\n"
     "is cut by Villemonte's share.\n"
     "--heads gives instead a table of the flow over the weir at each of a list of heads.",
     weir_command},
    {"weirs", "a pool and weir pass sized for a site and its fish",
     "SITE [--fish LIST] [--low PCT] [--high PCT] [--svg FILE] [--ini] [--json]",
     "Finds the flows the pass must work over and the most head the weir holds between them, as\n"
     "vslot does, and sizes a pool and weir pass to climb it: the weirs and the step at each, the\n"
     "notch and the head over it, the pools and their depth under the crests, the flow and the "
     "power,\n"
     "and whether the water streams through the notches or plunges over them. --ini gives the\n"
     "design as a [pass] section for the site file.\n"
     "--svg draws the pass along its length at the flow it was designed for.",
     weirs_command},
}};

constexpr std::array<Group, 9> groups{{
    {"the fish", {"species", "swim", "reach", "leap", "needs", "", "", ""}},
    {"water", {"weir", "slot", "opening", "pool", "screen", "", "", ""}},
    {"the river", {"site", "flows", "rating", "spates", "lowflow", "water", "", ""}},
    {"designing a pass",
     {"vslot", "weirs", "profile", "assess", "months", "attraction", "cost", ""}},
    {"other ways up", {"denil", "bypass", "eel", "lock", "", "", "", ""}},
    {"barriers", {"barrier", "culvert", "network", "priority", "", "", "", ""}},
    {"watching it work", {"counts", "tags", "", "", "", "", "", ""}},
    {"reports", {"check", "report", "compare", "sensitivity", "choose", "", "", ""}},
    {"about", {"explain", "convert", "units", "completion", "", "", "", ""}},
}};

}  // namespace

std::span<const Command> command_table() {
    return commands;
}

std::span<const Group> group_table() {
    return groups;
}

}  // namespace bw::cli
