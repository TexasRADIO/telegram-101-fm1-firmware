/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: the I2S double buffer. bb37_web.c marks a half free every 256 frames of the codec's clock and calls
 * the audio interrupt; what the interrupt leaves in that half goes to the page. */
#pragma once
#include <stdint.h>
#include "fm1_time.h"
#include "fm1_irq.h"
#define FM1_AUDIO_HALF 0x80u
static uint8_t web_audio_on, web_audio_pending;
static uint32_t web_audio_half;
static inline void fm1_audio_init(int32_t *buf, uint32_t half_words, void (*isr)(void), uint32_t prio)
{ (void)buf; (void)half_words; (void)isr; (void)prio; web_audio_on = 1; }
static inline void fm1_audio_resume(int32_t *buf, uint32_t half_words) { (void)buf; (void)half_words; web_audio_on = 1; }
static inline uint8_t fm1_audio_pending(void) { return web_audio_pending; }
static inline void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static inline void fm1_audio_ack_half(void) { web_audio_pending = 0; }
static inline uint32_t fm1_audio_free_half(void) { return web_audio_half; }
static inline void fm1_audio_stop(void) { web_audio_on = 0; web_audio_pending = 0; }
