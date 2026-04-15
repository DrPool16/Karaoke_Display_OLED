#pragma once
#include <stdint.h>
#include <stdbool.h>

#define SH1106_ADDR     0x3C
#define OLED_WIDTH      128
#define OLED_HEIGHT     64
#define OLED_PAGES      8   // 64px / 8

// Buffer de framebuffer (128 * 8 páginas)
extern uint8_t oled_buf[OLED_PAGES][OLED_WIDTH];

void sh1106_init(void);
void sh1106_fill(uint8_t val);
void sh1106_flush(void);

// Dibuja un pixel. color=0 -> pixel OFF (negro sobre fondo blanco)
void sh1106_draw_pixel(int x, int y, uint8_t color);

// Dibuja un bitmap de w*h bits en posición (x,y)
// invert=true invierte el bitmap (para texto negro sobre blanco)
void sh1106_draw_bitmap(int x, int y, const uint8_t *bmp, int w, int h, bool invert);

// Limpia un rectángulo con color dado
void sh1106_fill_rect(int x, int y, int w, int h, uint8_t color);
