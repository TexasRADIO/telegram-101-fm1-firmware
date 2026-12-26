/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: the 1 MiB flash chip as memory, at the address the instrument reads it from (fm1_xip.h), with the
 * driver's own write guard (fm1_flash_map.h) and a flash chip's rules: an erase sets a 4 KB sector to FF, a write only
 * clears bits. The page keeps the library's sectors between visits. */
#pragma once
#include <stdint.h>
#include <string.h>
#include "fm1_xip.h"
#define FL_XIP(off) FM1_XIP(off)
#include "fm1_flash_map.h"
#define FL_FAR(fn) (fn)
static uint32_t web_flash_writes;
static uint8_t *web_flash_at(uint32_t off) { return (uint8_t *)(uintptr_t)FL_XIP(off); }
static uint32_t fl_jedec_ram(void) { return 0x856014u; }
static int fl_uid_ram(uint8_t *dst) { (void)dst; return -2; }
static uint32_t fl_status_ram(void) { return 0; }
static void fl_plain_window_init(void) {}
static inline uint32_t irq_save(void) { return 0; }
static inline void irq_restore(uint32_t f) { (void)f; }
static int fl_read_ram(uint32_t off, uint8_t *dst, uint32_t n)
{
    if (off < 0x4000u || off >= 0x100000u || n > 0x100000u - off) { memset(dst, 0xFF, n); return 0; }
    memcpy(dst, web_flash_at(off), n);
    return 0;
}
static int fl_erase4k(uint32_t off, uint32_t *took_us)
{
    if (!FL_GUARD(off, 0x1000u) || (off & 0xFFFu)) return -1;
    memset(web_flash_at(off), 0xFF, 0x1000u);
    *took_us = 45000u;
    web_flash_writes++;
    return 0;
}
static int fl_write(uint32_t off, const uint8_t *src, uint32_t n)
{
    if (!FL_GUARD(off, n)) return -1;
    uint8_t *to = web_flash_at(off);
    for (uint32_t i = 0; i < n; i++) to[i] &= src[i];
    web_flash_writes++;
    return 0;
}
static int fl_verify_xip(uint32_t off, const uint8_t *ref, uint32_t n)
{
    const uint8_t *p = web_flash_at(off);
    for (uint32_t i = 0; i < n; i++) if (p[i] != ref[i]) return -(int)(i + 1);
    return 0;
}
