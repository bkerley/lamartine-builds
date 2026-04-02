#include "watcher.hpp"

#include <crow/logging.h>
#include <unistd.h>

#include <atomic>
#include <filesystem>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "doom/map.hpp"
#include "doom/pwad.hpp"
#include "doom/svg_writer.hpp"
#include "doom/udmf_parser.hpp"
#include "error_processor.hpp"
#include "util_rand.hpp"

// Define the static member
std::unique_ptr<WatcherImpl> Watcher::impl = nullptr;

const std::filesystem::path Watcher::incoming_subdir = "incoming";
const std::filesystem::path Watcher::enqueued_subdir = "1_enqueued";
const std::filesystem::path Watcher::processing_subdir = "2_processing";
const std::filesystem::path Watcher::finishing_subdir = "3_finishing";
const std::filesystem::path Watcher::completed_subdir = "completed";
const std::vector<std::filesystem::path> all_subdirs = {
    Watcher::incoming_subdir, Watcher::enqueued_subdir,
    Watcher::processing_subdir, Watcher::finishing_subdir,
    Watcher::completed_subdir};

class WatcherImpl {
public:
  WatcherImpl(const std::filesystem::path& base_dir)
      : base_directory(base_dir) {
    for (const auto& subdir : all_subdirs) {
      std::filesystem::path full_path = base_directory / subdir;
      std::filesystem::create_directories(full_path);
    }
  }

  ~WatcherImpl() { stop(); }

  void start() {
    should_continue_running = true;
    watcher_thread = std::thread([this]() { inner_start(); });
  }

  void stop() {
    // Stop watching the directory
    should_continue_running = false;
    if (watcher_thread.joinable()) { watcher_thread.join(); }
  }

  std::filesystem::path get_incoming_file_path() {
    return base_directory / Watcher::incoming_subdir /
           (std::to_string(time(nullptr)) + "-" + util_rand::rand_long_word() +
            ".wad");
  }

  std::filesystem::path get_completed_file_path() {
    return base_directory / Watcher::completed_subdir;
  }

  std::filesystem::path base_directory;

private:
  std::thread watcher_thread;
  std::atomic_bool should_continue_running{false};

  std::mutex workers_mutex;
  std::vector<std::future<void>> workers;

  void inner_start() {
    // do setup
    CROW_LOG_INFO << "Watcher on " << base_directory.string() << " is thread "
                  << gettid();

    return inner_loop();
  }

  void inner_loop() {
    std::filesystem::path incoming_path =
        base_directory / Watcher::incoming_subdir;
    while (should_continue_running) {
      // check incoming dir for new files
      for (const auto& entry :
           std::filesystem::directory_iterator(incoming_path)) {
        if (entry.is_regular_file()) {
          // found a new file, process it
          enqueue(entry.path());
        }
      }

      std::vector<std::future<void>> workers_keep;
      std::vector<std::future<void>> workers_deferred;

      std::string status_notes;

      // pump the futures
      workers_mutex.lock();
      for (auto it = workers.begin(); it != workers.end(); ++it) {
        auto status = it->wait_for(std::chrono::seconds(0));

        switch (status) {
          case std::future_status::ready:
            status_notes += 'r';
            it->get();
            break;
          case std::future_status::timeout:
            status_notes += 't';
            workers_keep.push_back(std::move(*it));
            break;
          case std::future_status::deferred:
            status_notes += 'd';
            workers_deferred.push_back(std::move(*it));
            break;
        }
      }
      workers.swap(workers_keep);
      workers_mutex.unlock();

      if (!status_notes.empty()) {
        CROW_LOG_DEBUG << "Worker status: " << status_notes
                       << " (r=ready t=timeout d=deferred), "
                       << std::to_string(workers.size()) << " active";
      }

      for (auto& worker : workers_deferred) {
        worker.get();
      }

      std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
  }

  void enqueue(const std::filesystem::path& file_path) {
    // Move the file to the enqueued subdir
    std::filesystem::path enqueued_path =
        base_directory / Watcher::enqueued_subdir / file_path.filename();
    std::filesystem::rename(file_path, enqueued_path);

    auto worker = std::async(std::launch::async, [this, enqueued_path]() {
      try {
        process_file(enqueued_path);
      } catch (const std::exception& e) {
        CROW_LOG_ERROR << "Error processing file " << enqueued_path.string()
                       << ": " << e.what();
      }
    });
    workers_mutex.lock();
    workers.push_back(std::move(worker));
    workers_mutex.unlock();
  }

  void process_file(const std::filesystem::path& enqueued_path) {
    using namespace doom;
    std::filesystem::path processing_path =
        base_directory / Watcher::processing_subdir / enqueued_path.filename();
    std::filesystem::rename(enqueued_path, processing_path);
    std::filesystem::path svg_path =
        base_directory / Watcher::finishing_subdir /
        enqueued_path.filename().replace_extension(".svg");
    std::filesystem::path completed_path =
        base_directory / Watcher::completed_subdir /
        enqueued_path.filename().replace_extension(".svg");

    try {
      Pwad p = Pwad(processing_path.string());
      CROW_LOG_DEBUG << processing_path.string() << " loaded pwad";
      const auto& textmap_entry = p.directory.get("TEXTMAP");
      UdmfParser parser(p.get_lump_content(textmap_entry));
      Map map = parser.map;

      CROW_LOG_INFO << processing_path.string()
                    << " parsed: " << std::to_string(map.vertices.size())
                    << " vertices, " << std::to_string(map.linedefs.size())
                    << " linedefs, " << std::to_string(map.sidedefs.size())
                    << " sidedefs, " << std::to_string(map.sectors.size())
                    << " sectors";

      SvgWriter* w = new SvgWriter(map, svg_path.string());
      CROW_LOG_INFO << processing_path.string() << " generating "
                    << svg_path.string();
      w->write();
      CROW_LOG_INFO << processing_path.string() << " did generate "
                    << svg_path.string();
      delete w;

      std::filesystem::rename(svg_path, completed_path);
      std::filesystem::remove(processing_path);
    } catch (const std::exception& e) {
      CROW_LOG_ERROR << processing_path.string() << " errored: " << e.what();
      // move to completed with .error extension
      std::filesystem::path error_path =
          base_directory / Watcher::completed_subdir /
          enqueued_path.filename().replace_extension(".error");
      std::filesystem::rename(processing_path, error_path);

      // Create error SVG
      try {
        error_processor::write_error_svg(enqueued_path);
      } catch (const std::exception& svg_error) {
        CROW_LOG_ERROR << processing_path.string()
                       << " failed to create error SVG: " << svg_error.what();
      }
    }
  }
};

Watcher::Watcher(const std::filesystem::path& base_dir) {
  if (nullptr == impl) {
    impl = std::make_unique<WatcherImpl>(base_dir);
    return;
  }

  if (base_dir == impl->base_directory) {
    return;
  } else {
    throw std::runtime_error("WatcherImpl base directory mismatch");
  }
}

Watcher::~Watcher() = default;
void Watcher::start() { impl->start(); }
void Watcher::stop() { impl->stop(); }

std::filesystem::path Watcher::get_incoming_file_path() {
  return impl->get_incoming_file_path();
}

std::filesystem::path Watcher::get_completed_file_path() {
  return impl->get_completed_file_path();
}

std::filesystem::path
Watcher::get_completed_file_path(const std::string given_filename) {
  return Watcher::get_completed_file_path() / given_filename;
}
