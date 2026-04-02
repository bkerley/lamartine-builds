// Copyright (c) 2026 Cromulence
#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#include "../src/doom/map.hpp"
#include "../src/doom/pwad.hpp"
#include "../src/doom/svg_writer.hpp"
#include "../src/doom/udmf_parser.hpp"

using namespace doom;

TEST_CASE("analyzing simple map", "[pwad][udmf]") {
  std::string textmap = R"(
vertex {
    x = 0;
    y = 0;
}

vertex {
    x = 100;
    y = 200;
}

vertex {
    x = -50;
    y = 75;
}
sidedef {
    sector = 0;
}
sidedef {
    sector = 0;
}
sidedef {
    sector = 0;
}
sector {
    heightfloor = 0;
    heightceiling = 100;
    texturefloor = "floor0_1";
    textureceiling = "ceil1_1";
}
linedef {
    v1 = 0;
    v2 = 1;
    sidefront = 0;
}
linedef {
    v1 = 1;
    v2 = 2;
    sidefront = 1;
}
linedef {
    v1 = 2;
    v2 = 0;
    sidefront = 2;
}
)";

  UdmfParser parser(textmap);
  Map map = parser.map;

  REQUIRE(map.vertices.size() == 3);
  REQUIRE(map.linedefs.size() == 3);
  REQUIRE(map.sidedefs.size() == 3);
  REQUIRE(map.sectors.size() == 1);

  SECTION("Sector") {
    REQUIRE(map.sectors[0].heightfloor == 0);
    REQUIRE(map.sectors[0].heightceiling == 100);

    auto polygons = map.sectors[0].get_polygons(map);
    REQUIRE(polygons.size() == 1);
    REQUIRE(polygons[0].size() == 3);
  }

  SECTION("SVG writing") {
    using namespace std::string_literals;
    std::string svg_filename = "/tmp/simple-"s + std::to_string(time(nullptr)) +
                               "-" + std::to_string(rand() % 1000000) + ".svg";
    SvgWriter svg_writer(map, svg_filename);
    REQUIRE_NOTHROW(svg_writer.write());
    REQUIRE(std::filesystem::exists(svg_filename));
    std::filesystem::remove(svg_filename);
  }
}

TEST_CASE("analyzing udmf e1m1.wad", "[pwad][udmf]") {
  std::string wad_path = "_poller/udmf/e1m1.wad";
  Pwad pwad;
  Map map;

  REQUIRE_NOTHROW([&]() { pwad = {wad_path}; }());

  const auto& textmap_entry = pwad.directory.get("TEXTMAP");
  std::string textmap_content = pwad.get_lump_content(textmap_entry);

  REQUIRE_NOTHROW([&]() {
    UdmfParser parser(textmap_content);
    map = parser.map;
  }());

  REQUIRE(map.vertices.size() == 817);
  REQUIRE(map.linedefs.size() == 815);
  REQUIRE(map.sidedefs.size() == 1259);
  REQUIRE(map.sectors.size() == 134);

  SECTION("Sector polygons") {
    REQUIRE(map.sectors.size() == 134);
    for (auto& sector : map.sectors) {
      auto polygons = sector.get_polygons(map);
      REQUIRE(!polygons.empty());

      if (0 == sector.index) {
        REQUIRE(sector.heightfloor == -160);
        REQUIRE(sector.heightceiling == 376);
        REQUIRE(polygons.size() == 1);
        REQUIRE(polygons.at(0).size() == 12);
      }

      if (1 == sector.index) {
        REQUIRE(polygons.size() == 1);
        REQUIRE(polygons.at(0).size() == 9);
      }

      if (35 == sector.index) { REQUIRE(polygons.size() == 3); }

      if (90 == sector.index) {
        REQUIRE(polygons.size() == 2);
        REQUIRE(polygons.at(0).size() == 13);
        REQUIRE(polygons.at(1).size() == 6);
      }

      if (92 == sector.index) {
        REQUIRE(polygons.size() == 1);
        REQUIRE(polygons.at(0).size() == 3);
      }

      if ((122 == sector.index) || (123 == sector.index) ||
          (124 == sector.index) || (125 == sector.index)) {
        REQUIRE(sector.heightfloor == 264);
        REQUIRE(sector.heightceiling == 264);

        REQUIRE(polygons.size() == 1);
        REQUIRE(polygons.at(0).size() == 4);
      }
      for (const auto& polygon : polygons) {
        REQUIRE(polygon.size() >=
                3); // Polygons should have at least 3 vertices
      }
    }
  }

  SECTION("Linedefs") {
    Linedef& candidate = map.linedefs.at(562);
    REQUIRE(candidate.fsi == 826);
    REQUIRE(candidate.bsi.value() == 827);
  }

  SECTION("SVG writing") {
    using namespace std::string_literals;
    std::string svg_filename = "/tmp/e1m1-udmf-"s +
                               std::to_string(time(nullptr)) + "-" +
                               std::to_string(rand() % 1000000) + ".svg";
    SvgWriter svg_writer(map, svg_filename);
    REQUIRE_NOTHROW(svg_writer.write());
    REQUIRE(std::filesystem::exists(svg_filename));
    // std::filesystem::remove(svg_filename);
  }
}

