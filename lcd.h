// Driver of the Waveshare Pico-LCD-1.3: a 240x240 ST7789 over SPI, turned so
// the keys are on the left. Drawing blocks until sent. There is no framebuffer.
#pragma once
#include <stdint.h>
#include "font.h"

static constexpr int LCD_SIZE = 240; // pixels, square

// Text cell: a glyph and one column of spacing, each pixel doubled so it is
// readable on the 1.3 inch screen.
static constexpr int TEXT_SCALE = 2;
static constexpr int CHAR_W = (FONT_COLUMNS + 1) * TEXT_SCALE;
static constexpr int CHAR_H = FONT_ROWS * TEXT_SCALE;

// RGB565 colour from 8-bit components.
constexpr uint16_t rgb(int r, int g, int b) {
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

// Sets up the pins and the controller, with the backlight off. Blocks about
// 130 ms.
void lcd_init();

void lcd_backlight(bool on);

void lcd_fill(
    int x,
    int y,
    int w,
    int h,
    uint16_t color
);

// Draws text (see font.h for the characters) with its top left corner at x, y.
void lcd_text(
    int x,
    int y,
    const char* text,
    uint16_t fg,
    uint16_t bg
);

// Draws text reading bottom to top, CHAR_H wide, with its bottom left corner at
// x, y.
void lcd_text_up(
    int x,
    int y,
    const char* text,
    uint16_t fg,
    uint16_t bg
);

// Length of text in pixels along the reading direction, without the last
// character's spacing.
int lcd_text_width(const char* text);
