#include "lcd.h"
#include "board.h"
#include "safety_monitor.h"
#include "../timebase.h"

#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdio.h>
#include <string.h>
#include "naiwa_sprites.h"
#include "naiwa_touch_sprites.h"

#if NAIWA_TOUCH_WIDTH != NAIWA_WIDTH || NAIWA_TOUCH_HEIGHT != NAIWA_HEIGHT
#error "Touch and persistent sprites must have the same 32x40 dimensions."
#endif

/* Panel geometry, RGB565 colors, and incremental text layout. */
/* 屏幕尺寸、RGB565 颜色及分批更新的文字布局。 */
#define TFT_WIDTH 160u
#define TFT_HEIGHT 128u
#define TFT_BLACK 0x0000u
#define TFT_WHITE 0xFFFFu
#define TFT_CYAN  0x07FFu
#define TFT_GREEN 0x07E0u
#define TFT_YELLOW 0xFFE0u
#define TFT_CORAL 0xFC0Eu
#define TFT_ICE 0x967Fu
#define TFT_AMBER 0xFE48u
#define TFT_MUTED 0x9CF3u
#define TFT_RULE 0x2945u
#define LINE_CHARS 24u
#define LINE_CHUNKS 4u
#define TEXT_LEFT 7u
#define NAIWA_X 96u
#define NAIWA_Y 18u
#define NAIWA_SCALE 2u
#define NAIWA_PIXEL_WIDTH (NAIWA_WIDTH * NAIWA_SCALE)
#define FONT_WIDTH 6u
#define FONT_HEIGHT 8u

/* Each line has a fixed region and maximum text length. / 每行文字有固定区域和最大长度。 */
enum { LINE_CURRENT, LINE_TARGET, LINE_FIN, LINE_MODE, LINE_STATUS, LINE_DETAIL, LINE_COUNT };
typedef struct {
    uint8_t y;
    uint8_t chars;
    uint8_t scale;
    uint8_t chunk_chars;
} line_layout_t;

static const line_layout_t layouts[LINE_COUNT] PROGMEM = {
    [LINE_CURRENT] = {35u, 6u, 2u, 2u},
    [LINE_TARGET]  = {57u, 14u, 1u, 6u},
    [LINE_FIN]     = {70u, 14u, 1u, 6u},
    [LINE_MODE]    = {83u, 14u, 1u, 6u},
    [LINE_STATUS]  = {104u, LINE_CHARS, 1u, 6u},
    [LINE_DETAIL]  = {117u, LINE_CHARS, 1u, 6u}
};

/* 5x7 font columns for labels, status, and values. / 标签、状态和数值使用的 5x7 字模列数据。 */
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
    {0x00,0x60,0x60,0x00,0x00}, {0x00,0x00,0x00,0x00,0x00}, /* . space */
    {0x02,0x05,0x02,0x00,0x00} /* degree sign / 度数符号 */
};
static char desired_lines[LINE_COUNT][LINE_CHARS];
/* Desired and drawn content are separate to skip unchanged chunks. */
/* 将目标内容与已绘制内容分开，以跳过未变化的文字块。 */
static char saved_lines[LINE_COUNT][LINE_CHARS];
static uint16_t desired_colors[LINE_COUNT];
static uint16_t saved_colors[LINE_COUNT][LINE_CHUNKS];
static uint8_t next_text_chunk;

static void spi_write(uint8_t value)
{
    /* Wait for the display SPI transfer to complete. / 等待屏幕 SPI 传输完成。 */
    SPDR0 = value;
    while (!(SPSR0 & _BV(SPIF))) {
    }
    (void)SPDR0;
}

/* The connected display is TFT1 on PB2. / 所连接的屏幕为 PB2 上的 TFT1。 */
static void display_select(void)
{
    TFT1_CS_PORT &= (uint8_t)~_BV(TFT1_CS_BIT);
}

