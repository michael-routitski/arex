#include <arex/directory_size_scanner.hpp>
#include <arex/fs_manager.hpp>
#include <arex/settings.hpp>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <limits>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace arex {

namespace {

constexpr std::uint32_t NULL_INDEX =
    std::numeric_limits<std::uint32_t>::max();

} // namespace

struct DirectorySizeScanner::Implementation {
    struct DirNode {
        std::uint64_t direct_size{0};
        std::uint64_t recursive_size{0};
        std::uint64_t recursive_loc_count{0};
        std::uint32_t max_depth{0};
        std::uint32_t subdirectory_count{0};
        std::uint32_t file_count{0};
        std::uint32_t parent{NULL_INDEX};
        std::uint32_t first_child{NULL_INDEX};
        std::uint32_t next_sibling{NULL_INDEX};
        std::uint32_t name_offset{0};
        std::uint32_t pending_children{0};
        std::uint16_t name_len{0};
        bool complete{false};
    };

    struct WorkItem {
        DirectorySizeScanId scan_id{0};
        std::uint32_t node_index{NULL_INDEX};
        bool include_loc{false};
    };

    struct LocalChild {
        std::uint32_t name_offset{0};
        std::uint16_t name_len{0};
    };

    explicit Implementation(
        FsManager& fs_manager,
        std::uint32_t worker_count
    ) : _fs_manager(&fs_manager) {
        const std::uint32_t normalized_worker_count =
            normalize_worker_count(worker_count);
        _workers.reserve(normalized_worker_count);
        for (std::uint32_t i = 0;
             i < normalized_worker_count;
             ++i) {
            _workers.emplace_back([this] {
                worker_loop();
            });
        }
    }

    ~Implementation() {
        {
            std::lock_guard lock(_mutex);
            _shutting_down = true;
            _is_running = false;
            _active_scan_id.store(0);
            _work_stack.clear();
            _events.clear();
        }
        _condition.notify_all();
    }

    [[nodiscard]] static std::uint32_t normalize_worker_count(
        std::uint32_t requested
    ) noexcept {
        const std::uint32_t hardware =
            std::thread::hardware_concurrency();
        std::uint32_t count =
            requested > 0 ? requested : 1U;
        if (hardware > 0) {
            count = std::min(count, hardware);
        }
        return std::max(count, 1U);
    }

    [[nodiscard]] DirectorySizeScanId start(
        const std::filesystem::path& root,
        DirectorySizeCallback callback,
        bool include_loc
    ) {
        std::lock_guard lock(_mutex);
        abort_locked();

        ++_next_scan_id;
        if (_next_scan_id == 0) {
            ++_next_scan_id;
        }

        _active_scan_id.store(_next_scan_id);
        _callback = std::move(callback);
        _root_path = root.empty()
            ? std::filesystem::path(".")
            : root;
        _root_path = _root_path.lexically_normal();
        while (_root_path != _root_path.root_path() &&
               _root_path.string().size() > 1 &&
               _root_path.string().back() == '/') {
            std::string root_string = _root_path.string();
            root_string.pop_back();
            _root_path = std::filesystem::path(root_string);
        }

        _nodes.clear();
        _nodes.reserve(
            directory_size_scanner_node_initial_capacity
        );
        _nodes.push_back(DirNode{});
        _name_pool.clear();
        _name_pool.reserve(
            directory_size_scanner_name_pool_initial_capacity
        );
        _work_stack.clear();
        _work_stack.reserve(
            directory_size_scanner_work_stack_initial_capacity
        );
        _work_stack.push_back(WorkItem{
            .scan_id = _active_scan_id.load(),
            .node_index = 0,
            .include_loc = include_loc
        });
        _active_tasks = 1;
        _root_device = 0;
        _is_running = true;
        _active_include_loc = include_loc;

        _condition.notify_all();
        return _active_scan_id.load();
    }

    void abort() noexcept {
        try {
            std::lock_guard lock(_mutex);
            abort_locked();
            _condition.notify_all();
        } catch (...) {
        }
    }

    void abort_locked() noexcept {
        _active_scan_id.store(0);
        _is_running = false;
        _active_tasks = 0;
        _work_stack.clear();
        _events.clear();
        _callback = {};
        _root_device = 0;
        _active_include_loc = false;
    }

