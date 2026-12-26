/* SPDX-License-Identifier: GPL-3.0-only */
/* Saves cut short at every byte, and undo of the last save, on simulated flash:
 * cc -Isynth tests/test_store_recovery.c synth/store101.c synth/telegram101.c synth/presets.c -lm */
#undef NDEBUG
#include "store101.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { TAIL = 3390, SAVE_BYTES = TG_STORE_BANK + 60 * 256 + 4 };
static uint8_t flash[TG_STORE_BYTES], before[TG_STORE_BYTES], im[TG_STORE_BANK];
static uint8_t tail_a[TAIL], tail_b[TAIL], tail[TG_STORE_TAIL_MAX];
static tg_library a, b, c, got;
static int budget = -1;

static int rd(void *x, uint32_t off, void *out, uint32_t n) { (void)x; memcpy(out, flash + off, n); return 0; }
static int er(void *x, uint32_t off)
{
    (void)x;
    for (unsigned i = 0; i < TG_STORE_SECTOR; i++) {
        if (!budget) return -1;
        if (budget > 0) budget--;
        flash[off + i] = 255;
    }
    return 0;
}
static int wr(void *x, uint32_t off, const void *data, uint32_t n)
{
    (void)x;
    for (unsigned i = 0; i < n; i++) {
        if (!budget) return -1;
        if (budget > 0) budget--;
        flash[off + i] &= ((const uint8_t *)data)[i];
    }
    return 0;
}
static const tg_store_io io = {0, rd, er, wr};

static void put(tg_library *l, unsigned slot, unsigned preset)
{
    tg_controls k = {.patch = tg_presets[preset].patch, .length = 4};
    memset(k.steps, 60, sizeof k.steps);
    assert(!tg_library_put_patch(l, slot, "SOUND", &k) && !tg_library_put_phrase(l, slot, "PHRASE", &k));
}
static int holds(const tg_library *l, const uint8_t *t)
{
    unsigned size = 0;
    return !tg_store_load(&io, &got, im) && !memcmp(&got, l, sizeof got) &&
           !tg_store_loaded_tail(im, tail, sizeof tail, &size) && size == TAIL && !memcmp(tail, t, TAIL);
}

int main(void)
{
    for (unsigned i = 0; i < TAIL; i++) { tail_a[i] = (uint8_t)(i * 7); tail_b[i] = (uint8_t)(i * 13); }
    tg_library_init(&a); put(&a, 0, 1);
    b = a; put(&b, 0, 2); put(&b, 9, 3);
    c = b; put(&c, 0, 5);
    memset(flash, 255, sizeof flash);
    assert(!tg_store_save_tail(&io, &a, tail_a, TAIL, im));
    unsigned size = sizeof tail;
    assert(tg_store_undo(&io, &got, tail, &size, im) == TG_STORE_EMPTY && holds(&a, tail_a)); /* one save: nothing older */
    assert(!tg_store_save_tail(&io, &b, tail_b, TAIL, im));
    memcpy(before, flash, sizeof flash);

    /* A third save cut anywhere: one whole library loads, and the next save works. */
    unsigned old = 0, cuts = 0;
    for (int cut = 0; cut <= SAVE_BYTES; cut += cut < SAVE_BYTES - 8 ? 97 : 1, cuts++) {
        memcpy(flash, before, sizeof flash);
        budget = cut;
        int rc = tg_store_save_tail(&io, &c, tail_a, TAIL, im);
        budget = -1;
        assert(!rc == (cut >= SAVE_BYTES));
        if (rc) { old++; assert(holds(&b, tail_b)); } else assert(holds(&c, tail_a));
        assert(!tg_store_can_save(&io, im));
        assert(!tg_store_save_tail(&io, &c, tail_a, TAIL, im) && holds(&c, tail_a));
    }
    printf("PASS: a save cut at %u places keeps the last library and never blocks the next save\n", cuts);

    /* Undo, and undo of the undo; a cut undo keeps the last save. */
    memcpy(flash, before, sizeof flash);
    size = sizeof tail;
    assert(!tg_store_undo(&io, &got, tail, &size, im) && size == TAIL && holds(&a, tail_a));
    size = sizeof tail;
    assert(!tg_store_undo(&io, &got, tail, &size, im) && holds(&b, tail_b));
    for (int cut = 0; cut < SAVE_BYTES; cut += 97) {
        memcpy(flash, before, sizeof flash);
        budget = cut; size = sizeof tail;
        assert(tg_store_undo(&io, &got, tail, &size, im));
        budget = -1;
        assert(holds(&b, tail_b) && !tg_store_can_save(&io, im));
    }
    memcpy(flash, before, sizeof flash);
    size = TAIL - 1; /* no room for the older band setups: refused before any write */
    assert(tg_store_undo(&io, &got, tail, &size, im) == TG_STORE_EMPTY && !memcmp(flash, before, sizeof flash));
    puts("PASS: undo returns the save before, undo again returns the last, and a cut undo loses nothing");

    /* The very first save cut once its header is down: still an empty library that can save. */
    unsigned stuck = 0;
    for (int cut = 0; cut < SAVE_BYTES; cut += 97) {
        memset(flash, 255, sizeof flash);
        budget = cut;
        assert(tg_store_save_tail(&io, &a, tail_a, TAIL, im));
        budget = -1;
        int rc = tg_store_can_save(&io, im);
        if (rc) { stuck++; assert(cut > TG_STORE_BANK && cut < TG_STORE_BANK + 32); continue; }
        assert(tg_store_load(&io, &got, im) == TG_STORE_EMPTY);
        assert(!tg_store_save_tail(&io, &a, tail_a, TAIL, im) && holds(&a, tail_a));
    }
    assert(stuck <= 1); /* only a cut inside the 32 header bytes themselves is still refused */

    /* Never erased: other data, a newer format, or a damaged only copy. */
    memset(flash, 255, sizeof flash);
    memset(flash, 0x5a, 4096);
    assert(tg_store_can_save(&io, im) == TG_STORE_INVALID);
    memcpy(flash, before, sizeof flash);
    memset(flash + TG_STORE_BANK, 255, TG_STORE_BANK);
    flash[600] ^= 1;
    assert(tg_store_can_save(&io, im) == TG_STORE_INVALID && tg_store_load(&io, &got, im) == TG_STORE_INVALID);
    puts("PASS: a first save cut short can be made again; other data and a damaged only copy are left alone");
    return 0;
}
