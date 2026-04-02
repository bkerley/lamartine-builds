#pragma once

#include <cstdint>
#include <fstream>
#include <ios>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "map.hpp"
#include "udmf_parser.hpp"

namespace doom {

// Constants
extern const std::string PWAD_MAGIC;

// Exception classes
class NotPwadError : public std::runtime_error {
public:
  NotPwadError(const std::string& wad_kind);
};

class TooManyMapsError : public std::runtime_error {
public:
  TooManyMapsError(const std::string& telltale_name);
};

class MissingLumpError : public std::runtime_error {
public:
  MissingLumpError(const std::string& telltale_name);
};

// Forward declarations
class Header;
class Directory;
class DirectoryEntry;

// Binary reader utility class
class BinaryReader {
private:
  std::ifstream file;

public:
  BinaryReader(const std::string& filename);
  ~BinaryReader();

  void seek(std::streampos pos);
  uint32_t readUInt32();
  std::vector<uint8_t> readBytes(size_t count);
  std::string readString(size_t count);
  bool good() const;
};

class DirectoryEntry {
public:
  uint32_t start;
  uint32_t size;
  std::string name;

  // Default constructor
  DirectoryEntry() = default;

  // Constructor from BinaryReader
  DirectoryEntry(BinaryReader& reader);

  // Copy constructor
  DirectoryEntry(const DirectoryEntry& other) = default;

  // Move constructor
  DirectoryEntry(DirectoryEntry&& other) = default;

  // Copy assignment operator
  DirectoryEntry& operator=(const DirectoryEntry& other) = default;

  // Move assignment operator
  DirectoryEntry& operator=(DirectoryEntry&& other) = default;
};

class Directory {
private:
  std::unordered_map<std::string, DirectoryEntry> entries;

public:
  Directory(BinaryReader& reader, uint32_t directory_location,
            uint32_t lump_count);
  Directory() = default;

  bool has(const std::string& lump_name) const;
  const DirectoryEntry& get(const std::string& lump_name) const;
};

class Header {
public:
  std::string wad_kind;
  uint32_t lump_count;
  uint32_t directory_location;

  Header(BinaryReader& reader);
  Header() = default;
};

class PwadMap : public Map {
public:
  PwadMap(BinaryReader& reader, const Directory& directory);
};

class Pwad {
public:
  std::string filename;
  Header header;
  Directory directory;
  std::unique_ptr<Map> map;

  Pwad(const std::string& filename);
  Pwad(){};

  // Method to read raw lump content
  std::string get_lump_content(const DirectoryEntry& entry) const;
};
} // namespace doom