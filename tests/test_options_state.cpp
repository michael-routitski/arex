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
    assert(state.name_column_start() == 5);

    state.set(arex::OptionIndex::Preview, false);
    assert(!state.is_enabled(arex::OptionIndex::Preview));
    assert(state.is_enabled(arex::OptionIndex::Size));
    assert(state.name_column_start() == 5);

    state.set(arex::OptionIndex::Attributes, false);
    state.set(arex::OptionIndex::Created, false);
    state.set(arex::OptionIndex::Modified, false);
    assert(state.name_column_start() == 5);

    state.toggle(arex::OptionIndex::Preview);
    assert(state.is_enabled(arex::OptionIndex::Preview));

    state.set(arex::OptionIndex::LocCount, false);
    assert(!state.is_enabled(arex::OptionIndex::LocCount));
    state.toggle(arex::OptionIndex::LocCount);
    assert(state.is_enabled(arex::OptionIndex::LocCount));

    return 0;
}
