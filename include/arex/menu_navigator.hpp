#ifndef AREX_MENU_NAVIGATOR_HPP
#define AREX_MENU_NAVIGATOR_HPP

#include <arex/directory_scanner.hpp>
#include <arex/fs_manager.hpp>
#include <arex/directory_size_scanner.hpp>
#include <arex/file_previewer.hpp>
#include <arex/kernels/keyboard_kernel.hpp>
#include <arex/terminal_canvas.hpp>

#include <filesystem>
#include <span>
#include <utility>
#include <unordered_map>
#include <vector>
#include <arex/options_state.hpp>

namespace arex {

enum class MenuEventType : std::uint8_t {
    Handled = 0,
    Exit,
    OpenFileActions,
    OpenDirectoryActions,
    OpenTerminalInput,
    OpenNewFileInput,
    OpenNewDirectoryInput,
    OpenDeleteFileInput,
    OpenDeleteDirectoryInput,
    CloseActions,
    OpenOptions,
    CloseOptions
};

struct MenuEvent {
    MenuEventType type{MenuEventType::Handled};
    std::filesystem::path target{};
};

class MenuNavigator {
public:
    MenuNavigator();
    ~MenuNavigator() = default;

    MenuNavigator(const MenuNavigator&) = delete;
    MenuNavigator& operator=(const MenuNavigator&) = delete;
    MenuNavigator(MenuNavigator&&) noexcept = default;
    MenuNavigator& operator=(MenuNavigator&&) noexcept = default;

    [[nodiscard]] bool initialize(int argc, char** argv);
    void render();
    MenuEvent handle_key(kernels::KeyCode key);
    [[nodiscard]] bool poll_directory_size_updates();
    void refresh();
    void leave_alternate_screen();

    [[nodiscard]] bool running() const noexcept;
    [[nodiscard]] TerminalCanvas& canvas() noexcept;
    [[nodiscard]] kernels::KeyboardKernel& keyboard_kernel() noexcept;
    [[nodiscard]] DirectoryScanner& scanner() noexcept;
    [[nodiscard]] std::filesystem::path& current_dir() noexcept;
    [[nodiscard]] const std::filesystem::path& current_dir() const noexcept;
    [[nodiscard]] std::vector<DirectoryItem>& scanned_items() noexcept;
    [[nodiscard]] RenderState& render_state() noexcept;
    [[nodiscard]] std::size_t& selected_index() noexcept;
    [[nodiscard]] OptionsState& options_state() noexcept;
    [[nodiscard]] FsManager& fs_manager() noexcept;

private:
    void update_render_menu();
    void update_preview();
    void recalculate_column_layout() noexcept;
    void open_preview_zoom();
    void close_preview_zoom();
    [[nodiscard]] std::size_t zoom_preview_visible_rows() const noexcept;
    void reconcile_directory_size_scan();
    void abort_directory_size_scan() noexcept;
    void abort_directory_size_scan_keep_cache() noexcept;
    void apply_directory_size_events(
        std::span<const DirectorySizeEvent> events
    );
    void recalculate_size_viewer_metrics() noexcept;
    [[nodiscard]] std::uint32_t directory_id_for_path(
        const std::filesystem::path& path
    );
    void assign_directory_ids();
    void ensure_directory_size_capacity(
        std::uint32_t directory_id
    );

    FsManager _fs_manager;
    TerminalCanvas _canvas;
    kernels::KeyboardKernel _keyboard_kernel;
    DirectoryScanner _scanner;
    DirectorySizeScanner _directory_size_scanner;
    FilePreviewer _previewer;
    std::vector<DirectoryItem> _scanned_items;
    std::vector<char> _preview_buffer;
    RenderState _render_state;
    std::filesystem::path _current_dir;
    std::filesystem::path _initial_root;
    std::filesystem::path _directory_size_root;
    std::unordered_map<
        std::filesystem::path,
        std::uint32_t
    > _directory_id_by_path;
    std::vector<DirectoryMetadataCache> _directory_metadata_cache;
    std::vector<std::size_t> _directory_menu_indices;
    std::vector<std::uint32_t> _active_directory_ids;
    std::uint32_t _next_directory_id{1};
    DirectorySizeScanId _directory_size_scan_id{0};
    bool _directory_size_complete{false};
    bool _directory_loc_complete{false};
    bool _directory_size_menu_changed{false};
    bool _directory_size_cache_initialized{false};
    bool _directory_scan_includes_loc{false};
    std::size_t _selected_index{0};
    std::vector<std::string> _return_selection_names;
    bool _running{true};
};

} // namespace arex

#endif // AREX_MENU_NAVIGATOR_HPP
