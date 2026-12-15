// components/display_gfx/host_test/test_display_gfx/main/test_framebuffer_graphics_context.cpp

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "fonts/font5x7.hpp"
#include "fonts/font8x12.hpp"
#include "fonts/font14x22_num.hpp"
#include "framebuffer_graphics_context.hpp"
#include "mocks/mock_hal_display.hpp"

using ::testing::_;
using ::testing::Return;

class FramebufferGraphicsContextTest : public ::testing::Test
{
protected:
    MockHalDisplay mock_display;
};

TEST_F(FramebufferGraphicsContextTest, DefaultInitialization)
{
    FramebufferGraphicsContext gfx(mock_display);
    EXPECT_EQ(gfx.get_width(), 128);
    EXPECT_EQ(gfx.get_height(), 64);
    EXPECT_EQ(gfx.get_buffer_size(), 1024);
    EXPECT_EQ(gfx.get_rotation(), Rotation::ROTATION_0);
}

TEST_F(FramebufferGraphicsContextTest, SetAndGetPixel)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    EXPECT_EQ(gfx.get_pixel(10, 20), 0);

    gfx.set_pixel(10, 20, 1);
    EXPECT_EQ(gfx.get_pixel(10, 20), 1);

    gfx.set_pixel(10, 20, 0);
    EXPECT_EQ(gfx.get_pixel(10, 20), 0);

    // Out of bounds tests
    gfx.set_pixel(-1, 0, 1);
    gfx.set_pixel(128, 0, 1);
    gfx.set_pixel(0, 64, 1);

    EXPECT_EQ(gfx.get_pixel(-1, 0), 0);
    EXPECT_EQ(gfx.get_pixel(128, 0), 0);
    EXPECT_EQ(gfx.get_pixel(0, 64), 0);
}

TEST_F(FramebufferGraphicsContextTest, DrawHLineAndVLine)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    gfx.draw_hline(10, 5, 10, 1);
    for (int x = 10; x < 20; ++x) {
        EXPECT_EQ(gfx.get_pixel(x, 5), 1);
    }
    EXPECT_EQ(gfx.get_pixel(9, 5), 0);
    EXPECT_EQ(gfx.get_pixel(20, 5), 0);

    gfx.draw_vline(15, 10, 5, 1);
    for (int y = 10; y < 15; ++y) {
        EXPECT_EQ(gfx.get_pixel(15, y), 1);
    }
    EXPECT_EQ(gfx.get_pixel(15, 9), 0);
    EXPECT_EQ(gfx.get_pixel(15, 15), 0);
}

TEST_F(FramebufferGraphicsContextTest, DrawRectAndFillRect)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    gfx.draw_rect(5, 5, 10, 10, 1);
    EXPECT_EQ(gfx.get_pixel(5, 5), 1);
    EXPECT_EQ(gfx.get_pixel(14, 5), 1);
    EXPECT_EQ(gfx.get_pixel(5, 14), 1);
    EXPECT_EQ(gfx.get_pixel(14, 14), 1);
    EXPECT_EQ(gfx.get_pixel(7, 7), 0); // Interior is empty

    gfx.clear(0);
    gfx.fill_rect(5, 5, 10, 10, 1);
    EXPECT_EQ(gfx.get_pixel(7, 7), 1); // Interior is filled

    gfx.clear(0);
    gfx.draw_rect(5, 5, 0, 10, 1);
    gfx.fill_rect(5, 5, 10, 0, 1);
    EXPECT_EQ(gfx.get_pixel(5, 5), 0);
}

TEST_F(FramebufferGraphicsContextTest, CenteredRectHelpers)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    // Full screen width (128px), w=20 -> x should be (128 - 20)/2 = 54
    gfx.fill_rect_centered(10, 20, 5, 1);
    EXPECT_EQ(gfx.get_pixel(53, 10), 0);
    EXPECT_EQ(gfx.get_pixel(54, 10), 1);
    EXPECT_EQ(gfx.get_pixel(73, 10), 1);
    EXPECT_EQ(gfx.get_pixel(74, 10), 0);

    // With offsets x_start=20, x_end=100 (region_w=80), w=20 -> x should be 20 + (80 - 20)/2 = 50
    gfx.clear(0);
    gfx.fill_rect_centered(20, 20, 5, 1, 20, 100);
    EXPECT_EQ(gfx.get_pixel(49, 20), 0);
    EXPECT_EQ(gfx.get_pixel(50, 20), 1);
    EXPECT_EQ(gfx.get_pixel(69, 20), 1);
    EXPECT_EQ(gfx.get_pixel(70, 20), 0);

    gfx.clear(0);
    gfx.draw_rect_centered(30, 20, 5, 1);
    EXPECT_EQ(gfx.get_pixel(54, 30), 1);
    EXPECT_EQ(gfx.get_pixel(55, 31), 0);
    EXPECT_EQ(gfx.get_pixel(73, 30), 1);
}

TEST_F(FramebufferGraphicsContextTest, ClearScreen)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    gfx.clear(1);
    EXPECT_EQ(gfx.get_pixel(0, 0), 1);
    EXPECT_EQ(gfx.get_pixel(64, 32), 1);
    EXPECT_EQ(gfx.get_pixel(127, 63), 1);

    gfx.clear(0);
    EXPECT_EQ(gfx.get_pixel(0, 0), 0);
    EXPECT_EQ(gfx.get_pixel(64, 32), 0);
    EXPECT_EQ(gfx.get_pixel(127, 63), 0);
}

TEST_F(FramebufferGraphicsContextTest, FlushDelegatesToHalDisplay)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    EXPECT_CALL(mock_display, flush_buffer(gfx.get_buffer(), gfx.get_buffer_size())).WillOnce(Return(ESP_OK));

    EXPECT_EQ(gfx.flush(), ESP_OK);
}