    void poll() {
        DirectorySizeCallback callback;
        std::vector<DirectorySizeEvent> batch;
        batch.reserve(
            directory_size_scanner_event_batch_capacity
        );

        {
            std::lock_guard lock(_mutex);
            if (_events.empty()) {
                return;
            }
            callback = _callback;
            const std::size_t count =
                std::min(_events.size(), batch.capacity());
            batch.reserve(count);
            for (std::size_t i = 0; i < count; ++i) {
                batch.push_back(std::move(_events.front()));
                _events.pop_front();
            }
        }

        if (callback) {
            callback(std::span<const DirectorySizeEvent>(
                batch.data(),
                batch.size()
            ));
        }
    }

    [[nodiscard]] bool is_running() const noexcept {
        try {
            std::lock_guard lock(_mutex);
            return _is_running;
        } catch (...) {
            return false;
        }
    }

private:
    static bool is_dot_entry(const char* name) noexcept {
        if (name[0] != '.') {
            return false;
        }
        return name[1] == '\0' ||
            (name[1] == '.' && name[2] == '\0');
    }

    [[nodiscard]] std::string_view node_name(
        std::uint32_t index
    ) const noexcept {
        const DirNode& node = _nodes[index];
        return std::string_view(
            _name_pool.data() + node.name_offset,
            node.name_len
        );
    }

    void build_path_locked(
        std::uint32_t index,
        std::string& out,
        std::vector<std::uint32_t>& scratch
    ) const {
        scratch.clear();
        for (std::uint32_t current = index;
             current != 0 && current != NULL_INDEX;
             current = _nodes[current].parent) {
            scratch.push_back(current);
        }

        out = _root_path.string();
        if (out.size() > 1 && out.back() == '/') {
            out.pop_back();
        }
        for (auto it = scratch.rbegin(); it != scratch.rend(); ++it) {
            if (!out.empty() && out.back() != '/') {
                out.push_back('/');
            }
            const std::string_view name =
                node_name(*it);
            out.append(name.data(), name.size());
        }
    }

    void complete_node_locked(
        DirectorySizeScanId scan_id,
        std::uint32_t index,
        std::vector<std::uint32_t>& scratch
    ) {
        if (scan_id != _active_scan_id.load() ||
            index >= _nodes.size() ||
            _nodes[index].complete ||
            _nodes[index].pending_children != 0) {
            return;
        }

        DirNode& node = _nodes[index];
        node.complete = true;

        if (index == 0) {
            _events.push_back(DirectorySizeEvent{
                .scan_id = scan_id,
                .type = DirectorySizeEventType::Complete,
                .path = {},
                .size = node.recursive_size,
                .max_depth = node.max_depth,
                .subdirectory_count = node.subdirectory_count,
                .file_count = node.file_count,
                .loc_count = node.recursive_loc_count,
                .loc_ready = _active_include_loc
            });
            _is_running = false;
            _active_tasks = 0;
            _work_stack.clear();
            _condition.notify_all();
            return;
        }

        std::string path;
        build_path_locked(index, path, scratch);
        _events.push_back(DirectorySizeEvent{
            .scan_id = scan_id,
            .type = DirectorySizeEventType::Update,
            .path = std::filesystem::path(path),
            .size = node.recursive_size,
            .max_depth = node.max_depth,
            .subdirectory_count = node.subdirectory_count,
            .file_count = node.file_count,
            .loc_count = node.recursive_loc_count,
            .loc_ready = _active_include_loc
        });

        const std::uint32_t parent = node.parent;
        if (parent != NULL_INDEX && parent < _nodes.size()) {
            DirNode& parent_node = _nodes[parent];
            parent_node.recursive_size += node.recursive_size;
            parent_node.subdirectory_count +=
                node.subdirectory_count + 1;
            parent_node.file_count += node.file_count;
            parent_node.recursive_loc_count +=
                node.recursive_loc_count;
            parent_node.max_depth = std::max(
                parent_node.max_depth,
                node.max_depth + 1
            );
            if (parent_node.pending_children > 0) {
                --parent_node.pending_children;
            }
            if (parent_node.pending_children == 0) {
                complete_node_locked(scan_id, parent, scratch);
            }
        }
    }

    void finish_scan_locked(
        DirectorySizeScanId scan_id,
        std::uint32_t index,
        std::vector<std::uint32_t>& scratch
    ) {
        if (scan_id != _active_scan_id.load() ||
            index >= _nodes.size()) {
            return;
        }
        if (_active_tasks > 0) {
            --_active_tasks;
        }

        if (_nodes[index].pending_children == 0) {
            complete_node_locked(scan_id, index, scratch);
        }
    }