/* Release CS to end the current SPI transaction. / 释放 CS，结束当前 SPI 传输。 */
static void display_deselect(void)
{
    TFT1_CS_PORT |= _BV(TFT1_CS_BIT);
}

static void command(uint8_t opcode, const uint8_t *data, uint8_t length)
{
    /* DC low sends the opcode; DC high sends its payload. / DC 低电平发送命令，高电平发送数据。 */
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
    /* Set an inclusive address window and enter RAM write mode. */
    /* 设置包含末端坐标的绘制窗口，并进入显存写入模式。 */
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
    /* ST7735 expects RGB565 high byte first. / ST7735 要求 RGB565 高字节先发送。 */
    spi_write((uint8_t)(color >> 8));
    spi_write((uint8_t)color);
}

/* Mascot scenes mirror application state without changing it. / 吉祥物场景映射应用状态，不改变控制状态。 */
/* HEAT and COOL follow the selected mode in standby and while running. */
/* HEAT/COOL 跟随所选模式，待机和运行时都显示。 */
typedef enum {
    MASCOT_HEAT, MASCOT_COOL, MASCOT_SET, MASCOT_READY, MASCOT_FAULT
} mascot_scene_t;
/* The mode scenes repeat their storyboard gesture on this period. */
/* 模式场景按此周期重复故事板中的动作。 */
#define MASCOT_MODE_CYCLE_MS 3000u
enum { ICON_NONE, ICON_HEAT, ICON_COOL, ICON_FAULT, ICON_SIDE = 7u };

static const uint8_t mascot_icons[][ICON_SIDE] PROGMEM = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x12, 0x24, 0x24, 0x12, 0x09, 0x09, 0x12},
    {0x08, 0x2A, 0x1C, 0x7F, 0x1C, 0x2A, 0x08},
    {0x08, 0x1C, 0x14, 0x36, 0x36, 0x77, 0x7F}
};
static mascot_scene_t mascot_scene;
static uint32_t mascot_since;
static bool celebrated_target;
static touch_pose_t mascot_touch_pose;

/* Draw one sprite row, then return to control/sampling. / 每次绘制一行精灵图，然后让控制和采样继续运行。 */
static void draw_mascot_strip(uint8_t pose, uint8_t palette, uint8_t row)
{
    /* Decode a row, then scale it 2x without touching the text regions. */
    /* 先解码一行，再放大两倍绘制，不覆盖文字区域。 */
    const bool touch_sprite = pose >= NAIWA_POSE_COUNT;
    uint8_t indices[NAIWA_WIDTH];
    if (touch_sprite) {
        const uint8_t touch_index = pose - NAIWA_POSE_COUNT;
        const uint8_t *data = naiwa_touch_data +
            pgm_read_word(&naiwa_touch_offsets[touch_index]);
        for (uint8_t previous = 0; previous < row; ++previous) {
            const uint8_t length = pgm_read_byte(data + 1u);
            data += 2u + (length + 1u) / 2u;
        }
        const uint8_t start = pgm_read_byte(data++);
        const uint8_t length = pgm_read_byte(data++);
        for (uint8_t x = 0; x < NAIWA_WIDTH; ++x) {
            if (x < start || x - start >= length) {
                indices[x] = 0;
            } else {
                const uint8_t offset = x - start;
                const uint8_t pair = pgm_read_byte(data + offset / 2u);
                indices[x] = offset & 1u ? pair & 0x0Fu : pair >> 4;
            }
        }
    } else {
        const uint8_t *data = &naiwa_poses[pose][(uint16_t)row * NAIWA_ROW_BYTES];
        for (uint8_t x = 0; x < NAIWA_WIDTH; x += 2u) {
            const uint8_t pair = pgm_read_byte(data + x / 2u);
            indices[x] = pair >> 4;
            indices[x + 1u] = pair & 0x0Fu;
        }
    }
    window(NAIWA_X, NAIWA_Y + row * NAIWA_SCALE, NAIWA_PIXEL_WIDTH, NAIWA_SCALE);
    for (uint8_t repeat = 0; repeat < NAIWA_SCALE; ++repeat) {
        for (uint8_t x = 0; x < NAIWA_WIDTH; ++x) {
            const uint16_t color = touch_sprite ?
                pgm_read_word(&naiwa_touch_palette[indices[x]]) :
                pgm_read_word(&naiwa_palettes[palette][indices[x]]);
            pixel(color);
            pixel(color);
        }
    }
    display_deselect();
}