TEST_F(FramebufferGraphicsContextTest, RotationDimensionsAndPixelMapping)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    gfx.set_rotation(Rotation::ROTATION_90);
    EXPECT_EQ(gfx.get_width(), 64);
    EXPECT_EQ(gfx.get_height(), 128);
    EXPECT_EQ(gfx.get_rotation(), Rotation::ROTATION_90);

    // Set logical pixel (0, 0) under 90 deg rotation
    gfx.set_pixel(0, 0, 1);
    EXPECT_EQ(gfx.get_pixel(0, 0), 1);

    gfx.set_rotation(Rotation::ROTATION_180);
    EXPECT_EQ(gfx.get_width(), 128);
    EXPECT_EQ(gfx.get_height(), 64);
    gfx.clear(0);
    gfx.set_pixel(0, 0, 1);
    EXPECT_EQ(gfx.get_pixel(0, 0), 1);
    EXPECT_EQ(gfx.get_pixel(1, 0), 0);

    gfx.set_rotation(Rotation::ROTATION_270);
    EXPECT_EQ(gfx.get_width(), 64);
    EXPECT_EQ(gfx.get_height(), 128);
    gfx.clear(0);
    gfx.set_pixel(0, 0, 1);
    EXPECT_EQ(gfx.get_pixel(0, 0), 1);
    EXPECT_EQ(gfx.get_pixel(0, 1), 0);
}

TEST_F(FramebufferGraphicsContextTest, FontSelectionAndStringWidth)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    EXPECT_EQ(gfx.get_font(), &font5x7);
    // "TEST" (4 chars) with font5x7 (5+1=6px per char) -> 24px
    EXPECT_EQ(gfx.get_string_width("TEST"), 24);

    gfx.set_font(&font8x12);
    EXPECT_EQ(gfx.get_font(), &font8x12);
    // "TEST" (4 chars) with font8x12 (8+1=9px per char) -> 36px
    EXPECT_EQ(gfx.get_string_width("TEST"), 36);

    // Explicit font argument override
    EXPECT_EQ(gfx.get_string_width("TEST", &font5x7), 24);

    gfx.set_font(nullptr);
    EXPECT_EQ(gfx.get_font(), &font8x12);
    EXPECT_EQ(gfx.get_string_width(nullptr), 0);
    EXPECT_EQ(gfx.get_string_width(""), 0);
}

TEST_F(FramebufferGraphicsContextTest, Font14x22NumAndPermilleSupport)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    // "84.5%" (5 chars) with font14x22_num (14+1=15px per char) -> 75px
    EXPECT_EQ(gfx.get_string_width("84.5%", &font14x22_num), 75);

    // "845\x7F" (4 chars) with font14x22_num -> 60px
    EXPECT_EQ(gfx.get_string_width("845\x7F", &font14x22_num), 60);

    // Render "845\x7F" using font14x22_num at y=11
    gfx.draw_string(0, 11, "845\x7F", 1, &font14x22_num);
}

TEST_F(FramebufferGraphicsContextTest, DrawCharAndStringInvert)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    // Normal draw: 'A' has line 0x7E in column 0 (pixels 1 to 6 set)
    gfx.draw_string(0, 0, "A", 1, &font5x7, false);
    bool normal_has_pixel = (gfx.get_pixel(0, 1) == 1);
    EXPECT_TRUE(normal_has_pixel);

    // Inverted draw: bounding box background is lit (1), character pixel is 0
    gfx.clear(0);
    gfx.draw_string(0, 0, "A", 1, &font5x7, true);
    // Outer corner of 6x7 bounding box should be filled background (1)
    EXPECT_EQ(gfx.get_pixel(5, 6), 1);
}

TEST_F(FramebufferGraphicsContextTest, DrawStringCentered)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    // "HUB" with font5x7 width = 3 * 6 = 18px. Full screen width 128 -> x_start = (128-18)/2 = 55
    gfx.draw_string_centered(0, "HUB", 1, 0, -1, &font5x7);
    // Pixel right before text should be empty
    EXPECT_EQ(gfx.get_pixel(54, 0), 0);
}

TEST_F(FramebufferGraphicsContextTest, DrawBitmap)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    // 8x8 bitmap: diagonal line
    const uint8_t bmp[8] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01};
    gfx.draw_bitmap(0, 0, bmp, 8, 8, 1);

    for (int i = 0; i < 8; ++i) {
        EXPECT_EQ(gfx.get_pixel(i, i), 1);
        if (i > 0) {
            EXPECT_EQ(gfx.get_pixel(i - 1, i), 0);
        }
    }
}

TEST_F(FramebufferGraphicsContextTest, DrawStringNullAndUnsupportedCharAndCircleNoop)
{
    FramebufferGraphicsContext gfx(mock_display, 128, 64);

    gfx.draw_string(0, 0, nullptr, 1);
    gfx.draw_circle(10, 10, 5, 1);

    gfx.clear(0);
    gfx.draw_char(0, 0, static_cast<char>(1), 1, &font5x7, false); // out of range -> '?'
    FramebufferGraphicsContext ref(mock_display, 128, 64);
    ref.draw_char(0, 0, '?', 1, &font5x7, false);

    bool same = true;
    for (size_t i = 0; i < gfx.get_buffer_size(); ++i) {
        if (gfx.get_buffer()[i] != ref.get_buffer()[i]) {
            same = false;
            break;
        }
    }
    EXPECT_TRUE(same);

    // null/empty string paths
    gfx.draw_string_centered(0, nullptr, 1);
    gfx.draw_bitmap(0, 0, nullptr, 8, 8, 1);
}