    void fail_scan_locked(
        DirectorySizeScanId scan_id
    ) {
        if (scan_id != _active_scan_id.load()) {
            return;
        }
        _events.push_back(DirectorySizeEvent{
            .scan_id = scan_id,
            .type = DirectorySizeEventType::Failed,
            .path = _root_path,
            .size = 0
        });
        _is_running = false;
        _active_tasks = 0;
        _work_stack.clear();
        _condition.notify_all();
    }

    void worker_loop() {
        std::string path_buffer;
        path_buffer.reserve(
            directory_size_scanner_path_buffer_capacity
        );
        std::vector<std::uint32_t> ancestor_scratch;
        ancestor_scratch.reserve(
            directory_size_scanner_ancestor_initial_capacity
        );
        std::string local_names;
        local_names.reserve(
            directory_size_scanner_local_names_initial_capacity
        );
        std::vector<LocalChild> local_children;
        std::vector<kernels::FsEntry> fs_entries;
        std::vector<char> loc_bytes;
        local_children.reserve(
            directory_size_scanner_local_children_initial_capacity
        );

        while (true) {
            WorkItem work{};
            dev_t root_device = 0;

            {
                std::unique_lock lock(_mutex);
                _condition.wait(lock, [this] {
                    return _shutting_down ||
                        (_is_running && !_work_stack.empty());
                });
                if (_shutting_down) {
                    return;
                }
                if (!_is_running || _work_stack.empty()) {
                    continue;
                }

                work = _work_stack.back();
                _work_stack.pop_back();
                if (work.scan_id != _active_scan_id.load() ||
                    work.node_index >= _nodes.size()) {
                    continue;
                }
                root_device = _root_device;
                build_path_locked(
                    work.node_index,
                    path_buffer,
                    ancestor_scratch
                );
            }

            bool entries_ready = false;
            if (work.scan_id != _active_scan_id_load()) {
                continue;
            }

            if (work.node_index == 0) {
                std::error_code root_ec;
                if (!_fs_manager->is_directory(
                        path_buffer,
                        root_ec
                    ) ||
                    root_ec) {
                    std::lock_guard lock(_mutex);
                    fail_scan_locked(work.scan_id);
                    continue;
                }
                fs_entries.clear();
                if (!_fs_manager->enumerate_directory_basic(
                        path_buffer,
                        fs_entries
                    )) {
                    std::lock_guard lock(_mutex);
                    fail_scan_locked(work.scan_id);
                    continue;
                }
                for (const kernels::FsEntry& fs_entry :
                     fs_entries) {
                    if (fs_entry.type !=
                        kernels::FsEntryType::Unknown) {
                        root_device = fs_entry.device;
                        break;
                    }
                }
                entries_ready = true;
                std::lock_guard lock(_mutex);
                if (work.scan_id != _active_scan_id.load() ||
                    !_is_running) {
                    continue;
                }
                _root_device = root_device;
            }

            if (work.scan_id != _active_scan_id_load()) {
                continue;
            }

            std::uint64_t direct_size = 0;
            std::uint64_t direct_loc_count = 0;
            std::uint32_t direct_file_count = 0;
            local_names.clear();
            local_children.clear();

            if (!entries_ready) {
                fs_entries.clear();
                if (!_fs_manager->enumerate_directory_basic(
                        path_buffer,
                        fs_entries
                    )) {
                    std::lock_guard lock(_mutex);
                    if (work.scan_id != _active_scan_id.load() ||
                        !_is_running) {
                        continue;
                    }
                    DirNode& node =
                        _nodes[work.node_index];
                    node.direct_size = 0;
                    node.recursive_size = 0;
                    node.recursive_loc_count = 0;
                    node.max_depth = 0;
                    node.subdirectory_count = 0;
                    node.file_count = 0;
                    node.pending_children = 0;
                    finish_scan_locked(
                        work.scan_id,
                        work.node_index,
                        ancestor_scratch
                    );
                    continue;
                }
            }
            if (work.scan_id != _active_scan_id_load()) {
                continue;
            }
            for (const kernels::FsEntry& fs_entry :
                 fs_entries) {
                if (work.scan_id != _active_scan_id_load()) {
                    break;
                }
                const std::string& name = fs_entry.name;
                if (fs_entry.type ==
                    kernels::FsEntryType::Symlink) {
                    continue;
                }
                if (fs_entry.type ==
                    kernels::FsEntryType::Directory) {
                    if (fs_entry.device != root_device) {
                        continue;
                    }
                    const std::size_t name_length = name.size();
                    if (name_length > UINT16_MAX) {
                        continue;
                    }
                    const std::uint32_t name_offset =
                        static_cast<std::uint32_t>(
                            local_names.size()
                        );
                    local_names.append(
                        name.data(),
                        name_length
                    );
                    local_children.push_back(LocalChild{
                        .name_offset = name_offset,
                        .name_len =
                            static_cast<std::uint16_t>(name_length)
                    });
                } else if (fs_entry.type ==
                           kernels::FsEntryType::Regular) {
                    ++direct_file_count;
                    if (fs_entry.size > 0) {
                        direct_size +=
                            static_cast<std::uint64_t>(
                                fs_entry.size
                            );
                    }
                    if (work.include_loc &&
                        settings().matches_loc_extension(name)) {
                        std::string full_path = path_buffer;
                        if (!full_path.empty() &&
                            full_path.back() != '/') {
                            full_path.push_back('/');
                        }
                        full_path.append(name);
                        direct_loc_count +=
                            _fs_manager->count_loc_file(
                                std::filesystem::path(full_path),
                                name,
                                loc_bytes
                            );
                    }
                }
            }

            if (work.scan_id != _active_scan_id_load()) {
                continue;
            }

            {
                std::lock_guard lock(_mutex);
                if (work.scan_id != _active_scan_id.load() ||
                    !_is_running ||
                    work.node_index >= _nodes.size()) {
                    continue;
                }

                DirNode& node = _nodes[work.node_index];
                node.direct_size = direct_size;
                node.recursive_size = direct_size;
                node.recursive_loc_count = direct_loc_count;
                node.file_count = direct_file_count;
                node.max_depth = 0;
                node.subdirectory_count = 0;
                node.pending_children =
                    static_cast<std::uint32_t>(
                        local_children.size()
                    );

                if (!local_children.empty()) {
                    const std::uint32_t pool_base =
                        static_cast<std::uint32_t>(
                            _name_pool.size()
                        );
                    _name_pool.insert(
                        _name_pool.end(),
                        local_names.begin(),
                        local_names.end()
                    );

                    _active_tasks +=
                        static_cast<std::uint32_t>(
                            local_children.size()
                        );

                    for (const LocalChild& child : local_children) {
                        const std::uint32_t child_index =
                            static_cast<std::uint32_t>(
                                _nodes.size()
                            );
                        DirNode child_node{};
                        child_node.parent = work.node_index;
                        child_node.name_offset =
                            pool_base + child.name_offset;
                        child_node.name_len = child.name_len;
                        child_node.next_sibling =
                            _nodes[work.node_index].first_child;
                        _nodes[work.node_index].first_child =
                            child_index;

                        _nodes.push_back(child_node);
                        _work_stack.push_back(WorkItem{
                            .scan_id = work.scan_id,
                            .node_index = child_index,
                            .include_loc = work.include_loc
                        });
                    }
                    _condition.notify_all();
                }

                finish_scan_locked(
                    work.scan_id,
                    work.node_index,
                    ancestor_scratch
                );
            }
        }
    }

