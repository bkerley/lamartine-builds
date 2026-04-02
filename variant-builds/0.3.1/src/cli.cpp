#include <filesystem>
#include <iostream>
#include <string>

#include "doom/map.hpp"
#include "doom/pwad.hpp"
#include "doom/svg_writer.hpp"
#include "doom/udmf_parser.hpp"

void print_usage(const char* program_name) {
  std::cerr << "Usage: " << program_name << " <input.wad> <output.svg>"
            << std::endl;
  std::cerr << "Convert a UDMF WAD file to an SVG map visualization"
            << std::endl;
}

int main(int argc, char* argv[]) {
  if (argc != 3) {
    print_usage(argv[0]);
    return 1;
  }

  std::string input_path = argv[1];
  std::string output_path = argv[2];

  // Check if input file exists
  if (!std::filesystem::exists(input_path)) {
    std::cerr << "Error: Input file '" << input_path << "' does not exist"
              << std::endl;
    return 1;
  }

  // Check if input file is a regular file
  if (!std::filesystem::is_regular_file(input_path)) {
    std::cerr << "Error: Input '" << input_path << "' is not a regular file"
              << std::endl;
    return 1;
  }

  try {
    using namespace doom;

    // Load the PWAD file
    std::cout << "Loading PWAD: " << input_path << std::endl;
    Pwad p = Pwad(input_path);

    // Get the TEXTMAP entry for UDMF format
    const auto& textmap_entry = p.directory.get("TEXTMAP");

    // Parse the UDMF data
    std::cout << "Parsing UDMF data..." << std::endl;
    UdmfParser parser(p.get_lump_content(textmap_entry));
    Map map = parser.map;

    std::cout << "Parsed map with:" << std::endl;
    std::cout << "  " << map.vertices.size() << " vertices" << std::endl;
    std::cout << "  " << map.linedefs.size() << " linedefs" << std::endl;
    std::cout << "  " << map.sidedefs.size() << " sidedefs" << std::endl;
    std::cout << "  " << map.sectors.size() << " sectors" << std::endl;

    // Generate SVG
    std::cout << "Generating SVG: " << output_path << std::endl;
    SvgWriter* w = new SvgWriter(map, output_path);
    w->write();
    delete w;

    std::cout << "Successfully generated " << output_path << std::endl;
    return 0;

  } catch (const std::exception& e) {
    std::cerr << "Error processing file: " << e.what() << std::endl;
    return 1;
  }
}
