#include "lcd.h"
#include "board.h"
#include "safety_monitor.h"
#include "../timebase.h"

#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdio.h>
#include <string.h>
#include "play_bow_beads.h"

#define TFT_WIDTH 160u
#define TFT_HEIGHT 128u
#define TFT_BLACK 0x0000u
#define TFT_WHITE 0xFFFFu
#define TFT_CYAN  0x07FFu
#define TFT_GREEN 0x07E0u
#define TFT_RED   0xF800u
#define TFT_YELLOW 0xFFE0u
#define LINE_CHARS 24u
#define LINE_COUNT 6u
#define CHUNK_CHARS 6u
#define LINE_CHUNKS (LINE_CHARS / CHUNK_CHARS)
#define PLAY_BOW_X 112u
#define PLAY_BOW_Y 31u
#define PLAY_BOW_STEP_MS 175u

/* Columns of a 5x7 font for the labels, status messages and numeric values. */
static const uint8_t glyphs[][5] PROGMEM = {
    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, /* 0, 1 */
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39},
    {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E},
    {0x7E,0x09,0x09,0x09,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, /* A, B */
    {0x3E,0x41,0x41,0x41,0x22}, {0x7F,0x41,0x41,0x22,0x1C},
    {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F},
    {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01},
    {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F},
    {0x3E,0x41,0x41,0x41,0x3E}, {0x7F,0x09,0x09,0x09,0x06},
    {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01},
    {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F},
    {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43},
    {0x00,0x36,0x36,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, /* : - */
    {0x00,0x60,0x60,0x00,0x00}, {0x00,0x00,0x00,0x00,0x00}  /* . space */
};
static char desired_lines[LINE_COUNT][LINE_CHARS];
static char saved_lines[LINE_COUNT][LINE_CHARS];
static uint16_t desired_colors[LINE_COUNT];
static uint16_t saved_colors[LINE_COUNT][LINE_CHUNKS];
static const uint8_t play_bow_sequence[] PROGMEM = {
    0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 11
};

static void spi_write(uint8_t value)
{
    SPDR0 = value;
    while (!(SPSR0 & _BV(SPIF))) {
    }
    (void)SPDR0;
}

/* The only connected display is TFT1 on PB2. PC5 is unused. */
static void display_select(void)
{
    TFT1_CS_PORT &= (uint8_t)~_BV(TFT1_CS_BIT);
}

static void display_deselect(void)
{
    TFT1_CS_PORT |= _BV(TFT1_CS_BIT);
}

static void command(uint8_t opcode, const uint8_t *data, uint8_t length)
{
    display_select();
    TFT_DC_PORT &= (uint8_t)~_BV(TFT_DC_BIT);
    spi_write(opcode);
    TFT_DC_PORT |= _BV(TFT_DC_BIT);
    for (uint8_t i = 0; i < length; ++i) {
        spi_write(data[i]);
    }
    display_deselect();
}

static void window(uint8_t x, uint8_t y, uint8_t width, uint8_t height)
{
    const uint8_t col = x + TFT_X_OFFSET;
    const uint8_t row = y + TFT_Y_OFFSET;
    const uint8_t columns[] = {0, col, 0, col + width - 1u};
    const uint8_t rows[] = {0, row, 0, row + height - 1u};
    command(0x2A, columns, sizeof(columns));
    command(0x2B, rows, sizeof(rows));
    display_select();
    TFT_DC_PORT &= (uint8_t)~_BV(TFT_DC_BIT);
    spi_write(0x2C);
    TFT_DC_PORT |= _BV(TFT_DC_BIT);
}

static void pixel(uint16_t color)
{
    spi_write((uint8_t)(color >> 8));
    spi_write((uint8_t)color);
}

static void draw_play_bow(uint8_t frame)
{
    window(PLAY_BOW_X, PLAY_BOW_Y, PLAY_BOW_WIDTH, PLAY_BOW_HEIGHT);
    for (uint8_t y = 0; y < PLAY_BOW_BEAD_HEIGHT; ++y) {
        for (uint8_t repeat = 0; repeat < PLAY_BOW_BEAD_SCALE; ++repeat) {
            for (uint8_t x = 0; x < PLAY_BOW_BEAD_WIDTH; ++x) {
                const uint16_t offset = (uint16_t)y * PLAY_BOW_BEAD_WIDTH + x;
                const uint8_t shade = pgm_read_byte(&play_bow_frames[frame][offset]);
                const uint16_t color = pgm_read_word(&play_bow_palette[shade]);
                for (uint8_t pixel_x = 0; pixel_x < PLAY_BOW_BEAD_SCALE; ++pixel_x) {
                    pixel(color);
                }
            }
        }
    }
    display_deselect();
}

static uint8_t glyph_index(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return 10u + c - 'A';
    if (c == ':') return 36u;
    if (c == '-') return 37u;
    if (c == '.') return 38u;
    return 39u;
}

static void text(uint8_t x, uint8_t y, const char *line, uint8_t length, uint16_t color)
{
    uint8_t indices[LINE_CHARS];
    for (uint8_t i = 0; i < length; ++i) {
        indices[i] = glyph_index(line[i]);
    }
    window(x, y, length * 6u, 8u);
    for (uint8_t row = 0; row < 8u; ++row) {
        const uint8_t row_mask = _BV(row);
        for (uint8_t i = 0; i < length; ++i) {
            for (uint8_t col = 0; col < 5u; ++col) {
                const uint8_t bits = pgm_read_byte(&glyphs[indices[i]][col]);
                pixel(bits & row_mask ? color : TFT_BLACK);
            }
            pixel(TFT_BLACK);
        }
    }
    display_deselect();
}

static void update_line(uint8_t index, const char *line, uint16_t color)
{
    const uint8_t length = strlen(line);
    memcpy(desired_lines[index], line, length);
    memset(desired_lines[index] + length, ' ', LINE_CHARS - length);
    desired_colors[index] = color;
}

void lcd_service(void)
{
    static uint8_t next_chunk;
    static uint8_t play_bow_step;
    static uint32_t last_play_bow_ms;
    const uint32_t now = timebase_millis();
    if (now - last_play_bow_ms >= PLAY_BOW_STEP_MS) {
        last_play_bow_ms = now;
        if (++play_bow_step >= sizeof(play_bow_sequence)) {
            play_bow_step = 0;
        }
        draw_play_bow(pgm_read_byte(&play_bow_sequence[play_bow_step]));
        return;
    }
    for (uint8_t scanned = 0; scanned < LINE_COUNT * LINE_CHUNKS; ++scanned) {
        const uint8_t row = next_chunk / LINE_CHUNKS;
        const uint8_t chunk = next_chunk % LINE_CHUNKS;
        const uint8_t offset = chunk * CHUNK_CHARS;
        const char *desired = desired_lines[row] + offset;
        char *saved = saved_lines[row] + offset;
        next_chunk = (next_chunk + 1u) % (LINE_COUNT * LINE_CHUNKS);
        if (memcmp(desired, saved, CHUNK_CHARS) == 0 &&
            (saved_colors[row][chunk] == desired_colors[row] ||
             memcmp(desired, "      ", CHUNK_CHARS) == 0)) {
            continue;
        }
        text(7u + offset * 6u, 26u + row * 16u, desired, CHUNK_CHARS, desired_colors[row]);
        memcpy(saved, desired, CHUNK_CHARS);
        saved_colors[row][chunk] = desired_colors[row];
        return;
    }
}

void lcd_init(void)
{
    display_deselect();
    TFT_SPI_DDR |= _BV(TFT_MOSI_BIT) | _BV(TFT_SCK_BIT);
    TFT1_CS_DDR |= _BV(TFT1_CS_BIT);
    TFT_DC_DDR |= _BV(TFT_DC_BIT);
    SPCR0 = _BV(SPE) | _BV(MSTR);
    SPSR0 = _BV(SPI2X);

    command(0x01, NULL, 0); /* Software reset, independent of control GPIO. */
    _delay_ms(150);
    command(0x11, NULL, 0); /* Exit sleep. */
    _delay_ms(150);
    const uint8_t rgb565 = 0x05;
    const uint8_t orientation = TFT_MADCTL;
    command(0x3A, &rgb565, 1);
    command(0x36, &orientation, 1);
    command(0x20, NULL, 0); /* Normal color polarity. */
    command(0x13, NULL, 0); /* Normal display mode. */
    _delay_ms(10);
    window(0, 0, TFT_WIDTH, TFT_HEIGHT);
    for (uint16_t i = 0; i < TFT_WIDTH * TFT_HEIGHT; ++i) {
        pixel(TFT_BLACK);
    }
    display_deselect();
    memset(saved_lines, ' ', sizeof(saved_lines));
    memset(desired_lines, ' ', sizeof(desired_lines));
    command(0x29, NULL, 0);
    text(7, 8, "THERMOPAL", 9, TFT_CYAN);
    draw_play_bow(0);
}

static void format_temperature(char *value, int16_t centi, bool valid)
{
    if (!valid) {
        strcpy(value, "--.-");
        return;
    }
    const uint16_t magnitude = centi < 0 ? (uint16_t)(-((int32_t)centi)) : (uint16_t)centi;
    const unsigned tenths = (magnitude + 5u) / 10u;
    snprintf(value, 9u, "%s%u.%u", centi < 0 ? "-" : "", tenths / 10u, tenths % 10u);
}

static const char *fault_text(uint8_t faults, uint8_t extra)
{
    if (faults & SAFETY_FAULT_SENSOR) return "SENSOR FAULT";
    if (faults & SAFETY_FAULT_TIMEOUT) return "SENSOR TIMEOUT";
    if (faults & SAFETY_FAULT_PLATE_HIGH) return "PLATE HOT";
    if (faults & SAFETY_FAULT_FIN_HIGH) return "FIN HOT";
    if (extra & FAULT_DIAG) return "BRIDGE FAULT";
    if (extra & FAULT_VIN) return "VIN FAULT";
    if (extra & FAULT_PLATE_COLD) return "PLATE COLD";
    if (extra & FAULT_FIN_COLD) return "FIN COLD";
    return "HOLD SET TO RESET";
}

void lcd_update(const system_t *system, temperature_data_t temp, bool temp_ready,
                bool power_ready, bool at_target, uint8_t faults, uint8_t extra_faults)
{
    char line[LINE_CHARS + 1u];
    char value[9];
    format_temperature(value, temp.plate_centi_c, temp.plate_valid);
    snprintf(line, sizeof(line), "CURRENT: %s C", value);
    update_line(0, line, TFT_WHITE);
    if (system->settings.target_valid) {
        snprintf(line, sizeof(line), "TARGET: %d C", system->settings.target_centi / 100);
    } else {
        strcpy(line, "TARGET: -- C");
    }
    update_line(1, line, TFT_YELLOW);
    format_temperature(value, temp.fin_centi_c, temp.fin_valid);
    snprintf(line, sizeof(line), "FIN: %s C", value);
    update_line(2, line, TFT_WHITE);
    update_line(3, system->settings.mode == MODE_HEATING ?
                "MODE: HEATING" : "MODE: COOLING", TFT_CYAN);

    const char *detail = THERMOPAL_POWER_STAGE ? "" : "USB TEST";
    const char *status = "STATUS: OFF";
    uint16_t color = TFT_WHITE;
    if (system->state == STATE_FAULT) {
        status = "STATUS: FAULT";
        color = TFT_RED;
        detail = fault_text(faults, extra_faults);
    } else if (system->state == STATE_RUNNING) {
        status = power_ready && at_target ? "STATUS: AT TARGET" : "STATUS: RUNNING";
        color = TFT_GREEN;
        if (!power_ready) detail = "WAIT VIN";
    } else if (!temp_ready) {
        detail = "WAIT SENSOR";
    }
    switch (system->notice) {
        case UI_SENSOR: detail = "CHECK SENSORS"; break;
        case UI_SELECT: detail = "SET TARGET FIRST"; break;
        case UI_RANGE: detail = "PLATE RANGE 0-50 C"; break;
        case UI_REVERSE: detail = "DIRECTION INTERLOCK"; break;
        case UI_RELAY_WAIT: detail = "RELAY RELEASING"; break;
        case UI_RESET_WAIT: detail = "CHECKING RESET"; break;
        case UI_NONE: break;
    }
    update_line(4, status, color);
    update_line(5, detail, color);
}
