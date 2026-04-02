// Copyright (c) 2026 Cromulence
#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <stdexcept>

#include "../src/doom/pwad.hpp"

using namespace doom;

TEST_CASE("loading dm01-classic.wad", "[pwad][classic]") {
  std::string wad_path = "_poller/classic/dm01.wad";

  SECTION("File exists") { REQUIRE(std::filesystem::exists(wad_path)); }

  SECTION("Basic PWAD loading") {
    Pwad pwad;
    REQUIRE_NOTHROW([&]() { pwad = {wad_path}; }());

    // Basic validation that we loaded something
    REQUIRE(pwad.filename == wad_path);
    REQUIRE(pwad.header.wad_kind == "PWAD");
    REQUIRE(pwad.header.lump_count > 0);
  }

  SECTION("Directory contains expected lumps") {
    Pwad pwad(wad_path);

    // E1M1 should have basic map lumps
    REQUIRE(pwad.directory.has("THINGS"));
    REQUIRE(pwad.directory.has("LINEDEFS"));
    REQUIRE(pwad.directory.has("SIDEDEFS"));
    REQUIRE(pwad.directory.has("VERTEXES"));
    REQUIRE(pwad.directory.has("SEGS"));
    REQUIRE(pwad.directory.has("SSECTORS"));
    REQUIRE(pwad.directory.has("NODES"));
    REQUIRE(pwad.directory.has("SECTORS"));
    REQUIRE(pwad.directory.has("REJECT"));
    REQUIRE(pwad.directory.has("BLOCKMAP"));
  }

  SECTION("Can access directory entries") {
    Pwad pwad(wad_path);

    const auto& vertexes_entry = pwad.directory.get("VERTEXES");
    REQUIRE(vertexes_entry.name == "VERTEXES");
    REQUIRE(vertexes_entry.size > 0);
    REQUIRE(vertexes_entry.start > 0);

    const auto& linedefs_entry = pwad.directory.get("LINEDEFS");
    REQUIRE(linedefs_entry.name == "LINEDEFS");
    REQUIRE(linedefs_entry.size > 0);

    const auto& sectors_entry = pwad.directory.get("SECTORS");
    REQUIRE(sectors_entry.name == "SECTORS");
    REQUIRE(sectors_entry.size > 0);
  }

  SECTION("Map object is created") {
    Pwad pwad(wad_path);

    // Should have created a map object
    REQUIRE(pwad.map != nullptr);
  }

  SECTION("Header information is valid") {
    Pwad pwad(wad_path);

    // Should be a reasonable number of lumps for E1M1
    REQUIRE(pwad.header.lump_count >= 10);  // At least the basic map lumps
    REQUIRE(pwad.header.lump_count < 1000); // But not an unreasonable amount

    // Directory location should be reasonable
    REQUIRE(pwad.header.directory_location > 12); // At least past the header
  }

  SECTION("Can query non-existent lumps") {
    Pwad pwad(wad_path);

    REQUIRE_FALSE(pwad.directory.has("NONEXISTENT"));
    REQUIRE_THROWS_AS(pwad.directory.get("NONEXISTENT"), MissingLumpError);
  }
}

TEST_CASE("loading e1m1-udmf.wad", "[pwad][udmf]") {
  std::string wad_path = "_poller/udmf/e1m1.wad";

  SECTION("File exists") { REQUIRE(std::filesystem::exists(wad_path)); }

  SECTION("Basic PWAD loading") {
    REQUIRE_NOTHROW([&]() {
      Pwad pwad(wad_path);

      // Basic validation that we loaded something
      REQUIRE(pwad.filename == wad_path);
      REQUIRE(pwad.header.wad_kind == "PWAD");
      REQUIRE(pwad.header.lump_count > 0);
    }());
  }

  SECTION("Directory contains expected lumps") {
    Pwad pwad(wad_path);

    // E1M1 should have basic map lumps
    REQUIRE(pwad.directory.has("TEXTMAP"));
  }

  SECTION("Can access directory entries") {
    Pwad pwad(wad_path);
    const auto& textmap_entry = pwad.directory.get("TEXTMAP");
    REQUIRE(textmap_entry.name == "TEXTMAP");
    REQUIRE(textmap_entry.size > 0);
    REQUIRE(textmap_entry.start > 0);
  }

  SECTION("Map object is created") {
    Pwad pwad(wad_path);

    // Should have created a map object
    REQUIRE(pwad.map != nullptr);
  }

  SECTION("Header information is valid") {
    Pwad pwad(wad_path);

    // Should be a reasonable number of lumps for E1
  }
}

TEST_CASE("PWAD error handling with invalid file", "[pwad][error]") {
  SECTION("Non-existent file") {
    REQUIRE_THROWS_AS(Pwad("nonexistent.wad"), std::runtime_error);
  }
}
