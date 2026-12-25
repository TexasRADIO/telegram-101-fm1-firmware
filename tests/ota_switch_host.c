/* SPDX-License-Identifier: GPL-3.0-only */
/* The staged OTA source against a host that serves one package, and 1 MiB of simulated flash.
 * Built and driven by tests/test_ota_switch.py. Prints: result, committed, erases, staged length. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define FELUCCA_ID "FM-1_101999"
enum { ELITE_OTA_REQUEST, ELITE_OTA_REPLY };
static void ota_trace(unsigned phase, uint32_t detail) { (void)phase; (void)detail; }
#include "ota.c"

static uint8_t flash[0x100000], package[0x100000], reply[OTA_FRAME_MAX * 2];
static uint32_t package_size, reply_size, clock_ms;
static int committed, erases, confirm = 1, bad_write = -1, writes;

static int ota_wire_send(const uint8_t *p, uint32_t n)
{
    uint8_t q[64], m[OTA_FRAME_MAX];
    uint32_t d = ota_unpack7(p + 1, n - 2, q, sizeof q), at, len, i, sum = 0;
    if (d < 14 || q[2] != 0x30) return 0;
    at = ota_rd32(q + 7);
    len = ota_rd16(q + 11);
    memset(m, 0, sizeof m);
    m[1] = 0x59; m[2] = 0x30;
    ota_wr16(m + 3, len + 8);
    ota_wr32(m + 7, at);
    ota_wr16(m + 11, len);
    if (at == 0xE0000000u) {
        if (!confirm) return 0;
        memcpy(m + 14, "success", 8);
    } else for (i = 0; i < len; i++)
        m[14 + i] = at + i < package_size ? package[at + i] : 0xff;
    for (i = 6; i < len + 14; i++) sum += m[i];
    m[len + 14] = (uint8_t)~sum;
    reply_size = ota_pack7(m, len + 15, reply);
    return 0;
}
static int ota_frame_get(const uint8_t **p, uint32_t *n) { *p = reply; *n = reply_size; return reply_size != 0; }
static void ota_frame_done(void) { reply_size = 0; }
static uint32_t ota_now_ms(void) { return clock_ms++; }
static void ota_idle(void) {}
static int in_area(uint32_t off, uint32_t n) { return off >= OTA_AREA && off + n <= OTA_AREA + OTA_AREA_LEN; }
static int ota_erase(uint32_t off)
{
    if (!in_area(off, 4096)) { puts("erase outside the staging area"); exit(2); }
    memset(flash + off, 0xff, 4096);
    erases++;
    return 0;
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!in_area(off, n)) { puts("write outside the staging area"); exit(2); }
    for (uint32_t i = 0; i < n; i++) flash[off + i] &= ((const uint8_t *)p)[i];
    if (writes++ == bad_write) flash[off] ^= 1;
    return 0;
}
static int ota_fread(uint32_t off, void *p, uint32_t n) { memcpy(p, flash + off, n); return 0; }
static void ota_show(uint32_t step, int32_t code) { (void)step; (void)code; }
static void ota_commit(const uint8_t *parm) { committed = ota_rd32(parm + 72) == OTA_AREA; }

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    package_size = (uint32_t)fread(package, 1, sizeof package, f);
    fclose(f);
    if (argc > 2) confirm = atoi(argv[2]);
    if (argc > 3) bad_write = atoi(argv[3]);
    memset(flash, 0xff, sizeof flash);
    int rc = ota_session();
    printf("%d %d %d %u\n", rc, committed, erases, ota_staged());
    if (argc > 4 && (f = fopen(argv[4], "wb"))) { fwrite(flash + OTA_AREA, 1, OTA_AREA_LEN, f); fclose(f); }
    return 0;
}
