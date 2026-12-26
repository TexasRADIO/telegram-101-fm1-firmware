/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: the MASTER pot is the page's, the battery is full. */
#pragma once
#include <stdint.h>
enum { FM1_ADC_ROW_PA7 = 0, FM1_ADC_ROW_PA8 = 1, FM1_ADC_BATT = 3, FM1_ADC_MASTER = 4 };
#define FM1_ADC_CON(div, delay) 0u
#define FM1_ADC_CON_SDK 0u
#define FM1_ADC_CON_SCAN 0u
static int32_t web_master_pot = 640;
static inline void fm1_adc_init(void) {}
static inline void fm1_adc_start(uint32_t ch, uint32_t con) { (void)ch; (void)con; }
static inline int fm1_adc_done(void) { return 0; }
static inline uint32_t fm1_adc_take(void) { return 0; }
static inline void fm1_adc_abort(void) {}
static inline int32_t fm1_adc_read(uint32_t ch) { return ch == FM1_ADC_MASTER ? web_master_pot : 620; }
