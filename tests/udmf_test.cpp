// Copyright (c) 2026 Cromulence
#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <stdexcept>

#include "../src/doom/pwad.hpp"
#include "../src/doom/udmf_parser.hpp"

using namespace doom;

TEST_CASE("parsing udmf e1m1.wad", "[pwad][udmf]") {
  std::string wad_path = "_poller/udmf/e1m1.wad";

  SECTION("Basic loading") {
    REQUIRE(std::filesystem::exists(wad_path));

    Pwad pwad;

    REQUIRE_NOTHROW([&]() { pwad = {wad_path}; }());

    REQUIRE(pwad.filename == wad_path);
    REQUIRE(pwad.header.wad_kind == "PWAD");
    REQUIRE(pwad.header.lump_count > 0);

    const auto& textmap_entry = pwad.directory.get("TEXTMAP");
    REQUIRE(textmap_entry.name == "TEXTMAP");
    REQUIRE(textmap_entry.size > 0);
    REQUIRE(textmap_entry.start > 0);
  }

  SECTION("Parse TEXTMAP with UdmfParser") {
    Pwad pwad(wad_path);

    const auto& textmap_entry = pwad.directory.get("TEXTMAP");
    std::string textmap_content = pwad.get_lump_content(textmap_entry);

    Map map;

    REQUIRE_NOTHROW([&]() {
      UdmfParser parser(textmap_content);
      map = parser.map;
    }());

    // Basic validation that parsing worked
    REQUIRE(map.vertices.size() == 817);
    REQUIRE(map.linedefs.size() == 815);
    REQUIRE(map.sidedefs.size() == 1259);
    REQUIRE(map.sectors.size() == 134);
  }
}

TEST_CASE("UDMF Parser Basic Functionality", "[udmf][parser]") {

  SECTION("Parse simple vertex") {
    std::string textmap = R"(
vertex {
    x = 64.0;
    y = 128.0;
}
)";

    UdmfParser parser(textmap);
    REQUIRE(parser.map.vertices.size() == 1);
    REQUIRE(parser.map.vertices[0].x == 64.0);
    REQUIRE(parser.map.vertices[0].y == 128.0);
  }

  SECTION("Parse multiple vertices") {
    std::string textmap = R"(
vertex {
    x = 0.0;
    y = 0.0;
}

vertex {
    x = 100.0;
    y = 200.0;
}

vertex {
    x = -50.5;
    y = 75.25;
}
)";

    UdmfParser parser(textmap);
    REQUIRE(parser.map.vertices.size() == 3);

    REQUIRE(parser.map.vertices[0].x == 0.0);
    REQUIRE(parser.map.vertices[0].y == 0.0);

    REQUIRE(parser.map.vertices[1].x == 100.0);
    REQUIRE(parser.map.vertices[1].y == 200.0);

    REQUIRE(parser.map.vertices[2].x == -50.5);
    REQUIRE(parser.map.vertices[2].y == 75.25);
  }
}