static void draw_mascot_icon(uint8_t icon, uint16_t color)
{
    /* Expand a 7x7 monochrome icon into the TFT accent color. */
    /* 将 7x7 单色图标放大并绘制为当前强调色。 */
    window(138u, 3u, ICON_SIDE * NAIWA_SCALE, ICON_SIDE * NAIWA_SCALE);
    for (uint8_t y = 0; y < ICON_SIDE; ++y) {
        const uint8_t bits = pgm_read_byte(&mascot_icons[icon][y]);
        for (uint8_t repeat = 0; repeat < NAIWA_SCALE; ++repeat) {
            for (uint8_t x = 0; x < ICON_SIDE; ++x) {
                const uint16_t shade = bits & _BV(ICON_SIDE - 1u - x) ? color : TFT_BLACK;
                pixel(shade);
                pixel(shade);
            }
        }
    }
    display_deselect();
}

static void service_mascot(uint32_t now)
{
    /* Choose pose by scene and elapsed time, then render incrementally. */
    /* 按场景与经过时间选取姿态，再分批绘制。 */
    static uint8_t drawn_pose = UINT8_MAX;
    static uint8_t drawn_icon = UINT8_MAX;
    static uint8_t next_row;
    uint8_t pose = NAIWA_IDLE;
    uint8_t palette = NAIWA_GOLD;
    uint8_t icon = ICON_NONE;
    uint16_t accent = TFT_BLACK;
    const uint32_t elapsed = now - mascot_since;

    /* The storyboard clock runs even while a touch reaction covers its pose. */
    /* 即使触摸表情暂时覆盖了故事板姿态，故事板计时仍继续。 */
    switch (mascot_scene) {
        case MASCOT_SET:
            if (elapsed < 650u) pose = NAIWA_THINK;
            break;
        case MASCOT_HEAT:
            if (elapsed >= MASCOT_MODE_CYCLE_MS) mascot_since = now;
            pose = elapsed >= 140u && elapsed < 570u ? NAIWA_HEAT_PAT : NAIWA_HEAT_REST;
            palette = NAIWA_HEAT;
            icon = ICON_HEAT;
            accent = TFT_CORAL;
            break;
        case MASCOT_COOL:
            if (elapsed >= MASCOT_MODE_CYCLE_MS) mascot_since = now;
            pose = ((elapsed >= 120u && elapsed < 280u) || (elapsed >= 420u && elapsed < 600u))
                       ? NAIWA_COOL_SHIVER : NAIWA_COOL_REST;
            palette = NAIWA_COOL;
            icon = ICON_COOL;
            accent = TFT_ICE;
            break;
        case MASCOT_READY:
            pose = NAIWA_READY;
            break;
        case MASCOT_FAULT:
            pose = NAIWA_FAULT;
            icon = ICON_FAULT;
            accent = TFT_AMBER;
            break;
    }
    if (mascot_touch_pose != TOUCH_POSE_NONE) {
        pose = NAIWA_POSE_COUNT + (uint8_t)mascot_touch_pose - 1u;
    }
    if (pose != drawn_pose) {
        /* A new pose restarts its row scan. / 新姿态从第一行重新绘制。 */
        drawn_pose = pose;
        next_row = 0;
    }
    if (icon != drawn_icon) {
        draw_mascot_icon(icon, accent);
        drawn_icon = icon;
    } else if (next_row < NAIWA_HEIGHT) {
        draw_mascot_strip(drawn_pose, palette, next_row++);
    }
}

