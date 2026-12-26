/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: no memory guards (the browser has its own). */
#pragma once
#include <stdint.h>
enum { FM1_GUARD_STACK = 1, FM1_GUARD_WRITE = 2, FM1_GUARD_BUS = 4, FM1_GUARD_PC = 8 };
static inline void fm1_guard_enable(uint32_t which) { (void)which; }
static inline void fm1_guard_lock_top(void) {}
static inline void fm1_guard_unlock_top(void) {}
