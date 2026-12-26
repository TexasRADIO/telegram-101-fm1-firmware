/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: bb37_web.c calls the 10 kHz interrupt itself. */
#pragma once
#include "fm1_irq.h"
static inline void fm1_timer5_start(void (*isr)(void), uint32_t prio) { (void)isr; (void)prio; }
static inline void fm1_timer5_ack(void) {}
