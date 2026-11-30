#ifndef AREX_TERMINAL_CONSTANTS_HPP
#define AREX_TERMINAL_CONSTANTS_HPP

#include <cstddef>
#include <string_view>

namespace arex::terminal_constants {

inline constexpr std::string_view FILENAME_LABEL = "[FILE] ";
inline constexpr std::string_view DIRNAME_LABEL = "[DIR] ";
inline constexpr std::string_view WAITING_DIR_SIZE_LABEL = "[...]";
inline constexpr std::string_view WAITING_DIR_DEPTH_LABEL = "[D:...]";
inline constexpr std::string_view WAITING_DIR_COUNT_LABEL =
    "[D:... F:...]";
inline constexpr std::string_view ACTION_LABEL = "[>] ";
inline constexpr std::string_view ROOT_ACTION_LABEL = "[> ...] ";
inline constexpr std::string_view OPTIONS_ACTION_LABEL = "[- ...] ";
inline constexpr std::string_view ERROR_LABEL = "[ERROR] ";
inline constexpr std::string_view WARNING_LABEL = "[WARNING] ";
inline constexpr std::string_view LOCATION_LABEL = "[Current DIR] ";
inline constexpr std::string_view OPTIONS_HEADER_TEXT =
    "[1] Size  [2] Depth  [3] Count  [4] Attr  "
    "[5] Created  [6] Modified  [7] Preview";
inline constexpr std::string_view PREVIEW_PREFIX = "│ ";
inline constexpr std::string_view INFO_PREFIX = " -- ";
inline constexpr std::string_view SELECTED_PREFIX = " > ";
inline constexpr std::string_view UNSELECTED_PREFIX = "   ";

inline constexpr std::size_t PREVIEW_MAX_WIDTH = 104;
inline constexpr std::size_t PREVIEW_PREFIX_WIDTH = 2;
inline constexpr std::size_t PREVIEW_TOP_LABEL_WIDTH = 11;

} // namespace arex::terminal_constants

#endif // AREX_TERMINAL_CONSTANTS_HPP
