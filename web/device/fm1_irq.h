/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: the interrupts run between two passes of the main loop, never inside one, so there is nothing to
 * hold off. A fault has nowhere to go: it stops the module and the page says so. */
#pragma once
#include <stdint.h>
enum { FM1_IRQ_EXCEPTION = 1, FM1_IRQ_ALNK0 = 11, FM1_IRQ_SPI1 = 16, FM1_IRQ_UART1 = 20,
       FM1_IRQ_SARADC = 24, FM1_IRQ_SPI2 = 37, FM1_IRQ_TIMER5 = 63, FM1_IRQ_SOFT0 = 120 };
static inline uint32_t fm1_icfg(void) { return 0; }
static inline void fm1_icfg_set(uint32_t v) { (void)v; }
static inline void fm1_irq_off(void) {}
static inline void fm1_irq_on(void) {}
static inline void fm1_irq_init(void) {}
static inline void fm1_irq_attach(uint32_t n, void (*h)(void), uint32_t prio) { (void)n; (void)h; (void)prio; }
static inline void fm1_irq_mask(uint32_t n) { (void)n; }
static inline void fm1_irq_enable_all(void) {}
#define FM1_CRASH_MAGIC 0x43525348u
typedef struct { uint32_t magic, count, vec, pc, rets, emu, dbg, sp, psr, icfg, uptime_ms, etm[4], early; } fm1_crash_t;
static fm1_crash_t fm1_crash;
static void fm1_fault(const fm1_crash_t *c);
