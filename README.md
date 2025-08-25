# bafflewright

Designing and checking fish passes at weirs and dams: the swimming a fish can manage, the water a
pass runs on, the pools, slots and baffles that break a weir's head into steps a fish can climb,
and whether a river's barriers leave its fish anywhere to go.

It works from what a pass designer has to hand: the fish the river holds, a record of its daily
flows, gaugings of the water below the weir, a walkover survey of its barriers, and, once a pass
is running, the counts at its counter and the detections of tagged fish.

## Building

```
cmake --preset dev
cmake --build build/dev
ctest --test-dir build/dev
```

It needs CMake 3.25 and a C++20 compiler; the tests fetch Catch2 3.8. `cmake --preset release`
builds the program alone, and `cmake --install` installs it with the library and its headers,
which another project finds with `find_package(bafflewright)`.

## A session

What a salmon can do, and how far it gets up water running at 4 m/s:

```
$ bafflewright species salmon
fish                Atlantic salmon (Salmo salar)
group               salmonid
swims               subcarangiform, leaps falls
design length       0.90 m
body height         0.20 m
step between pools  0.20 m
pool power          200 W/m3
migrates            Apr to Dec
burst               5.72 m/s at 10 C
cruising            1.80 m/s

$ bafflewright reach salmon --water 4
swims at         4.76 m/s
over the ground  0.76 m/s
for              4 min
gets             187.67 m
```

What a pass on Mill Brook must give its fish, the weir's levels over the river's flows, and a
vertical slot pass sized for them:

```
$ bafflewright needs --fish salmon,sea-trout,brown-trout,grayling,chub,dace
the pass gives      at most or least  set by
step between pools  at most 0.13 m    chub
power in a pool     at most 150 W/m3  grayling
slot or notch       at least 0.30 m   salmon
pool length         at least 2.70 m   salmon
pool width          at least 1.80 m   salmon
water depth         at least 0.50 m   the least depth

$ bafflewright site examples/mill-brook.ini
site   Mill Brook mill weir
weir   crest 12.90 m, 18.00 m wide
below  Q = 6.500 (h - 10.100)^1.600
fish   salmon, sea-trout, brown-trout, grayling, chub, dace
water  8.0 C

flow    m3/s  above m  below m  head m
Q5    15.742   13.511   11.838   1.673
Q10   12.086   13.412   11.574   1.839
Q20    8.154   13.294   11.252   2.042
Q30    5.917   13.218   11.043   2.175
Q50    3.969   13.144   10.835   2.309
Q70    2.284   13.069   10.620   2.449
Q80    1.655   13.036   10.525   2.511
Q90    1.123   13.005   10.434   2.571
Q95    0.975   12.996   10.405   2.590

$ bafflewright vslot examples/mill-brook.ini
site            Mill Brook mill weir
fish run        Feb to Dec
flows           0.964 m3/s to 10.714 m3/s
head            1.91 m to 2.59 m

slots           20, each dropping 0.13 m
pools           19, 3.00 m long and 2.40 m wide
slot            0.30 m wide, 0.50 m of water at the design flow
flow            0.179 m3/s
jet             1.59 m/s
power           63 W/m3, 150 W/m3 at most for grayling
exit floor      12.495 m
entrance floor  10.033 m
length          60.80 m at 1:23 (4.3%)

$ bafflewright check examples/mill-brook.ini
Mill Brook mill weir: the pass keeps all 11 rules.
```

On an upland beck, each kind of pass sized for its sea trout and brown trout, side by side:

```
$ bafflewright choose examples/garth-beck.ini
Garth Beck intake weir: each kind of pass sized for its fish over a head of 1.78 m

pass           length m  works  found  rules broken   cost
vertical slot      21.6  98%    98%               0  32745
pool and weir      17.2  100%   98%               0  34612
Denil              12.0  100%   100%              0  12904
```

A culvert under the road upstream, and how each fish gets through it:

```
$ bafflewright culvert --length 12 --span 1.5 --flow 2.5 --slope 0.5% --fish salmon,sea-trout
barrel  12.00 m long, 1.50 m wide at 1:200 (0.5%)
water   0.70 m deep at 2.39 m/s
outlet  at the water below

fish       leaps m  reach m  the culvert
salmon        1.25     1547  gets through
sea-trout     0.77      335  gets through
```

## Commands

