/* SPDX-License-Identifier: GPL-3.0-only */
/* Host check of the newer FM-1 parts, on the firmware's own sources:
 *   - saving (flash_chip_ok) and the USB update (ota_attempt) accept both FM-1 flash chips and no other;
 *   - the FM-1 screen table is well formed and sends the panel's whole setup before the inversion.
 *
 * cc -std=c11 -Wall -Wextra -Wno-unused-function -DBOARD_FM1=1 -I. -Iboard/vendor/firmware/hal \
 *    tests/test_fm1_hardware.c -o /tmp/test_fm1_hardware && /tmp/test_fm1_hardware */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fm1_flash_map.h"

/* What board/ota_lifecycle.inc needs from board/main.c. */
struct panel { int unused; };
enum { ELITE_USB_OTA_ACTIVE = 1 };
static struct { uint8_t ota_req; } usb;
static uint8_t updating;
static uint32_t elite_ota_flags, chip;
static unsigned sessions, refusals;
static void audio_stop(void) {}
static void refresh_pads(const struct panel *panel) { (void)panel; }
static void midi_drain(void) {}
static int ota_session(void) { sessions++; return 0; }
static void ota_show(int part, int state) { (void)part; assert(state == -1); refusals++; }
static int flash_chip_ok(void) { return FL_JEDEC_OK(chip); }   /* the test library_audio.inc makes of the ID it reads */
#include "board/ota_lifecycle.inc"

/* The rest of lcd.c drives the hardware, so only its FM-1 table is read here, from the source text. */
static unsigned table(uint8_t *out, unsigned size)
{
    FILE *f = fopen("board/vendor/firmware/src/lcd.c", "r");
    assert(f);
    static char text[65536];
    size_t n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[n] = 0;
    char *p = strstr(text, "static const uint8_t LCD_SEQ[] = {");
    assert(p && (p = strstr(p + 1, "static const uint8_t LCD_SEQ[] = {"))); /* the second is the FM-1's */
    p = strchr(p, '{') + 1;
    unsigned count = 0;
    while (*p != '}') {
        if (!strncmp(p, "/*", 2)) { p = strstr(p, "*/") + 2; continue; }
        if (*p >= '0' && *p <= '9') {
            unsigned value; int used;
            assert(sscanf(p, "%i%n", (int *)&value, &used) == 1 && value < 256 && count < size);
            out[count++] = (uint8_t)value;
            p += used;
            continue;
        }
        p++;
    }
    return count;
}

int main(void)
{
    static const struct { uint32_t id; unsigned ok; } chips[] = {
        {0x856014, 1},                      /* Puya P25Q80: the first FM-1s */
        {0xB36014, 1},                      /* UC25HQ80: newer FM-1s */
        {0xEB6014, 0},                      /* the SMK-37's, not an FM-1's */
        {0, 0}, {0xFFFFFF, 0}, {0xB36015, 0}, {0x856015, 0}, {0xB36013, 0},
    };
    for (unsigned i = 0; i < sizeof chips / sizeof chips[0]; i++) {
        struct panel panel = {0};
        chip = chips[i].id;
        sessions = refusals = 0;
        usb.ota_req = 1;
        ota_attempt(&panel);
        assert(sessions == chips[i].ok && refusals == !chips[i].ok);
        assert(!usb.ota_req && !updating && !elite_ota_flags);
    }

    uint8_t seq[256];
    unsigned n = table(seq, sizeof seq), r = 0, gamma = 0, power = 0, inverted = 0, longest = 0;
    while (r < n) {
        assert(r + 1 < n && r + 2u + seq[r + 1] <= n);
        if (seq[r + 1] > longest) longest = seq[r + 1];
        if (seq[r] == 0xE0 || seq[r] == 0xE1) { assert(seq[r + 1] == 14 && !inverted); gamma++; }
        if (seq[r] == 0xD0) { assert(seq[r + 1] == 2 && !inverted); power++; }
        if (seq[r] == 0x21) inverted++;
        r += 2u + seq[r + 1];
    }
    assert(r == n && gamma == 2 && power == 1 && inverted == 1 && longest <= 14);
    puts("test_fm1_hardware: PASS (both FM-1 flash chips; screen setup table)");
    return 0;
}