static void update_mascot(const system_t *system, bool at_target, touch_pose_t touch_pose)
{
    /* Choose the storyboard scene independently of the temporary touch pose. */
    /* 故事板场景的选择不受临时触摸表情影响。 */
    static bool have_settings;
    static bool setting_feedback;
    static bool ready_feedback;
    static uint32_t setting_since;
    static uint32_t ready_since;
    static settings_t previous;
    const settings_t *settings = &system->settings;
    const bool setting_changed = have_settings && (previous.mode != settings->mode ||
        previous.target_valid != settings->target_valid ||
        (settings->target_valid && previous.target_centi != settings->target_centi));
    previous = *settings;
    have_settings = true;
    const uint32_t now = timebase_millis();
    /* Outside fault and brief feedback, show the selected mode's scene. */
    /* 除故障和短暂反馈外，显示当前所选模式的场景。 */
    mascot_scene_t next = settings->mode == MODE_HEATING ? MASCOT_HEAT : MASCOT_COOL;

    if (setting_changed) {
        setting_feedback = true;
        setting_since = now;
    }
    if (setting_feedback && now - setting_since >= 700u) setting_feedback = false;
    if (system->state != STATE_RUNNING) {
        celebrated_target = false;
        ready_feedback = false;
    } else if (!celebrated_target && at_target) {
        celebrated_target = true;
        ready_feedback = true;
        ready_since = now;
    }
    if (ready_feedback && now - ready_since >= 750u) ready_feedback = false;

    if (system->state == STATE_FAULT) {
        next = MASCOT_FAULT;
        if (mascot_scene != MASCOT_FAULT) next_text_chunk = LINE_STATUS * LINE_CHUNKS;
    } else if (ready_feedback) {
        next = MASCOT_READY;
    } else if (setting_feedback) {
        next = MASCOT_SET;
    }
    mascot_touch_pose = touch_pose;
    if (next != mascot_scene || (next == MASCOT_SET && setting_changed)) {
        /* A state transition starts its own storyboard animation. */
        /* 每次场景切换都从头播放该场景的故事板动画。 */
        const bool resume = mascot_scene == MASCOT_READY &&
                            (next == MASCOT_HEAT || next == MASCOT_COOL);
        mascot_scene = next;
        mascot_since = resume ? now - 600u : now;
    }
}

static uint8_t glyph_index(char c)
{
    /* Unsupported characters become spaces. / 不支持的字符显示为空格。 */
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return 10u + c - 'A';
    if (c == ':') return 36u;
    if (c == '-') return 37u;
    if (c == '.') return 38u;
    if (c == '\x7F') return 40u;
    return 39u;
}

static void text(uint8_t x, uint8_t y, const char *line, uint8_t length,
                 uint8_t scale, uint16_t color)
{
    /* Render a fixed text window, including black background pixels. */
    /* 在固定文字窗口中绘制字形，并写入黑色背景像素。 */
    uint8_t indices[LINE_CHARS];
    for (uint8_t i = 0; i < length; ++i) {
        indices[i] = glyph_index(line[i]);
    }
    window(x, y, length * FONT_WIDTH * scale, FONT_HEIGHT * scale);
    for (uint8_t row = 0; row < FONT_HEIGHT; ++row) {
        const uint8_t row_mask = _BV(row);
        for (uint8_t repeat = 0; repeat < scale; ++repeat) {
            for (uint8_t i = 0; i < length; ++i) {
                for (uint8_t col = 0; col < 5u; ++col) {
                    const uint8_t bits = pgm_read_byte(&glyphs[indices[i]][col]);
                    const uint16_t shade = bits & row_mask ? color : TFT_BLACK;
                    pixel(shade);
                    if (scale == 2u) pixel(shade);
                }
                pixel(TFT_BLACK);
                if (scale == 2u) pixel(TFT_BLACK);
            }
        }
    }
    display_deselect();
}

