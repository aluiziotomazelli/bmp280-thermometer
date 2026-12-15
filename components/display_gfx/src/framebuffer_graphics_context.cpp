// components/display_gfx/src/framebuffer_graphics_context.cpp
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

#define LOG_LOCAL_LEVEL ESP_LOG_INFO
#include "esp_log.h"

#include "fonts/font5x7.hpp"
#include "fonts/font8x12.hpp"
#include "framebuffer_graphics_context.hpp"
#include "i_graphics_context.hpp"
#include "i_hal_display.hpp"

static const char* TAG = "FramebufferGraphicsContext";

FramebufferGraphicsContext::FramebufferGraphicsContext(IHalDisplay& display, uint16_t phys_width, uint16_t phys_height)
    : display_(display)
    , phys_width_(phys_width)
    , phys_height_(phys_height)
    , rotation_(Rotation::ROTATION_0)
    , current_font_(&font5x7)
    , buffer_((static_cast<size_t>(phys_width) * phys_height) / 8, 0)
{
    ESP_LOGI(TAG, "Framebuffer initialized: %ux%u (%zu bytes)", phys_width_, phys_height_, buffer_.size());
}

uint16_t FramebufferGraphicsContext::get_width() const
{
    if (rotation_ == Rotation::ROTATION_90 || rotation_ == Rotation::ROTATION_270) {
        return phys_height_;
    }
    return phys_width_;
}

uint16_t FramebufferGraphicsContext::get_height() const
{
    if (rotation_ == Rotation::ROTATION_90 || rotation_ == Rotation::ROTATION_270) {
        return phys_width_;
    }
    return phys_height_;
}

void FramebufferGraphicsContext::set_font(const FontDef* font)
{
    if (font != nullptr) {
        current_font_ = font;
    }
}

const FontDef* FramebufferGraphicsContext::get_font() const
{
    return current_font_;
}

void FramebufferGraphicsContext::transform_coords(int x, int y, int& px, int& py) const
{
    switch (rotation_) {
    case Rotation::ROTATION_0:
        px = x;
        py = y;
        break;
    case Rotation::ROTATION_90:
        px = phys_width_ - 1 - y;
        py = x;
        break;
    case Rotation::ROTATION_180:
        px = phys_width_ - 1 - x;
        py = phys_height_ - 1 - y;
        break;
    case Rotation::ROTATION_270:
        px = y;
        py = phys_height_ - 1 - x;
        break;
    }
}

void FramebufferGraphicsContext::set_pixel(int x, int y, uint32_t color)
{
    if (x < 0 || x >= get_width() || y < 0 || y >= get_height()) {
        return;
    }
    int px = 0;
    int py = 0;
    transform_coords(x, y, px, py);

    if (px < 0 || px >= phys_width_ || py < 0 || py >= phys_height_) {
        return;
    }

    size_t byte_idx = static_cast<size_t>((py / 8) * phys_width_ + px);
    uint8_t bit_mask = static_cast<uint8_t>(1 << (py % 8));

    if (color != 0) {
        buffer_[byte_idx] |= bit_mask;
    }
    else {
        buffer_[byte_idx] &= static_cast<uint8_t>(~bit_mask);
    }
}

uint32_t FramebufferGraphicsContext::get_pixel(int x, int y) const
{
    if (x < 0 || x >= get_width() || y < 0 || y >= get_height()) {
        return 0;
    }
    int px = 0;
    int py = 0;
    transform_coords(x, y, px, py);

    if (px < 0 || px >= phys_width_ || py < 0 || py >= phys_height_) {
        return 0;
    }

    size_t byte_idx = static_cast<size_t>((py / 8) * phys_width_ + px);
    uint8_t bit_mask = static_cast<uint8_t>(1 << (py % 8));

    return (buffer_[byte_idx] & bit_mask) ? 1 : 0;
}

void FramebufferGraphicsContext::draw_hline(int x, int y, int w, uint32_t color)
{
    for (int i = 0; i < w; ++i) {
        set_pixel(x + i, y, color);
    }
}

void FramebufferGraphicsContext::draw_vline(int x, int y, int h, uint32_t color)
{
    for (int i = 0; i < h; ++i) {
        set_pixel(x, y + i, color);
    }
}

void FramebufferGraphicsContext::clear(uint32_t color)
{
    uint8_t val = (color != 0) ? 0xFF : 0x00;
    std::fill(buffer_.begin(), buffer_.end(), val);
}

esp_err_t FramebufferGraphicsContext::flush()
{
    return display_.flush_buffer(buffer_.data(), buffer_.size());
}

void FramebufferGraphicsContext::draw_rect(int x, int y, int w, int h, uint32_t color)
{
    if (w <= 0 || h <= 0)
        return;
    draw_hline(x, y, w, color);
    draw_hline(x, y + h - 1, w, color);
    draw_vline(x, y, h, color);
    draw_vline(x + w - 1, y, h, color);
}

