#include "sh1106.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

#define I2C_NUM     I2C_NUM_0
#define I2C_TIMEOUT pdMS_TO_TICKS(100)

uint8_t oled_buf[OLED_PAGES][OLED_WIDTH];

static void sh1106_cmd(uint8_t cmd) {
    uint8_t buf[2] = {0x00, cmd};
    i2c_master_write_to_device(I2C_NUM, SH1106_ADDR, buf, 2, I2C_TIMEOUT);
}

static void sh1106_data_page(uint8_t page, const uint8_t *data) {
    // SH1106 tiene un offset de 2 columnas vs SSD1306
    sh1106_cmd(0xB0 | page);          // Page address
    sh1106_cmd(0x02);                  // Lower col addr (offset 2)
    sh1106_cmd(0x10);                  // Upper col addr

    uint8_t buf[OLED_WIDTH + 1];
    buf[0] = 0x40;                     // Data mode
    memcpy(buf + 1, data, OLED_WIDTH);
    i2c_master_write_to_device(I2C_NUM, SH1106_ADDR, buf, OLED_WIDTH + 1, I2C_TIMEOUT);
}

void sh1106_init(void) {
    vTaskDelay(pdMS_TO_TICKS(100));

    static const uint8_t init_seq[] = {
        0xAE,        // Display OFF
        0xD5, 0x80,  // Clock divide / oscillator
        0xA8, 0x3F,  // Multiplex ratio 63
        0xD3, 0x00,  // Display offset 0
        0x40,        // Start line 0
        0xAD, 0x8B,  // Internal DC-DC on
        0xA1,        // Segment remap (flip H)
        0xC8,        // COM scan direction remapped
        0xDA, 0x12,  // COM pins hardware config
        0x81, 0xCF,  // Contrast
        0xD9, 0xF1,  // Pre-charge period
        0xDB, 0x40,  // VCOMH deselect level
        0xA4,        // Entire display ON (normal)
        0xA6,        // Normal display (no invert at hw level)
        0xAF,        // Display ON
    };

    for (int i = 0; i < (int)sizeof(init_seq); i++) {
        sh1106_cmd(init_seq[i]);
    }

    sh1106_fill(0xFF);  // Fondo blanco por defecto
    sh1106_flush();
}

void sh1106_fill(uint8_t val) {
    memset(oled_buf, val, sizeof(oled_buf));
}

void sh1106_flush(void) {
    for (int p = 0; p < OLED_PAGES; p++) {
        sh1106_data_page(p, oled_buf[p]);
    }
}

void sh1106_draw_pixel(int x, int y, uint8_t color) {
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) return;
    int page = y / 8;
    int bit  = y % 8;
    if (color) {
        oled_buf[page][x] |=  (1 << bit);
    } else {
        oled_buf[page][x] &= ~(1 << bit);
    }
}

void sh1106_draw_bitmap(int x, int y, const uint8_t *bmp, int w, int h, bool invert) {
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            int byte_idx = (row * ((w + 7) / 8)) + (col / 8);
            int bit_idx  = 7 - (col % 8);
            uint8_t pixel = (bmp[byte_idx] >> bit_idx) & 1;
            if (invert) pixel = !pixel;
            sh1106_draw_pixel(x + col, y + row, pixel);
        }
    }
}

void sh1106_fill_rect(int x, int y, int w, int h, uint8_t color) {
    for (int row = y; row < y + h; row++) {
        for (int col = x; col < x + w; col++) {
            sh1106_draw_pixel(col, row, color);
        }
    }
}
