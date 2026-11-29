#include <arex/size_formatter.hpp>

#include <cassert>
#include <cstdint>
#include <string>
#include <string_view>

int main() {
    assert(arex::format_size(0) == "     0 B ");
    assert(arex::format_size(512) == "   512 B ");
    assert(arex::format_size(1023) == "  1023 B ");
    assert(arex::format_size(1024) == "   1.0 KB");
    assert(arex::format_size(1536) == "   1.5 KB");
    assert(arex::format_size(
               std::uint64_t{1} << 20
           ) == "   1.0 MB");
    assert(arex::format_size(
               std::uint64_t{1} << 30
           ) == "   1.0 GB");
    assert(arex::format_size(
               std::uint64_t{1} << 40
           ) == "   1.0 TB");

    const arex::FormattedSize fixed =
        arex::format_size_fixed(1536);
    assert(fixed.length == 9);
    assert(std::string_view(
               fixed.text.data(),
               fixed.length
           ) == "   1.5 KB");

    return 0;
}
