// components/display_gfx/include/fonts/font_def.hpp
#pragma once

#include <cstddef>
#include <cstdint>

/**
 * @brief Structure defining a monospace bitmap font.
 */
struct FontDef
{
    const uint8_t* data; ///< Pointer to font bitmap array (column-major or row-major)
    uint8_t width;       ///< Character width in pixels
    uint8_t height;      ///< Character height in pixels
    uint8_t spacing;     ///< Horizontal spacing between characters in pixels
    char first_char;     ///< First printable ASCII character in table
    char last_char;      ///< Last printable ASCII character in table
};
