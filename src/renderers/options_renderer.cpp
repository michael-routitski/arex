#include <arex/renderers/options_renderer.hpp>

namespace arex {

OptionRenderResult OptionsRenderer::render(
    TerminalLineBuffer&,
    std::span<const OptionItem>,
    std::size_t,
    std::size_t
) noexcept {
    return OptionRenderResult{};
}

} // namespace arex