static void update_line(uint8_t index, const char *line, uint16_t color)
{
    /* Pad to full width so shortening a message erases stale characters. */
    /* 补齐整行宽度，使较短的新消息覆盖旧文字。 */
    size_t length = strlen(line);
    if (length > LINE_CHARS) length = LINE_CHARS;
    memcpy(desired_lines[index], line, length);
    memset(desired_lines[index] + length, ' ', LINE_CHARS - length);
    desired_colors[index] = color;
}

void lcd_service(void)
{
    /* Text is chunked so long messages stay below art and each call is short. */
    /* 文字分块更新；长故障信息放在图像下方，且每次调用都较短。 */
    for (uint8_t scanned = 0; scanned < LINE_COUNT * LINE_CHUNKS; ++scanned) {
        const uint8_t row = next_text_chunk / LINE_CHUNKS;
        const uint8_t chunk = next_text_chunk % LINE_CHUNKS;
        const line_layout_t *layout = &layouts[row];
        const uint8_t chunk_chars = pgm_read_byte(&layout->chunk_chars);
        const uint8_t offset = chunk * chunk_chars;
        const uint8_t limit = pgm_read_byte(&layout->chars);
        next_text_chunk = (next_text_chunk + 1u) % (LINE_COUNT * LINE_CHUNKS);
        if (offset >= limit) continue;
        const uint8_t remaining = limit - offset;
        const uint8_t length = remaining < chunk_chars ? remaining : chunk_chars;
        const char *desired = desired_lines[row] + offset;
        char *saved = saved_lines[row] + offset;
        if (memcmp(desired, saved, length) == 0 &&
            (saved_colors[row][chunk] == desired_colors[row] ||
             memcmp(desired, "      ", length) == 0)) {
            continue;
        }
        const uint8_t scale = pgm_read_byte(&layout->scale);
        text(TEXT_LEFT + offset * FONT_WIDTH * scale, pgm_read_byte(&layout->y),
             desired, length, scale, desired_colors[row]);
        memcpy(saved, desired, length);
        saved_colors[row][chunk] = desired_colors[row];
        return;
    }
    service_mascot(timebase_millis());
}

void lcd_init(void)
{
    /* Reset, configure RGB565 orientation, clear panel, then draw static UI. */
    /* 复位并设置 RGB565 与方向，清屏后绘制固定界面。 */
    display_deselect();
    TFT_SPI_DDR |= _BV(TFT_MOSI_BIT) | _BV(TFT_SCK_BIT);
    TFT1_CS_DDR |= _BV(TFT1_CS_BIT);
    TFT_DC_DDR |= _BV(TFT_DC_BIT);
    SPCR0 = _BV(SPE) | _BV(MSTR);
    SPSR0 = _BV(SPI2X);

    command(0x01, NULL, 0); /* Software reset. / 软件复位。 */
    _delay_ms(150);
    command(0x11, NULL, 0); /* Exit sleep. / 退出休眠。 */
    _delay_ms(150);
    const uint8_t rgb565 = 0x05;
    const uint8_t orientation = TFT_MADCTL;
    command(0x3A, &rgb565, 1);
    command(0x36, &orientation, 1);
    command(0x20, NULL, 0); /* Normal color polarity. / 正常颜色极性。 */
    command(0x13, NULL, 0); /* Normal display mode. / 正常显示模式。 */
    _delay_ms(10);
    window(0, 0, TFT_WIDTH, TFT_HEIGHT);
    for (uint16_t i = 0; i < TFT_WIDTH * TFT_HEIGHT; ++i) {
        pixel(TFT_BLACK);
    }
    display_deselect();
    memset(saved_lines, ' ', sizeof(saved_lines));
    memset(desired_lines, ' ', sizeof(desired_lines));
    command(0x29, NULL, 0);
    text(TEXT_LEFT, 5u, "THERMOPAL", 9u, 1u, TFT_CYAN);
    text(TEXT_LEFT, 22u, "CURRENT", 7u, 1u, TFT_MUTED);
    text(83u, 42u, "\x7F" "C", 2u, 1u, TFT_MUTED);
    window(TEXT_LEFT, 100u, 146u, 1u);
    for (uint8_t x = 0; x < 146u; ++x) pixel(TFT_RULE);
    display_deselect();
}

