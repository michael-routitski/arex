#include <arex/options_state.hpp>

#include <cassert>
#include <cstdint>

int main() {
    arex::OptionsState state;
    static_assert(sizeof(state) == sizeof(std::uint64_t));
    assert(state.bits == 0x7FU);
    assert(state.count() == 7);

    for (std::size_t index = 0;
         index < arex::OptionsState::count_value;
         ++index) {
        assert(state.is_enabled(index));
    }

    state.set(arex::OptionIndex::Preview, false);
    assert(!state.is_enabled(arex::OptionIndex::Preview));
    assert(state.is_enabled(arex::OptionIndex::Size));

    state.toggle(arex::OptionIndex::Preview);
    assert(state.is_enabled(arex::OptionIndex::Preview));

    state.set(7, false);
    state.toggle(7);
    assert(state.bits == 0x7FU);

    return 0;
}
