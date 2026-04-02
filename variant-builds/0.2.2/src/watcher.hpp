#pragma once

#include <filesystem>
#include <memory>

class WatcherImpl;

class Watcher {
public:
  Watcher(const std::filesystem::path& base_dir);
  ~Watcher();

  void start();
  void stop();
  static std::filesystem::path get_incoming_file_path();
  static std::filesystem::path get_completed_file_path();
  static std::filesystem::path
  get_completed_file_path(const std::string given_filename);

  const static std::filesystem::path incoming_subdir;
  const static std::filesystem::path enqueued_subdir;
  const static std::filesystem::path processing_subdir;
  const static std::filesystem::path finishing_subdir;
  const static std::filesystem::path completed_subdir;

private:
  static std::unique_ptr<WatcherImpl> impl;
};
