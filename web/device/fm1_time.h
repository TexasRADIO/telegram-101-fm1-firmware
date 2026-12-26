/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: TIMER4 is the player's own count, moved on by the audio the page asks for (bb37_web.c). */
#pragma once
#include <stdint.h>
#define FM1_TICKS_PER_US 24u
static uint32_t web_ticks;
static inline void fm1_time_init(void) {}
static inline uint32_t fm1_ticks(void) { return web_ticks; }
static inline uint32_t fm1_micros(void) { return web_ticks / FM1_TICKS_PER_US; }
static inline void fm1_delay_us(uint32_t us) { (void)us; }
static inline void fm1_delay_ms(uint32_t ms) { (void)ms; }