static void format_temperature(char *value, int16_t centi, bool valid)
{
    /* Display 0.01 C readings to one decimal; invalid values show dashes. */
    /* 将 0.01 摄氏度读数显示为一位小数；无效读数显示横线。 */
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
    /* Show the highest-priority fault that fits the detail line. */
    /* 从故障中选取优先级最高的一项显示在详情行。 */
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
                bool power_ready, bool power_off_verified, bool at_target,
                touch_pose_t touch_pose, uint8_t faults, uint8_t extra_faults)
{
    /* Build desired lines; lcd_service() performs the actual SPI drawing. */
    /* 这里只准备目标文字；实际 SPI 绘制由 lcd_service() 执行。 */
    update_mascot(system, at_target, touch_pose);
    char line[LINE_CHARS + 1u];
    char value[9];
    format_temperature(value, temp.plate_centi_c, temp.plate_valid);
    update_line(LINE_CURRENT, value, TFT_WHITE);
    if (system->settings.target_valid) {
        snprintf(line, sizeof(line), "TARGET: %d C", system->settings.target_centi / 100);
    } else {
        strcpy(line, "TARGET: -- C");
    }
    update_line(LINE_TARGET, line, TFT_YELLOW);
    format_temperature(value, temp.fin_centi_c, temp.fin_valid);
    snprintf(line, sizeof(line), "FIN: %s C", value);
    update_line(LINE_FIN, line, TFT_WHITE);
    const bool heating = system->settings.mode == MODE_HEATING;
    update_line(LINE_MODE, heating ? "MODE: HEATING" : "MODE: COOLING", heating ? TFT_CORAL : TFT_ICE);

    const char *detail = THERMOPAL_POWER_STAGE ?
                         (system->settings.target_valid ? "PRESS START" : "SET TARGET") : "USB TEST";
    const char *status = "STATUS: STANDBY";
    uint16_t color = TFT_WHITE;
    if (system->state == STATE_FAULT) {
        status = "STATUS: FAULT";
        color = TFT_AMBER;
        detail = fault_text(faults, extra_faults);
    } else if (system->state == STATE_RUNNING) {
        status = power_ready && at_target ? "STATUS: AT TARGET" : "STATUS: RUNNING";
        color = TFT_GREEN;
        detail = power_ready ? (THERMOPAL_POWER_STAGE ? "" : "USB TEST") : "WAIT VIN";
    } else if (!temp_ready) {
        detail = "WAIT SENSOR";
    }
    switch (system->notice) {
        /* User notices override the normal detail message. / 用户提示覆盖常规详情信息。 */
        case UI_SENSOR: detail = "CHECK SENSORS"; break;
        case UI_SELECT: detail = "SET TARGET FIRST"; break;
        case UI_RANGE: detail = "PLATE RANGE 0-50 C"; break;
        case UI_REVERSE: detail = "DIRECTION INTERLOCK"; break;
        case UI_RELAY_WAIT: detail = "RELAY RELEASING"; break;
        case UI_RESET_WAIT: detail = "CHECKING RESET"; break;
        case UI_CANCEL:
            status = "STATUS: STOP/CANCEL";
            if (system->state == STATE_OFF) {
                detail = power_off_verified ? "TEC OFF" : "WAIT VIN";
            }
            break;
        case UI_NONE: break;
    }
    update_line(LINE_STATUS, status, color);
    update_line(LINE_DETAIL, detail, color);
}