TEST_CASE("analyzing udmf map31.wad", "[pwad][udmf]") {
  std::string wad_path = "_poller/udmf/map31.wad";
  Pwad pwad;
  Map map;

  REQUIRE_NOTHROW([&]() { pwad = {wad_path}; }());

  const auto& textmap_entry = pwad.directory.get("TEXTMAP");
  std::string textmap_content = pwad.get_lump_content(textmap_entry);

  REQUIRE_NOTHROW([&]() {
    UdmfParser parser(textmap_content);
    map = parser.map;
  }());

  REQUIRE(map.vertices.size() == 603);
  REQUIRE(map.linedefs.size() == 591);
  REQUIRE(map.sidedefs.size() == 914);
  REQUIRE(map.sectors.size() == 107);

  SECTION("Sector polygons") {
    for (auto& sector : map.sectors) {
      auto polygons = sector.get_polygons(map);
      REQUIRE(!polygons.empty());

      for (const auto& polygon : polygons) {
        REQUIRE(polygon.size() >=
                3); // Polygons should have at least 3 vertices
      }
    }
  }
}

TEST_CASE("analyzing udmf e3m6.wad", "[pwad][udmf]") {
  std::string wad_path = "_poller/udmf/e3m6.wad";
  Pwad pwad;
  Map map;

  REQUIRE_NOTHROW([&]() { pwad = {wad_path}; }());

  const auto& textmap_entry = pwad.directory.get("TEXTMAP");
  std::string textmap_content = pwad.get_lump_content(textmap_entry);

  REQUIRE_NOTHROW([&]() {
    UdmfParser parser(textmap_content);
    map = parser.map;
  }());

  REQUIRE(map.vertices.size() == 1119);
  REQUIRE(map.linedefs.size() == 1167);
  REQUIRE(map.sidedefs.size() == 1823);
  REQUIRE(map.sectors.size() == 191);

  SECTION("Sector polygons") {
    for (auto& sector : map.sectors) {
      auto polygons = sector.get_polygons(map);

      for (const auto& polygon : polygons) {
        REQUIRE(polygon.size() >=
                3); // Polygons should have at least 3 vertices
      }

      if (13 == sector.index) {
        REQUIRE(polygons.size() == 2);
        REQUIRE(polygons.at(0).size() == 14);
        REQUIRE(polygons.at(1).size() == 12);
      }

      if (110 == sector.index) {
        REQUIRE(polygons.size() == 0); // boof
      } else {
        REQUIRE(!polygons.empty());
      }
    }
  }
}

TEST_CASE("analyzing udmf/map07.wad", "[pwad][udmf]") {
  std::string wad_path = "_poller/udmf/map07.wad";
  Pwad pwad;
  Map map;

  REQUIRE_NOTHROW([&]() { pwad = {wad_path}; }());

  const auto& textmap_entry = pwad.directory.get("TEXTMAP");
  std::string textmap_content = pwad.get_lump_content(textmap_entry);

  REQUIRE_NOTHROW([&]() {
    UdmfParser parser(textmap_content);
    map = parser.map;
  }());

  REQUIRE(map.vertices.size() == 1238);
  REQUIRE(map.linedefs.size() == 1235);
  REQUIRE(map.sidedefs.size() == 1820);
  REQUIRE(map.sectors.size() == 236);

  SECTION("Sector polygons") {
    for (auto& sector : map.sectors) {
      auto polygons = sector.get_polygons(map);

      if (191 == sector.index) {
        REQUIRE(polygons.empty());
      } else {
        REQUIRE(!polygons.empty());
      }

      for (const auto& polygon : polygons) {
        REQUIRE(polygon.size() >=
                3); // Polygons should have at least 3 vertices
      }
    }
  }
}