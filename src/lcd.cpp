#include "lcd.h"
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/spi.h"
#include "tuning.h"

// Pins: see "Screen pins" in docs/hardware.md.
static constexpr uint PIN_DC = 8;
static constexpr uint PIN_CS = 9;
static constexpr uint PIN_CLK = 10;
static constexpr uint PIN_DIN = 11;
static constexpr uint PIN_RST = 12;
static constexpr uint PIN_BL = 13;
#define LCD_SPI spi1 // the SPI block of PIN_CLK and PIN_DIN

// Shortest serial write cycle, 66 ns (ST7789V datasheet 7.4.3).
static constexpr uint SPI_BAUD = 1000000000 / 66;

// Minimum reset pulse and waits (ST7789V datasheet 7.4.5).
static constexpr uint RESET_PULSE_US = 10;
static constexpr uint RESET_WAIT_MS = 120;
static constexpr uint SLEEP_OUT_WAIT_MS = 5;

// MADCTL: Waveshare's 0x70 with both mirror bits flipped, a half turn.
static constexpr uint8_t SCAN_DIRECTION = 0x70 ^ 0xC0;
// Turned, the picture starts after the unused lines of the 320 line memory.
static constexpr int X_OFFSET = 320 - LCD_SIZE;

// The PWM wraps at 16 bits.
static constexpr uint16_t BACKLIGHT_LEVEL = UINT16_MAX * BACKLIGHT_PERCENT / 100;

static void command(
    uint8_t code,
    const uint8_t* data = nullptr,
    size_t length = 0
) {
    gpio_put(PIN_CS, false);
    gpio_put(PIN_DC, false);
    spi_write_blocking(LCD_SPI, &code, 1);
    gpio_put(PIN_DC, true);
    if (length) spi_write_blocking(LCD_SPI, data, length);
    gpio_put(PIN_CS, true);
}

// Opens a window and starts the pixel write; end_pixels() closes it.
static void begin_pixels(
    int x,
    int y,
    int w,
    int h
) {
    int x0 = x + X_OFFSET, x1 = x0 + w - 1, y1 = y + h - 1;
    const uint8_t columns[] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
    const uint8_t rows[] = {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(y1 >> 8), (uint8_t)y1};
    command(0x2A, columns, sizeof(columns));
    command(0x2B, rows, sizeof(rows));
    command(0x2C); // memory write
    gpio_put(PIN_CS, false);
}

static void end_pixels() {
    gpio_put(PIN_CS, true);
}

// Pixels go high byte first.
static void put_pixel(uint8_t* out, uint16_t color) {
    out[0] = (uint8_t)(color >> 8);
    out[1] = (uint8_t)color;
}

void lcd_init() {
    spi_init(LCD_SPI, SPI_BAUD);
    gpio_set_function(PIN_CLK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_DIN, GPIO_FUNC_SPI);
    static constexpr uint OUTPUTS[] = {PIN_CS, PIN_DC, PIN_RST};
    for (uint pin : OUTPUTS) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
    }
    gpio_put(PIN_CS, true);

    pwm_config config = pwm_get_default_config();
    pwm_init(pwm_gpio_to_slice_num(PIN_BL), &config, true);
    lcd_backlight(false);
    gpio_set_function(PIN_BL, GPIO_FUNC_PWM);

    gpio_put(PIN_RST, false);
    sleep_us(RESET_PULSE_US);
    gpio_put(PIN_RST, true);
    sleep_ms(RESET_WAIT_MS);

    // Settings of Waveshare's demo code (docs/hardware.md): each entry is the
    // command, the data length and the data.
    static constexpr uint8_t SETUP[] = {
        0x36, 1, SCAN_DIRECTION,
        0x3A, 1, 0x05, // 16 bits per pixel
        0xB2, 5, 0x0C, 0x0C, 0x00, 0x33, 0x33, // porches
        0xB7, 1, 0x35, // gate voltages
        0xBB, 1, 0x19, // VCOM
        0xC0, 1, 0x2C,
        0xC2, 1, 0x01,
        0xC3, 1, 0x12,
        0xC4, 1, 0x20,
        0xC6, 1, 0x0F, // frame rate
        0xD0, 2, 0xA4, 0xA1, // power
        0xE0, 14, 0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23, // gamma +
        0xE1, 14, 0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23, // gamma -
        0x21, 0, // inversion on
        0x11, 0, // sleep out
    };
    for (size_t i = 0; i < sizeof(SETUP); i += 2 + SETUP[i + 1]) command(SETUP[i], &SETUP[i + 2], SETUP[i + 1]);
    sleep_ms(SLEEP_OUT_WAIT_MS);
    command(0x29); // display on
}

void lcd_backlight(bool on) {
    pwm_set_gpio_level(PIN_BL, on ? BACKLIGHT_LEVEL : 0);
}

void lcd_fill(
    int x,
    int y,
    int w,
    int h,
    uint16_t color
) {
    if (w <= 0 || h <= 0) return;
    static uint8_t line[LCD_SIZE * 2];
    for (int i = 0; i < w; ++i) put_pixel(&line[i * 2], color);
    begin_pixels(x, y, w, h);
    for (int i = 0; i < h; ++i) spi_write_blocking(LCD_SPI, line, w * 2);
    end_pixels();
}

// Draws one character cell, upright or turned to read bottom to top.
static void draw_char(
    int x,
    int y,
    char c,
    uint16_t fg,
    uint16_t bg,
    bool up
) {
    const uint8_t* glyph = font_glyph(c);
    static uint8_t cell[CHAR_W * CHAR_H * 2];
    int w = up ? CHAR_H : CHAR_W;
    int h = up ? CHAR_W : CHAR_H;
    for (int dy = 0; dy < h; ++dy) {
        for (int dx = 0; dx < w; ++dx) {
            int column = (up ? h - 1 - dy : dx) / TEXT_SCALE;
            int row = (up ? dx : dy) / TEXT_SCALE;
            bool lit = column < FONT_COLUMNS && (glyph[column] >> row) & 1;
            put_pixel(&cell[(dy * w + dx) * 2], lit ? fg : bg);
        }
    }
    begin_pixels(x, y, w, h);
    spi_write_blocking(LCD_SPI, cell, sizeof(cell));
    end_pixels();
}

void lcd_text(
    int x,
    int y,
    const char* text,
    uint16_t fg,
    uint16_t bg
) {
    for (; *text; ++text, x += CHAR_W) draw_char(x, y, *text, fg, bg, false);
}

void lcd_text_up(
    int x,
    int y,
    const char* text,
    uint16_t fg,
    uint16_t bg
) {
    for (; *text; ++text, y -= CHAR_W) draw_char(x, y - CHAR_W, *text, fg, bg, true);
}

int lcd_text_width(const char* text) {
    int length = (int)strlen(text);
    return length ? length * CHAR_W - TEXT_SCALE : 0;
}
