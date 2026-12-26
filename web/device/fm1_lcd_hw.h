/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: the ST7789 at the other end of the SPI bus. The firmware's own driver (src/lcd.c) sends it the same
 * commands and pixels as on the instrument; the window and the pixels land in web_screen (RGB565, high byte first). A
 * transfer is over as soon as it starts. The SMK-37's pad lights are read from lcd.c's own table (padled_rgb). */
#pragma once
#include <stdint.h>
#include "fm1_cc.h"
static volatile uint32_t web_lcd_done = 0x8000u;
#define FM1_LCD_SPI_CON web_lcd_done
static uint32_t fm1_lcd_timeouts;
static uint16_t web_screen[240 * 240];
static uint32_t web_screen_draws;
static struct { uint8_t cmd; uint16_t x0, x1, y0, y1, x, y; } web_lcd;
static inline void fm1_lcd_hw_init(void) {}
static inline void fm1_lcd_baud(uint32_t b) { (void)b; }
static inline void fm1_lcd_wait(void) {}
static inline void fm1_lcd_deselect(void) {}
static void fm1_lcd_send_cmd(uint8_t c)
{
    web_lcd.cmd = c;
    if (c == 0x2Cu) { web_lcd.x = web_lcd.x0; web_lcd.y = web_lcd.y0; web_screen_draws++; }
}
static void fm1_lcd_send_data(const void *data, uint32_t n)
{
    const uint8_t *p = data;
    if ((web_lcd.cmd == 0x2Au || web_lcd.cmd == 0x2Bu) && n == 4u) {
        uint16_t a = (uint16_t)(p[0] << 8 | p[1]), b = (uint16_t)(p[2] << 8 | p[3]);
        if (web_lcd.cmd == 0x2Au) { web_lcd.x0 = a; web_lcd.x1 = b; } else { web_lcd.y0 = a; web_lcd.y1 = b; }
        return;
    }
    if (web_lcd.cmd != 0x2Cu) return;
    for (uint32_t i = 0; i + 1u < n; i += 2u) {
        if (web_lcd.x < 240u && web_lcd.y < 240u)
            web_screen[web_lcd.y * 240u + web_lcd.x] = (uint16_t)(p[i] | p[i + 1u] << 8);
        if (web_lcd.x++ == web_lcd.x1) {
            web_lcd.x = web_lcd.x0;
            web_lcd.y = web_lcd.y == web_lcd.y1 ? web_lcd.y0 : (uint16_t)(web_lcd.y + 1u);
        }
    }
}
static inline void fm1_padled_send(const void *p, uint32_t n) { (void)p; (void)n; }
static inline void fm1_padled_done(void) {}
