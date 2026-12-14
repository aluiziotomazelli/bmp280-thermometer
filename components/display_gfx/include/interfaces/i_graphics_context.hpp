// components/display_gfx/include/interfaces/i_graphics_context.hpp
#pragma once

#include <cstdint>

#include "esp_err.h"
#include "fonts/font_def.hpp"

/**
 * @brief Display rotation modes.
 */
enum class Rotation
{
    ROTATION_0 = 0, ///< Normal portrait/landscape orientation (0 degrees)
    ROTATION_90,    ///< Rotated 90 degrees clockwise
    ROTATION_180,   ///< Rotated 180 degrees (upside down)
    ROTATION_270    ///< Rotated 270 degrees clockwise
};

/**
 * @brief Abstract interface representing a graphics drawing context.
 *
 * Defines the contract for all drawing primitives, text rendering, font management,
 * alignment helpers, and framebuffer operations.
 */
class IGraphicsContext
{
public:
    virtual ~IGraphicsContext() = default;

    /**
     * @brief Get logical width of the drawing area taking into account current rotation.
     *
     * @return uint16_t Width in pixels based on current rotation mode.
     */
    virtual uint16_t get_width() const = 0;

    /**
     * @brief Get logical height of the drawing area taking into account current rotation.
     *
     * @return uint16_t Height in pixels based on current rotation mode.
     */
    virtual uint16_t get_height() const = 0;

    /**
     * @brief Set default font for text rendering operations.
     *
     * @param font Pointer to FontDef structure. Must not be null.
     */
    virtual void set_font(const FontDef* font) = 0;

    /**
     * @brief Get current default font used for text rendering.
     *
     * @return const FontDef* Pointer to current default FontDef structure.
     */
    virtual const FontDef* get_font() const = 0;

    /**
     * @brief Draw or modify a single pixel in the framebuffer.
     *
     * @param x X coordinate (0 to logical width - 1).
     * @param y Y coordinate (0 to logical height - 1).
     * @param color Pixel color value (1 = set/white, 0 = clear/black for monochrome).
     *
     * @note Out-of-bounds coordinates are safely clipped.
     */
    virtual void set_pixel(int x, int y, uint32_t color) = 0;

    /**
     * @brief Get pixel value at specified logical coordinates.
     *
     * @param x X coordinate (0 to logical width - 1).
     * @param y Y coordinate (0 to logical height - 1).
     * @return uint32_t Color value (1 or 0 for monochrome, 0 if out of bounds).
     */
    virtual uint32_t get_pixel(int x, int y) const = 0;

    /**
     * @brief Draw a horizontal line starting at (x, y) with specified width.
     *
     * @param x Starting X coordinate.
     * @param y Y coordinate.
     * @param w Line width in pixels.
     * @param color Color value (1 or 0 for monochrome).
     */
    virtual void draw_hline(int x, int y, int w, uint32_t color) = 0;

    /**
     * @brief Draw a vertical line starting at (x, y) with specified height.
     *
     * @param x X coordinate.
     * @param y Starting Y coordinate.
     * @param h Line height in pixels.
     * @param color Color value (1 or 0 for monochrome).
     */
    virtual void draw_vline(int x, int y, int h, uint32_t color) = 0;

    /**
     * @brief Clear the entire graphics context with a given color.
     *
     * @param color Background fill color (default 0).
     */
    virtual void clear(uint32_t color = 0) = 0;

    /**
     * @brief Flush the current framebuffer to the underlying display device.
     *
     * @return ESP_OK: Buffer successfully flushed to display hardware.
     * @return ESP_FAIL or esp_err_t: Error code on transfer failure.
     */
    virtual esp_err_t flush() = 0;

    /**
     * @brief Set display rotation mode.
     *
     * @param r Rotation mode (ROTATION_0, ROTATION_90, ROTATION_180, ROTATION_270).
     */
    virtual void set_rotation(Rotation r) = 0;

    /**
     * @brief Get current display rotation mode.
     *
     * @return Rotation Current rotation enum value.
     */
    virtual Rotation get_rotation() const = 0;

    /**
     * @brief Draw a rectangle outline.
     *
     * @param x Top-left X coordinate.
     * @param y Top-left Y coordinate.
     * @param w Rectangle width in pixels.
     * @param h Rectangle height in pixels.
     * @param color Line color (default 1).
     */
    virtual void draw_rect(int x, int y, int w, int h, uint32_t color = 1) = 0;

