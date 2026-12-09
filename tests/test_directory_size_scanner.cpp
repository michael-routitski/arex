#include <arex/directory_size_scanner.hpp>
#include <arex/fs_manager.hpp>
#include <arex/settings.hpp>

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

namespace {

std::filesystem::path make_temp_directory() {
    const auto base =
        std::filesystem::temp_directory_path();
    const auto path =
        base /
        ("arex_directory_size_" +
         std::to_string(
             std::chrono::steady_clock::now()
                 .time_since_epoch()
                 .count()
         ));
    std::filesystem::create_directories(path);
    return path;
}

void write_file(
    const std::filesystem::path& path,
    const std::string& contents
) {
    std::ofstream stream(path, std::ios::binary);
    stream.write(
        contents.data(),
        static_cast<std::streamsize>(contents.size())
    );
}

} // namespace

int main() {
    const std::filesystem::path root = make_temp_directory();
    const std::filesystem::path nested = root / "nested";
    const std::filesystem::path deep = nested / "deep";
    std::filesystem::create_directories(nested);
    std::filesystem::create_directories(deep);

    write_file(root / "root.bin", "12345");
    write_file(nested / "child.bin", "abcdefgh");
    write_file(deep / "deep.bin", "xy");
    write_file(root / "root.cpp", "a\n\n// b\n");
    write_file(nested / "child.cpp", "x\ny\n");
    write_file(deep / "deep.cpp", "z\n");

    arex::settings().set_loc_scan_include_comments_check(false);

    std::error_code symlink_error;
    std::filesystem::create_symlink(
        root / "root.bin",
        root / "ignored-link",
        symlink_error
    );

    arex::FsManager fs_manager;
    arex::DirectorySizeScanner scanner(fs_manager, 4);
    std::vector<arex::DirectorySizeEvent> events;
    std::thread::id poll_thread_id{};

    const arex::DirectorySizeScanId scan_id =
        scanner.start(
            root,
            [&events, &poll_thread_id](
                std::span<const arex::DirectorySizeEvent> batch
            ) {
                poll_thread_id = std::this_thread::get_id();
                events.insert(
                    events.end(),
                    batch.begin(),
                    batch.end()
                );
            }
        );

    const std::thread::id caller_thread_id =
        std::this_thread::get_id();
    bool complete = false;
    for (std::size_t i = 0; i < 1000 && !complete; ++i) {
        scanner.poll();
        for (const arex::DirectorySizeEvent& event : events) {
            if (event.scan_id == scan_id &&
                event.type ==
                    arex::DirectorySizeEventType::Complete) {
                complete = true;
            }
        }
        if (!complete) {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1)
            );
        }
    }

    assert(complete);
    assert(poll_thread_id == caller_thread_id);

    std::uint64_t nested_size = 0;
    std::uint32_t nested_depth = 0;
    std::uint32_t nested_subdirectories = 0;
    std::uint32_t nested_files = 0;
    std::uint64_t nested_loc = 0;
    std::uint64_t root_size = 0;
    std::uint32_t root_depth = 0;
    std::uint32_t root_subdirectories = 0;
    std::uint32_t root_files = 0;
    bool nested_event_seen = false;
    bool deep_event_seen = false;
    std::uint32_t deep_depth = 0;
    std::uint32_t deep_subdirectories = 0;
    std::uint32_t deep_files = 0;
    std::uint64_t deep_loc = 0;
    std::uint64_t root_loc = 0;
    for (const arex::DirectorySizeEvent& event : events) {
        if (event.scan_id != scan_id) {
            continue;
        }
        if (event.type ==
            arex::DirectorySizeEventType::Update &&
            event.path == nested) {
            nested_size = event.size;
            nested_depth = event.max_depth;
            nested_subdirectories = event.subdirectory_count;
            nested_files = event.file_count;
            nested_loc = event.loc_count;
            nested_event_seen = true;
        }
        if (event.type ==
            arex::DirectorySizeEventType::Update &&
            event.path == deep) {
            deep_event_seen = true;
            deep_depth = event.max_depth;
            deep_subdirectories = event.subdirectory_count;
            deep_files = event.file_count;
            deep_loc = event.loc_count;
        }
        if (event.type ==
            arex::DirectorySizeEventType::Complete) {
            root_size = event.size;
            root_depth = event.max_depth;
            root_subdirectories = event.subdirectory_count;
            root_files = event.file_count;
            root_loc = event.loc_count;
        }
    }
    assert(nested_event_seen);
    assert(deep_event_seen);
    assert(nested_size == 16);
    assert(nested_depth == 1);
    assert(nested_subdirectories == 1);
    assert(nested_files == 4);
    assert(deep_depth == 0);
    assert(deep_subdirectories == 0);
    assert(deep_files == 2);
    assert(nested_loc == 3);
    assert(deep_loc == 1);
    assert(root_loc == 5);
    assert(root_size == 29);
    assert(root_depth == 2);
    assert(root_subdirectories == 2);
    assert(root_files == 6);

    std::vector<arex::DirectorySizeEvent> metadata_only_events;
    const arex::DirectorySizeScanId metadata_only_scan =
        scanner.start(
            root,
            [&metadata_only_events](
                std::span<const arex::DirectorySizeEvent> batch
            ) {
                metadata_only_events.insert(
                    metadata_only_events.end(),
                    batch.begin(),
                    batch.end()
                );
            },
            false
        );
    bool metadata_only_complete = false;
    for (std::size_t i = 0;
         i < 1000 && !metadata_only_complete;
         ++i) {
        scanner.poll();
        for (const arex::DirectorySizeEvent& event :
             metadata_only_events) {
            if (event.scan_id == metadata_only_scan &&
                event.type ==
                    arex::DirectorySizeEventType::Complete) {
                metadata_only_complete = true;
                assert(event.loc_count == 0);
                assert(!event.loc_ready);
            }
        }
        if (!metadata_only_complete) {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1)
            );
        }
    }
    assert(metadata_only_complete);

    const arex::DirectorySizeScanId abort_scan =
        scanner.start(
            root,
            [](std::span<const arex::DirectorySizeEvent>) {}
        );
    scanner.abort();
    assert(!scanner.is_running());
    scanner.poll();
    assert(abort_scan != 0);

    const std::filesystem::path empty_directory =
        root / "empty";
    std::filesystem::create_directory(empty_directory);
    std::vector<arex::DirectorySizeEvent> empty_events;
    const arex::DirectorySizeScanId empty_scan =
        scanner.start(
            empty_directory,
            [&empty_events](
                std::span<const arex::DirectorySizeEvent> batch
            ) {
                empty_events.insert(
                    empty_events.end(),
                    batch.begin(),
                    batch.end()
                );
            }
        );
    bool empty_complete = false;
    for (std::size_t i = 0;
         i < 1000 && !empty_complete;
         ++i) {
        scanner.poll();
        for (const arex::DirectorySizeEvent& event : empty_events) {
            if (event.scan_id == empty_scan &&
                event.type ==
                    arex::DirectorySizeEventType::Complete &&
                event.size == 0) {
                empty_complete = true;
            }
        }
        if (!empty_complete) {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1)
            );
        }
    }
    assert(empty_complete);

    std::vector<arex::DirectorySizeEvent> failed_events;
    const arex::DirectorySizeScanId failed_scan =
        scanner.start(
            root / "root.bin",
            [&failed_events](
                std::span<const arex::DirectorySizeEvent> batch
            ) {
                failed_events.insert(
                    failed_events.end(),
                    batch.begin(),
                    batch.end()
                );
            }
        );
    bool failed = false;
    for (std::size_t i = 0;
         i < 1000 && !failed;
         ++i) {
        scanner.poll();
        for (const arex::DirectorySizeEvent& event : failed_events) {
            if (event.scan_id == failed_scan &&
                event.type ==
                    arex::DirectorySizeEventType::Failed) {
                failed = true;
            }
        }
        if (!failed) {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1)
            );
        }
    }
    assert(failed);

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
    return 0;
}
