# bafflewright

Designing and checking fish passes at weirs and dams: the swimming a fish can manage, the water a
pass runs on, the pools, slots and baffles that break a weir's head into steps a fish can climb,
and whether a river's barriers leave its fish anywhere to go.

## Building

```
cmake --preset dev
cmake --build build/dev
ctest --test-dir build/dev
```

It needs CMake 3.25 and a C++20 compiler; the tests fetch Catch2.