    /**
     * @brief Fill a solid rectangle.
     *
     * @param x Top-left X coordinate.
     * @param y Top-left Y coordinate.
     * @param w Rectangle width in pixels.
     * @param h Rectangle height in pixels.
     * @param color Fill color (default 1).
     */
    virtual void fill_rect(int x, int y, int w, int h, uint32_t color = 1) = 0;

    /**
     * @brief Draw a rectangle outline centered horizontally within specified bounds [x_start, x_end].
     *
     * @param y Top Y coordinate.
     * @param w Rectangle width in pixels.
     * @param h Rectangle height in pixels.
     * @param color Line color (default 1).
     * @param x_start Left boundary offset in pixels (default 0).
     * @param x_end Right boundary limit in pixels (default -1, representing full width).
     */
    virtual void draw_rect_centered(int y, int w, int h, uint32_t color = 1, int x_start = 0, int x_end = -1) = 0;

    /**
     * @brief Fill a solid rectangle centered horizontally within specified bounds [x_start, x_end].
     *
     * @param y Top Y coordinate.
     * @param w Rectangle width in pixels.
     * @param h Rectangle height in pixels.
     * @param color Fill color (default 1).
     * @param x_start Left boundary offset in pixels (default 0).
     * @param x_end Right boundary limit in pixels (default -1, representing full width).
     */
    virtual void fill_rect_centered(int y, int w, int h, uint32_t color = 1, int x_start = 0, int x_end = -1) = 0;

    /**
     * @brief Draw a single character using specified or active default font.
     *
     * @param x Top-left X coordinate.
     * @param y Top-left Y coordinate.
     * @param c Character to render (ASCII printable).
     * @param color Foreground color (default 1).
     * @param font Optional font definition (nullptr uses default set via set_font).
     * @param invert Set true to render filled background with cleared character pixels.
     */
    virtual void
    draw_char(int x, int y, char c, uint32_t color = 1, const FontDef* font = nullptr, bool invert = false) = 0;

    /**
     * @brief Draw a null-terminated string using specified or active default font.
     *
     * @param x Top-left X coordinate.
     * @param y Top-left Y coordinate.
     * @param str Null-terminated string to render.
     * @param color Foreground color (default 1).
     * @param font Optional font definition (nullptr uses default set via set_font).
     * @param invert Set true to render filled background with cleared character pixels.
     */
    virtual void draw_string(
        int x,
        int y,
        const char* str,
        uint32_t color = 1,
        const FontDef* font = nullptr,
        bool invert = false) = 0;

    /**
     * @brief Calculate width in pixels of string rendered with given or active default font.
     *
     * @param str Null-terminated string.
     * @param font Optional font definition (nullptr uses default set via set_font).
     * @return int Rendered width in pixels.
     */
    virtual int get_string_width(const char* str, const FontDef* font = nullptr) const = 0;

    /**
     * @brief Draw string centered horizontally within specified bounds [x_start, x_end].
     *
     * @param y Top Y coordinate.
     * @param str Null-terminated string.
     * @param color Foreground color (default 1).
     * @param x_start Left boundary offset in pixels (default 0).
     * @param x_end Right boundary limit in pixels (default -1, representing full width).
     * @param font Optional font definition (nullptr uses default set via set_font).
     * @param invert Set true to render filled background with cleared character pixels.
     */
    virtual void draw_string_centered(
        int y,
        const char* str,
        uint32_t color = 1,
        int x_start = 0,
        int x_end = -1,
        const FontDef* font = nullptr,
        bool invert = false) = 0;

    /**
     * @brief Draw a 1-bit monochrome bitmap array.
     *
     * @param x Top-left X coordinate.
     * @param y Top-left Y coordinate.
     * @param bitmap Pointer to 1-bit bitmap array.
     * @param w Bitmap width in pixels.
     * @param h Bitmap height in pixels.
     * @param color Foreground color (default 1).
     * @param invert Set true to invert bitmap bits.
     */
    virtual void
    draw_bitmap(int x, int y, const uint8_t* bitmap, int w, int h, uint32_t color = 1, bool invert = false) = 0;

    /**
     * @brief Draw a circle outline.
     *
     * @param x0 Center X coordinate.
     * @param y0 Center Y coordinate.
     * @param r Circle radius in pixels.
     * @param color Line color (default 1).
     */
    virtual void draw_circle(int x0, int y0, int r, uint32_t color = 1) = 0;
};
