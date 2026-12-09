#ifndef AREX_DIRECTORY_SIZE_SCANNER_HPP
#define AREX_DIRECTORY_SIZE_SCANNER_HPP

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <span>

namespace arex {

class FsManager;

inline constexpr std::uint32_t
    directory_size_scanner_default_worker_count = 4;
inline constexpr std::size_t
    directory_size_scanner_node_initial_capacity = 65536;
inline constexpr std::size_t
    directory_size_scanner_name_pool_initial_capacity =
        1024 * 1024;
inline constexpr std::size_t
    directory_size_scanner_work_stack_initial_capacity = 16384;
inline constexpr std::size_t
    directory_size_scanner_event_batch_capacity = 512;
inline constexpr std::size_t
    directory_size_scanner_path_buffer_capacity = 4096;
inline constexpr std::size_t
    directory_size_scanner_ancestor_initial_capacity = 64;
inline constexpr std::size_t
    directory_size_scanner_local_names_initial_capacity = 8192;
inline constexpr std::size_t
    directory_size_scanner_local_children_initial_capacity = 256;

using DirectorySizeScanId = std::uint64_t;

enum class DirectorySizeEventType : std::uint8_t {
    Update = 0,
    Complete,
    Aborted,
    Failed
};

struct DirectorySizeEvent {
    DirectorySizeScanId scan_id{0};
    DirectorySizeEventType type{
        DirectorySizeEventType::Aborted
    };
    std::filesystem::path path{};
    std::uint64_t size{0};
    std::uint32_t max_depth{0};
    std::uint32_t subdirectory_count{0};
    std::uint32_t file_count{0};
    std::uint64_t loc_count{0};
    bool loc_ready{false};
};

struct DirectoryMetadataCache {
    std::uint64_t size{0};
    std::uint32_t max_depth{0};
    std::uint32_t subdirectory_count{0};
    std::uint32_t file_count{0};
    std::uint64_t loc_count{0};
    std::uint8_t ready{0};
    std::uint8_t loc_ready{0};
};

using DirectorySizeCallback =
    std::function<void(std::span<const DirectorySizeEvent>)>;

class DirectorySizeScanner {
public:
    explicit DirectorySizeScanner(
        FsManager& fs_manager,
        std::uint32_t worker_count =
            directory_size_scanner_default_worker_count
    );
    ~DirectorySizeScanner();

    DirectorySizeScanner(const DirectorySizeScanner&) = delete;
    DirectorySizeScanner& operator=(const DirectorySizeScanner&) =
        delete;
    DirectorySizeScanner(DirectorySizeScanner&&) noexcept = default;
    DirectorySizeScanner& operator=(DirectorySizeScanner&&) noexcept =
        default;

    [[nodiscard]] DirectorySizeScanId start(
        const std::filesystem::path& root,
        DirectorySizeCallback callback,
        bool include_loc = true
    );

    void abort() noexcept;
    void poll();
    [[nodiscard]] bool is_running() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> _implementation;
};

} // namespace arex

#endif // AREX_DIRECTORY_SIZE_SCANNER_HPP