    [[nodiscard]] DirectorySizeScanId _active_scan_id_load() const noexcept {
        return _active_scan_id.load();
    }

    std::uint64_t _next_scan_id{0};
    std::atomic<DirectorySizeScanId> _active_scan_id{0};
    std::uint32_t _active_tasks{0};
    dev_t _root_device{0};
    bool _active_include_loc{false};
    bool _is_running{false};
    bool _shutting_down{false};

    std::filesystem::path _root_path{};
    DirectorySizeCallback _callback{};
    mutable std::mutex _mutex;
    std::condition_variable _condition;
    std::vector<std::jthread> _workers;
    std::vector<WorkItem> _work_stack;
    std::vector<DirNode> _nodes;
    std::vector<char> _name_pool;
    std::deque<DirectorySizeEvent> _events;
    FsManager* _fs_manager{nullptr};
};

DirectorySizeScanner::DirectorySizeScanner(
    FsManager& fs_manager,
    std::uint32_t worker_count
) : _implementation(
        std::make_unique<Implementation>(
            fs_manager,
            worker_count
        )
    ) {
}

DirectorySizeScanner::~DirectorySizeScanner() = default;

DirectorySizeScanId DirectorySizeScanner::start(
    const std::filesystem::path& root,
    DirectorySizeCallback callback,
    bool include_loc
) {
    return _implementation->start(
        root,
        std::move(callback),
        include_loc
    );
}

void DirectorySizeScanner::abort() noexcept {
    _implementation->abort();
}

void DirectorySizeScanner::poll() {
    _implementation->poll();
}

bool DirectorySizeScanner::is_running() const noexcept {
    return _implementation->is_running();
}

} // namespace arex
