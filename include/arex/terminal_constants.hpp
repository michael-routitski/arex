#ifndef AREX_TERMINAL_CONSTANTS_HPP
#define AREX_TERMINAL_CONSTANTS_HPP

#include <cstddef>
#include <string_view>

namespace arex::terminal_constants {

inline constexpr std::string_view FILENAME_LABEL = "F ";
inline constexpr std::string_view DIRNAME_LABEL = "D ";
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
    "[1] Size  [2] Depth  [3] Count  [4] LOC Count  [5] Attr  "
    "[6] Created  [7] Modified  [8] Preview";
inline constexpr std::string_view PREVIEW_PREFIX = "│ ";
inline constexpr std::string_view INFO_PREFIX = " -- ";
inline constexpr std::string_view SELECTED_PREFIX = " > ";
inline constexpr std::string_view UNSELECTED_PREFIX = "   ";

inline constexpr std::size_t PREVIEW_PREFIX_WIDTH = 2;
inline constexpr std::size_t PREVIEW_BORDER_RESERVED_COLUMNS = 2;
inline constexpr std::size_t PREVIEW_DIM_ROW_OFFSET = 2;
inline constexpr std::size_t PREVIEW_DIMMER_ROW_OFFSET = 1;
inline constexpr std::size_t PREVIEW_TOP_LABEL_WIDTH = 11;
inline constexpr std::size_t PREVIEW_HEIGHT_DIVISOR = 3;
inline constexpr std::size_t PREVIEW_SEPARATOR_ROWS = 2;
inline constexpr std::size_t TAB_STOP_WIDTH = 8;
inline constexpr std::size_t LOCATION_HEADER_ROWS = 2;
inline constexpr std::size_t ZOOM_GUTTER_WIDTH = 5;
inline constexpr std::size_t ZOOM_GUTTER_NUMBER_WIDTH = 4;
inline constexpr std::size_t ZOOM_GUTTER_TEXT_GAP = 1;

inline constexpr std::size_t PREFIX_MARKER_WIDTH = 5;
inline constexpr std::size_t MINIMUM_NAME_WIDTH = 4;
inline constexpr std::size_t NAME_METADATA_GAP = 2;
inline constexpr std::size_t FIXED_COLUMN_GAP = 2;
inline constexpr std::size_t TABLE_COLUMN_WIDTH = 8;
inline constexpr std::size_t SIZE_VIEWER_INNER_WIDTH = 16;
inline constexpr std::size_t SIZE_VIEWER_WIDTH = 20;
inline constexpr std::size_t VALUE_COLUMN_WIDTH =
    SIZE_VIEWER_WIDTH;
inline constexpr std::size_t ATTRIBUTE_COLUMN_WIDTH = 10;
inline constexpr std::size_t ATTRIBUTE_COLUMN_SPACING = 12;
inline constexpr std::size_t TIMESTAMP_COLUMN_WIDTH = 16;
inline constexpr std::size_t TIMESTAMP_COLUMN_SPACING = 18;
inline constexpr std::size_t ATTRIBUTE_TEXT_CAPACITY = 11;
inline constexpr std::size_t TIMESTAMP_TEXT_CAPACITY = 17;
inline constexpr std::size_t VARIABLE_METADATA_COLUMN_COUNT = 5;
inline constexpr std::size_t MENU_EDGE_DISTANCE = 3;
inline constexpr std::size_t MENU_DIMMED_BOUNDARY_ROWS = 2;
inline constexpr std::size_t ROOT_ACTION_ROW_COUNT = 2;
inline constexpr std::size_t NAME_HEADER_WIDTH = 4;
inline constexpr std::size_t ATTR_HEADER_WIDTH = 4;
inline constexpr std::size_t CREATED_HEADER_WIDTH = 7;
inline constexpr std::size_t UPDATED_HEADER_WIDTH = 7;

inline constexpr std::size_t PREVIEW_MAX_LINES = 64;
inline constexpr std::size_t RENDER_TEXT_BUFFER_CAPACITY = 256;
inline constexpr std::size_t METADATA_DIGITS_CAPACITY = 16;
inline constexpr std::size_t UTF8_TWO_BYTE_SEQUENCE = 2;
inline constexpr std::size_t UTF8_THREE_BYTE_SEQUENCE = 3;
inline constexpr std::size_t UTF8_FOUR_BYTE_SEQUENCE = 4;
inline constexpr std::size_t MIDDLE_TRUNCATION_ELLIPSIS_WIDTH = 3;
inline constexpr std::size_t MIDDLE_TRUNCATION_SIDE_COUNT = 2;
inline constexpr std::size_t ATTRIBUTE_TYPE_INDEX = 0;
inline constexpr std::size_t ATTRIBUTE_OWNER_READ_INDEX = 1;
inline constexpr std::size_t ATTRIBUTE_OWNER_WRITE_INDEX = 2;
inline constexpr std::size_t ATTRIBUTE_OWNER_EXEC_INDEX = 3;
inline constexpr std::size_t ATTRIBUTE_GROUP_READ_INDEX = 4;
inline constexpr std::size_t ATTRIBUTE_GROUP_WRITE_INDEX = 5;
inline constexpr std::size_t ATTRIBUTE_GROUP_EXEC_INDEX = 6;
inline constexpr std::size_t ATTRIBUTE_OTHER_READ_INDEX = 7;
inline constexpr std::size_t ATTRIBUTE_OTHER_WRITE_INDEX = 8;
inline constexpr std::size_t ATTRIBUTE_OTHER_EXEC_INDEX = 9;
inline constexpr std::size_t ATTRIBUTE_TERMINATOR_INDEX = 10;

} // namespace arex::terminal_constants

#endif // AREX_TERMINAL_CONSTANTS_HPP
