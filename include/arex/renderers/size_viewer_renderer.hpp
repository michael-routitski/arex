#ifndef AREX_RENDERERS_SIZE_VIEWER_RENDERER_HPP
#define AREX_RENDERERS_SIZE_VIEWER_RENDERER_HPP

#include <arex/kernels/terminal_kernel.hpp>
#include <arex/terminal_constants.hpp>

#include <cstddef>
#include <cstdint>

namespace arex {

enum class SizeViewerRank : std::uint8_t {
    Normal = 0,
    Second,
    Highest
};

enum class SizeViewerMetric : std::uint8_t {
    Size = 0,
    Loc
};

class SizeViewerRenderer {
public:
    void render(
        kernels::TerminalLine& line,
        std::uint64_t value,
        std::uint8_t percentage,
        SizeViewerRank rank,
        SizeViewerMetric metric,
        bool waiting,
        kernels::TerminalStyle style =
            kernels::TerminalStyle::Medium
    ) noexcept;
};

} // namespace arex

#endif // AREX_RENDERERS_SIZE_VIEWER_RENDERER_HPP