void FramebufferGraphicsContext::fill_rect(int x, int y, int w, int h, uint32_t color)
{
    if (w <= 0 || h <= 0)
        return;
    for (int i = 0; i < h; ++i) {
        draw_hline(x, y + i, w, color);
    }
}

void FramebufferGraphicsContext::draw_rect_centered(int y, int w, int h, uint32_t color, int x_start, int x_end)
{
    if (x_end < 0)
        x_end = get_width();
    int region_w = x_end - x_start;
    int x = x_start + (region_w - w) / 2;
    draw_rect(x, y, w, h, color);
}

void FramebufferGraphicsContext::fill_rect_centered(int y, int w, int h, uint32_t color, int x_start, int x_end)
{
    if (x_end < 0)
        x_end = get_width();
    int region_w = x_end - x_start;
    int x = x_start + (region_w - w) / 2;
    fill_rect(x, y, w, h, color);
}

void FramebufferGraphicsContext::draw_circle(int x0, int y0, int r, uint32_t color)
{
    (void)x0;
    (void)y0;
    (void)r;
    (void)color;
}

void FramebufferGraphicsContext::set_rotation(Rotation r)
{
    rotation_ = r;
}

Rotation FramebufferGraphicsContext::get_rotation() const
{
    return rotation_;
}

void FramebufferGraphicsContext::draw_char(int x, int y, char c, uint32_t color, const FontDef* font, bool invert)
{
    const FontDef* active_font = (font != nullptr) ? font : current_font_;
    if (!active_font || !active_font->data)
        return;

    if (c < active_font->first_char || c > active_font->last_char) {
        c = '?';
    }

    size_t font_idx = static_cast<size_t>(c - active_font->first_char);

    if (invert) {
        fill_rect(x, y - 1, active_font->width + active_font->spacing, active_font->height + 2, color ? 1 : 0);
    }

    uint32_t char_color = invert ? (color ? 0 : 1) : color;

    if (active_font->width == 5 && active_font->height == 7) {
        // 5x7 Font: Column-major, 5 bytes per char, bit 0 top pixel
        const uint8_t* char_data = active_font->data + (font_idx * 5);
        for (int col = 0; col < 5; ++col) {
            uint8_t line = char_data[col];
            for (int row = 0; row < 7; ++row) {
                if ((line >> row) & 1) {
                    set_pixel(x + col, y + row, char_color);
                }
            }
        }
    }
    else {
        // Generic Row-major font renderer for any W x H font
        int bytes_per_row = (active_font->width + 7) / 8;
        size_t bytes_per_char = static_cast<size_t>(bytes_per_row * active_font->height);
        const uint8_t* char_data = active_font->data + (font_idx * bytes_per_char);

        for (int row = 0; row < active_font->height; ++row) {
            for (int col = 0; col < active_font->width; ++col) {
                int byte_idx = row * bytes_per_row + (col / 8);
                int bit_idx = 7 - (col % 8);
                if ((char_data[byte_idx] >> bit_idx) & 1) {
                    set_pixel(x + col, y + row, char_color);
                }
            }
        }
    }
}

void FramebufferGraphicsContext::draw_string(
    int x,
    int y,
    const char* str,
    uint32_t color,
    const FontDef* font,
    bool invert)
{
    if (!str)
        return;
    const FontDef* active_font = (font != nullptr) ? font : current_font_;
    if (!active_font)
        return;

    int current_x = x;
    while (*str) {
        draw_char(current_x, y, *str, color, active_font, invert);
        current_x += active_font->width + active_font->spacing;
        str++;
    }
}

int FramebufferGraphicsContext::get_string_width(const char* str, const FontDef* font) const
{
    if (!str)
        return 0;
    const FontDef* active_font = (font != nullptr) ? font : current_font_;
    if (!active_font)
        return 0;

    size_t len = std::strlen(str);
    if (len == 0)
        return 0;
    return static_cast<int>(len * (active_font->width + active_font->spacing));
}

void FramebufferGraphicsContext::draw_string_centered(
    int y,
    const char* str,
    uint32_t color,
    int x_start,
    int x_end,
    const FontDef* font,
    bool invert)
{
    if (!str)
        return;
    if (x_end < 0)
        x_end = get_width();
    int str_w = get_string_width(str, font);
    int region_w = x_end - x_start;
    int x = x_start + (region_w - str_w) / 2;
    draw_string(x, y, str, color, font, invert);
}

void FramebufferGraphicsContext::draw_bitmap(
    int x,
    int y,
    const uint8_t* bitmap,
    int w,
    int h,
    uint32_t color,
    bool invert)
{
    if (!bitmap || w <= 0 || h <= 0)
        return;

    int byte_width = (w + 7) / 8;
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            uint8_t byte = bitmap[j * byte_width + (i / 8)];
            bool bit_set = (byte & (0x80 >> (i % 8))) != 0;
            if (invert)
                bit_set = !bit_set;

            if (bit_set) {
                set_pixel(x + i, y + j, color);
            }
        }
    }
}
