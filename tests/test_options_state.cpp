#include <arex/options_state.hpp>

#include <cassert>
#include <cstdint>

int main() {
    arex::OptionsState state;
    static_assert(sizeof(state) == sizeof(std::uint64_t));
    assert(state.bits == 0xFFU);
    assert(state.count() == 8);

    for (std::size_t index = 0;
         index < arex::OptionsState::count_value;
         ++index) {
        assert(state.is_enabled(index));
    }

    state.set(arex::OptionIndex::Preview, false);
    assert(!state.is_enabled(arex::OptionIndex::Preview));
    assert(state.is_enabled(arex::OptionIndex::FileSize));

    state.toggle(arex::OptionIndex::Preview);
    assert(state.is_enabled(arex::OptionIndex::Preview));

    state.set(8, false);
    state.toggle(8);
    assert(state.bits == 0xFFU);

    return 0;
}
