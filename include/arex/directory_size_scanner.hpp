#ifndef AREX_DIRECTORY_SIZE_SCANNER_HPP
#define AREX_DIRECTORY_SIZE_SCANNER_HPP

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <span>

namespace arex {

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
};

struct DirectoryMetadataCache {
    std::uint64_t size{0};
    std::uint32_t max_depth{0};
    std::uint32_t subdirectory_count{0};
    std::uint32_t file_count{0};
    std::uint8_t ready{0};
};

using DirectorySizeCallback =
    std::function<void(std::span<const DirectorySizeEvent>)>;

class DirectorySizeScanner {
public:
    explicit DirectorySizeScanner(
        std::uint32_t worker_count = 8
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
        DirectorySizeCallback callback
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
