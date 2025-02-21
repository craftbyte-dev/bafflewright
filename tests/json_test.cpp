#include "bafflewright/json.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>

#include "bafflewright/error.hpp"

using bw::json::Value;

TEST_CASE("an object keeps its keys in order") {
    Value v = Value::object();
    v.put("pool", "P4").put("drop_m", 0.15).put("pools", 5).put("resting", false);
    CHECK(v.str() ==
          "{\n  \"pool\": \"P4\",\n  \"drop_m\": 0.15,\n  \"pools\": 5,\n"
          "  \"resting\": false\n}\n");
    v.put("drop_m", 2.0);
    CHECK(v.str().find("\"pool\": \"P4\",\n  \"drop_m\": 2.0") != std::string::npos);
}

TEST_CASE("arrays and nesting") {
    Value depths = Value::array();
    depths.add(0.0).add(0.287).add(1.009);
    Value v = Value::object();
    v.put("depths", depths).put("empty", Value::array()).put("none", Value::object());
    CHECK(v.str() ==
          "{\n  \"depths\": [\n    0.0,\n    0.287,\n    1.009\n  ],\n  \"empty\": [],\n"
          "  \"none\": {}\n}\n");
}

TEST_CASE("what JSON cannot hold") {
    Value v = Value::array();
    v.add(std::nan("")).add(INFINITY).add(1e300);
    CHECK(v.str() == "[\n  null,\n  null,\n  1e+300\n]\n");
    CHECK(bw::json::quote("a \"b\"\n\\\x01") == "\"a \\\"b\\\"\\n\\\\\\u0001\"");
    CHECK_THROWS_AS(Value::array().put("k", 1), bw::InputError);
    CHECK_THROWS_AS(Value::object().add(1), bw::InputError);
}

TEST_CASE("a count is written as a count, a whole double with its point") {
    auto v = bw::json::Value::array();
    v.add(19).add(19.0).add(-3).add(0).add(27999.99999999).add(-1234567890.4);
    CHECK(v.str() == "[\n  19,\n  19.0,\n  -3,\n  0,\n  28000.0,\n  -1234567890.0\n]\n");
}

TEST_CASE("text is escaped as JSON wants") {
    auto v = bw::json::Value::array();
    v.add("tab\there")
        .add("two\nlines")
        .add("back\rup")
        .add("say \"so\" \\ there")
        .add(std::string("bell\x07"));
    CHECK(v.str() ==
          "[\n  \"tab\\there\",\n  \"two\\nlines\",\n  \"back\\rup\",\n"
          "  \"say \\\"so\\\" \\\\ there\",\n  \"bell\\u0007\"\n]\n");
}
