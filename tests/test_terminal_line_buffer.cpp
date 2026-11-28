#include <arex/terminal_line_buffer.hpp>

#include <cassert>
#include <utility>

int main() {
    arex::TerminalLineBuffer buffer;
    assert(buffer.capacity() == 64);
    assert(buffer.size() == 0);

    arex::kernels::TerminalLine line{
        .segments = {
            arex::kernels::TerminalTextSegment{
                .text = "test",
                .style = arex::kernels::TerminalStyle::Normal,
                .foreground =
                    arex::kernels::TerminalForeground::Default
            }
        },
        .segment_count = 1,
        .selected = false
    };
    assert(buffer.append(line));
    assert(buffer.size() == 1);
    assert(buffer.lines()[0].segments[0].text == "test");

    arex::TerminalLineBuffer moved(
        std::move(buffer)
    );
    assert(moved.size() == 1);
    assert(buffer.size() == 0);

    moved.reset();
    assert(moved.size() == 0);

    for (std::size_t i = 0;
         i < moved.capacity();
         ++i) {
        assert(moved.append(line));
    }
    assert(moved.size() == moved.capacity());
    assert(!moved.append(line));

    return 0;
}