| group | command | what it gives |
| --- | --- | --- |
| the fish | `species` | the fish a pass is built for, or one of them in full |
| the fish | `swim` | a fish's burst, its cruising speed and how long it holds each speed between |
| the fish | `reach` | how far a fish gets up running water, or the fastest water it gets up a run |
| the fish | `leap` | how high a fish leaps, and whether it clears a fall |
| the fish | `needs` | what a pass must give the fish it is built for, and the fish that sets each figure |
| water | `weir` | the flow over a weir, or the head a flow stands at over it |
| water | `slot` | the flow and the jet through a vertical slot, and the fish that beat it |
| water | `opening` | the flow and the jet through an opening under water |
| water | `pool` | the power a pool takes in, against what each fish rests in |
| water | `screen` | the screen an intake needs to keep young fish out |
| the river | `site` | a weir's levels above and below it, and the head it holds, over the river's flows |
| the river | `flows` | a river's flow record: its mean, the flows it is above and its months |
| the river | `rating` | the rise of the water below a weir with the flow, fitted to gaugings |
| the river | `spates` | the spates in a river's flow record, the rises salmon and sea trout wait for to run |
| the river | `lowflow` | a river's low flows: its driest spells each year and the share of its flow from the ground |
| the river | `water` | a river's water temperatures through the year, and what the cold does to each fish's burst |
| designing a pass | `vslot` | a vertical slot pass sized for a site and its fish |
| designing a pass | `weirs` | a pool and weir pass sized for a site and its fish |
| designing a pass | `profile` | the water through a site's pass at a river flow, slot by slot |
| designing a pass | `assess` | the days of each fish's run the pass works for it and draws it in |
| designing a pass | `months` | a site's pass month by month: the fish running, the flows, the water and the days it works |
| designing a pass | `attraction` | the pass's share of the river at its flows, the water it lacks to draw fish, and its entrance jet |
| designing a pass | `cost` | what a site's pass takes to build and what it costs |
| other ways up | `denil` | a Denil pass laid out in flights the weakest fish swims up |
| other ways up | `bypass` | the water down a nature-like bypass and the fish it lets up |
| other ways up | `eel` | an eel ramp over a weir: its length, substrate, resting places and wetting flow |
| other ways up | `lock` | a fish lock's cycle and the fish it lifts in a day |
| barriers | `barrier` | how well each fish gets past a weir, a ford or a sill, as a survey scores it |
| barriers | `culvert` | each fish's way through a road culvert at a flow |
| barriers | `network` | every barrier on a river scored for each fish, and how connected the river is for it |
| barriers | `priority` | the barriers on a river to ease first for the most river within a budget |
| watching it work | `counts` | the runs a fish counter saw: how many fish went up each year, and when |
| watching it work | `tags` | how well tagged fish found the pass and got through it, and how long it took them |
| reports | `check` | a site's pass checked against the rules a pass must keep |
| reports | `report` | a site's pass written up in Markdown: its fish, river, water, season, checks and cost |
| reports | `compare` | several sites' passes side by side: their length, flow, season, rules and cost |
| reports | `sensitivity` | how the days a site's pass works move with each input taken on a guess |
| reports | `choose` | each kind of pass sized for a site and its fish, and how each would do |
| about | `explain` | short notes on the ideas the program rests on |
| about | `convert` | a quantity in every unit of its kind |
| about | `units` | the units every kind of quantity may be written in |
| about | `completion` | a bash completion script for the program |

`bafflewright help COMMAND` gives a command's options; `bafflewright explain` gives short notes on
the ideas the program rests on.

## Files

A site file is an ini file. Its `[site]` section gives the weir (`crest`, `weir_width`,
`weir_coefficient`), the rating of the water below it (`tail_datum`, `tail_a`, `tail_b`), the
fish the river has (`fish`), the water's temperature and the flow record (`flows`). Its `[pass]`
section gives the pass: its `type`, `vertical-slot` or `pool-weir`, its `slots`, the width of a
`slot` or notch, its pools' `pool_length` and `pool_width`, a pool and weir pass's `pool_depth`,
and the sills of its exit and entrance. `bafflewright vslot SITE --ini` and `bafflewright weirs
SITE --ini` write one.

Tables are comma separated with a heading row; `#` starts a comment line. A flow record has a
date and a flow column, whose name may give its unit, as `flow l/s`. Gaugings have a level and a
flow; a river has a reach, the reach it runs into and the barrier at its foot; counts have a date,
a species, the fish up and the fish down; detections have a tag, an antenna and a time. The
`examples` folder has one of each.

## Exit codes

0 when done, 1 when an input cannot be read or makes no sense, 2 when the command line is wrong,
3 when the command is done and found something to report, as a fish held back or a rule broken,
and 70 for a fault of the program's own.
