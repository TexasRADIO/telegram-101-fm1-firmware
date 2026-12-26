/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: no watchdog and no resets. Update mode shows its card and waits, as the instrument does until it is
 * switched off and on. */
#pragma once
#include <stdint.h>
#include "fm1_cc.h"
__attribute__((import_module("env"), import_name("web_yield"))) void web_yield(void);
static struct { uint8_t p3_rst; uint32_t rst_src; uint8_t wdt_con; } fm1_boot = {1, 0, 0};
static inline void fm1_reset_reason(void) {}
static inline void fm1_wdt_arm(uint8_t t) { (void)t; }
static inline void fm1_wdt_feed(void) {}
static inline void fm1_wdt_stop(void) {}
static inline void fm1_mailbox_clear(void) {}
static inline void fm1_updata_parm_clear(void) {}
static void fm1_reboot(void) { __builtin_trap(); }
FM1_INLINE void fm1_enter_uboot(void) { for (;;) web_yield(); }
static void fm1_enter_update(const uint8_t *parm) { (void)parm; __builtin_trap(); }
