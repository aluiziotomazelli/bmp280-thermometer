// components/display_gfx/include/framebuffer_graphics_context.hpp
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "esp_err.h"

#include "fonts/font_def.hpp"
#include "i_graphics_context.hpp"
#include "i_hal_display.hpp"

/**
 * @brief Monochrome Framebuffer implementation of IGraphicsContext.
 *
 * Manages an in-RAM 1-bit per pixel framebuffer arranged in SSD1306 page format (vertical 8-pixel bytes).
 */
class FramebufferGraphicsContext : public IGraphicsContext
{
public:
    /**
     * @brief Construct a new FramebufferGraphicsContext object.
     *
     * @param display Reference to IHalDisplay for flushing.
     * @param phys_width Physical width of display in pixels (default 128).
     * @param phys_height Physical height of display in pixels (default 64).
     */
    explicit FramebufferGraphicsContext(IHalDisplay& display, uint16_t phys_width = 128, uint16_t phys_height = 64);

    ~FramebufferGraphicsContext() override = default;

    /** @copydoc IGraphicsContext::get_width */
    uint16_t get_width() const override;

    /** @copydoc IGraphicsContext::get_height */
    uint16_t get_height() const override;

    /** @copydoc IGraphicsContext::set_font */
    void set_font(const FontDef* font) override;

    /** @copydoc IGraphicsContext::get_font */
    const FontDef* get_font() const override;

    /** @copydoc IGraphicsContext::set_pixel */
    void set_pixel(int x, int y, uint32_t color) override;

    /** @copydoc IGraphicsContext::get_pixel */
    uint32_t get_pixel(int x, int y) const override;

    /** @copydoc IGraphicsContext::draw_hline */
    void draw_hline(int x, int y, int w, uint32_t color) override;

    /** @copydoc IGraphicsContext::draw_vline */
    void draw_vline(int x, int y, int h, uint32_t color) override;

    /** @copydoc IGraphicsContext::clear */
    void clear(uint32_t color = 0) override;

    /** @copydoc IGraphicsContext::flush */
    esp_err_t flush() override;

    /** @copydoc IGraphicsContext::set_rotation */
    void set_rotation(Rotation r) override;

    /** @copydoc IGraphicsContext::get_rotation */
    Rotation get_rotation() const override;

    /** @copydoc IGraphicsContext::draw_rect */
    void draw_rect(int x, int y, int w, int h, uint32_t color = 1) override;

    /** @copydoc IGraphicsContext::fill_rect */
    void fill_rect(int x, int y, int w, int h, uint32_t color = 1) override;

    /** @copydoc IGraphicsContext::draw_rect_centered */
    void draw_rect_centered(int y, int w, int h, uint32_t color = 1, int x_start = 0, int x_end = -1) override;

    /** @copydoc IGraphicsContext::fill_rect_centered */
    void fill_rect_centered(int y, int w, int h, uint32_t color = 1, int x_start = 0, int x_end = -1) override;

    /** @copydoc IGraphicsContext::draw_char */
    void
    draw_char(int x, int y, char c, uint32_t color = 1, const FontDef* font = nullptr, bool invert = false) override;

    /** @copydoc IGraphicsContext::draw_string */
    void
    draw_string(int x, int y, const char* str, uint32_t color = 1, const FontDef* font = nullptr, bool invert = false)
        override;

    /** @copydoc IGraphicsContext::get_string_width */
    int get_string_width(const char* str, const FontDef* font = nullptr) const override;

    /** @copydoc IGraphicsContext::draw_string_centered */
    void draw_string_centered(
        int y,
        const char* str,
        uint32_t color = 1,
        int x_start = 0,
        int x_end = -1,
        const FontDef* font = nullptr,
        bool invert = false) override;

    /** @copydoc IGraphicsContext::draw_bitmap */
    void
    draw_bitmap(int x, int y, const uint8_t* bitmap, int w, int h, uint32_t color = 1, bool invert = false) override;

    /** @copydoc IGraphicsContext::draw_circle */
    void draw_circle(int x0, int y0, int r, uint32_t color = 1) override;

    /**
     * @brief Get direct access to raw buffer (useful for testing or direct hardware transfers).
     */
    const uint8_t* get_buffer() const { return buffer_.data(); }
    size_t get_buffer_size() const { return buffer_.size(); }

private:
    IHalDisplay& display_;
    uint16_t phys_width_;
    uint16_t phys_height_;
    Rotation rotation_;
    const FontDef* current_font_;
    std::vector<uint8_t> buffer_;

    void transform_coords(int x, int y, int& px, int& py) const;
};
