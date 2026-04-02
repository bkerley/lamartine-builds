#include "pwad.hpp"

#include <algorithm>

namespace doom {

// Constants
const std::string PWAD_MAGIC = "PWAD";

// Exception class implementations
NotPwadError::NotPwadError(const std::string& wad_kind)
    : std::runtime_error("expected PWAD but got " + wad_kind) {}

TooManyMapsError::TooManyMapsError(const std::string& telltale_name)
    : std::runtime_error("multiple " + telltale_name +
                         " lumps, expected only one") {}

MissingLumpError::MissingLumpError(const std::string& telltale_name)
    : std::runtime_error("needed but couldn't find " + telltale_name +
                         " lump") {}

// BinaryReader implementation
BinaryReader::BinaryReader(const std::string& filename) {
  file.open(filename, std::ios::binary);
  if (!file.is_open()) {
    throw std::runtime_error("Failed to open file: " + filename);
  }
}

BinaryReader::~BinaryReader() {
  if (file.is_open()) { file.close(); }
}

void BinaryReader::seek(std::streampos pos) { file.seekg(pos); }

uint32_t BinaryReader::readUInt32() {
  uint32_t value;
  file.read(reinterpret_cast<char*>(&value), sizeof(value));
  return value;
}

std::vector<uint8_t> BinaryReader::readBytes(size_t count) {
  std::vector<uint8_t> buffer(count);
  file.read(reinterpret_cast<char*>(buffer.data()), count);
  return buffer;
}

std::string BinaryReader::readString(size_t count) {
  auto bytes = readBytes(count);
  std::string result(bytes.begin(), bytes.end());
  // Remove null terminators
  result.erase(std::find(result.begin(), result.end(), '\0'), result.end());
  return result;
}

bool BinaryReader::good() const { return file.good(); }

// DirectoryEntry implementation
DirectoryEntry::DirectoryEntry(BinaryReader& reader) {
  start = reader.readUInt32();
  size = reader.readUInt32();
  name = reader.readString(8);
}

// Directory implementation
Directory::Directory(BinaryReader& reader, uint32_t directory_location,
                     uint32_t lump_count) {
  reader.seek(directory_location);
  for (uint32_t i = 0; i < lump_count; i++) {
    DirectoryEntry entry(reader);
    if (entries.find(entry.name) != entries.end()) {
      throw TooManyMapsError(entry.name);
    }
    entries[entry.name] = entry;
  }
}

bool Directory::has(const std::string& lump_name) const {
  return entries.find(lump_name) != entries.end();
}

const DirectoryEntry& Directory::get(const std::string& lump_name) const {
  auto it = entries.find(lump_name);
  if (it == entries.end()) { throw MissingLumpError(lump_name); }
  return it->second;
}

// Header implementation
Header::Header(BinaryReader& reader) {
  reader.seek(0);
  wad_kind = reader.readString(4);
  lump_count = reader.readUInt32();
  directory_location = reader.readUInt32();

  if (wad_kind != PWAD_MAGIC) { throw NotPwadError(wad_kind); }
}

// PwadMap implementation
PwadMap::PwadMap(BinaryReader& reader, const Directory& directory) {
  // Load LINEDEFS
  if (directory.has("LINEDEFS")) {
    const auto& linedefs_dir = directory.get("LINEDEFS");
    reader.seek(linedefs_dir.start);
    // TODO: Implement Linedefs parsing
    // auto linedefs_lump = Linedefs(reader, linedefs_dir.size);
  }

  // Load SIDEDEFS
  if (directory.has("SIDEDEFS")) {
    const auto& sidedefs_dir = directory.get("SIDEDEFS");
    reader.seek(sidedefs_dir.start);
    // TODO: Implement Sidedefs parsing
    // auto sidedefs_lump = Sidedefs(reader, sidedefs_dir.size);
  }

  // Load VERTEXES
  if (directory.has("VERTEXES")) {
    const auto& vertexes_dir = directory.get("VERTEXES");
    reader.seek(vertexes_dir.start);
    // TODO: Implement Vertexes parsing
    // auto vertexes_lump = Vertexes(reader, vertexes_dir.size);
  }

  // Load SECTORS
  if (directory.has("SECTORS")) {
    const auto& sectors_dir = directory.get("SECTORS");
    reader.seek(sectors_dir.start);
    // TODO: Implement Sectors parsing
    // auto sectors_lump = Sectors(reader, sectors_dir.size);
  }
}

// Pwad implementation
Pwad::Pwad(const std::string& filename)
    : filename(filename),
      header([&filename]() {
        BinaryReader reader(filename);
        return Header(reader);
      }()),
      directory([&filename, this]() {
        BinaryReader reader(filename);
        return Directory(reader, header.directory_location, header.lump_count);
      }()) {

  BinaryReader reader(filename);

  if (directory.has("TEXTMAP")) {
    const auto& udmf_dir = directory.get("TEXTMAP");
    reader.seek(udmf_dir.start);
    std::string udmf_lump = reader.readString(udmf_dir.size);
    UdmfParser parser(udmf_lump);
    map = std::make_unique<Map>(parser.map);
  } else {
    map = std::make_unique<PwadMap>(reader, directory);
  }
}

std::string Pwad::get_lump_content(const DirectoryEntry& entry) const {
  BinaryReader reader(filename);
  reader.seek(entry.start);
  return reader.readString(entry.size);
}

} // namespace doom
