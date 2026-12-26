/* SPDX-License-Identifier: GPL-3.0-only */
/* Telegram 101 (BB37) in the browser: the firmware's own main.c, compiled to WebAssembly.
 *
 * tools/build_browser.py stages the firmware's sources and puts the headers beside this file in place of the ones that
 * touch the chip: the clock, the interrupts, the I2S buffer, the flash chip, the screen's SPI bus, USB. Everything
 * above them is the instrument's: the engines, the mixer, the panel, the screens, the library. No firmware file is
 * changed for this.
 *
 * Time comes from the sound. The page asks for samples; for every millisecond it needs, web_ms() moves the 24 MHz
 * count on, calls the 10 kHz interrupt ten times and the audio interrupt whenever the codec would have finished 256
 * frames, and the page then lets the main loop make one pass (main_loop() stops at web_yield() at the top of each
 * pass; Binaryen's Asyncify keeps its place). */
#include "board/main.c"

#define WEB_EXPORT(name) __attribute__((export_name(#name)))

void isr_timer5(void) {}
void isr_alnk0(void) {}

/* ---- the panel ---- */
static void fm1_input_tick(void)
{
#ifndef BOARD_FM1
    static uint8_t tick;
    if (++tick < 16u) return;
    tick = 0;
    fm1_in.frames++; /* the SMK-37 scan's 625 frames a second, which the panel's timings count */
#endif
}

#ifdef BOARD_FM1
#define WEB_IN fm1_hw
#define WEB_BUTTONS 14u
#define WEB_KNOBS 7u
#define WEB_KEYS 27u
#else
#define WEB_IN fm1_in
#define WEB_BUTTONS 18u
#define WEB_KNOBS 8u
#define WEB_KEYS 37u
#endif

WEB_EXPORT(web_button) void web_button(uint32_t id, uint32_t down)
{
    if (id >= WEB_BUTTONS) return;
    uint32_t bit = 1u << id;
    if (down && !(WEB_IN.buttons & bit)) { WEB_IN.buttons |= bit; WEB_IN.pressed |= bit; }
    if (!down && (WEB_IN.buttons & bit)) { WEB_IN.buttons &= ~bit; WEB_IN.released |= bit; }
}

WEB_EXPORT(web_knob) void web_knob(uint32_t id, int32_t clicks)
{
    if (id < WEB_KNOBS) WEB_IN.enc_steps[id] = (int16_t)(WEB_IN.enc_steps[id] + clicks);
}

WEB_EXPORT(web_key) void web_key(uint32_t key, uint32_t velocity) /* 0 = up */
{
    if (key >= WEB_KEYS || velocity > 127u) return;
#ifdef BOARD_FM1
    uint32_t bit = 1u << key;
    if (velocity) { fm1_hw.notes |= bit; fm1_hw.notes_pressed |= bit; }
    else fm1_hw.notes &= ~bit;
#else
    if (!velocity == !((fm1_in.keys >> key) & 1u)) return;
    smk__key_event(key, velocity);
#endif
}

#ifdef BOARD_FM1
WEB_EXPORT(web_master) void web_master(uint32_t value) { web_master_pot = value > 1023u ? 1023 : (int32_t)value; }
#else
WEB_EXPORT(web_pad) void web_pad(uint32_t pad, uint32_t velocity) /* 0 = let go */
{
    if (pad >= SMK_NPAD || velocity > 127u || !velocity == !fm1_in.pad_st[pad]) return;
    fm1_in.pad_st[pad] = velocity ? 0x80u : 0u;
    fm1_in.pad_press[pad] = (uint8_t)velocity;
    smk__padq(pad, velocity);
}
WEB_EXPORT(web_fader) void web_fader(uint32_t fader, uint32_t value)
{
    if (fader < 4u) fm1_in.fader[fader] = (uint8_t)(value > 127u ? 127u : value);
}
WEB_EXPORT(web_wheel) void web_wheel(uint32_t wheel, uint32_t value) /* 0 bend (512 is the middle), 1 modulation */
{
    if (wheel < 2u) fm1_in.wheel[wheel] = (uint16_t)(value > 1023u ? 1023u : value);
}
WEB_EXPORT(web_pads) const uint32_t *web_pads(void) /* 16 colours, green << 16 | red << 8 | blue as lcd.c keeps them */
{
    return padled_rgb;
}
#endif

WEB_EXPORT(web_lights) uint32_t web_lights(void) /* a bit a button */
{
    uint32_t lit = 0;
#ifdef BOARD_FM1
    for (unsigned row = 1; row < 5u; row++)
        for (unsigned col = 0; col < FM1_NCOL; col++) {
            int id = FM1_KEYMAP[row][col];
            if (id >= 0 && id < 14 && (fm1_led[col] >> row & 1u)) lit |= 1u << id;
        }
#else
    for (unsigned id = 0; id < 18u; id++) if (fm1_led[id]) lit |= 1u << id;
#endif
    return lit;
}

/* ---- MIDI: the page's Web MIDI port stands in for the USB cable ---- */
WEB_EXPORT(web_midi_cable) void web_midi_cable(uint32_t in)
{
    if (!in == !usb.config) return;
    usb.config = in != 0;
    mo_r = mo_w;
}
WEB_EXPORT(web_midi_in) void web_midi_in(uint32_t status, uint32_t a, uint32_t b)
{
    if (!usb.config || status < 0x80u || status == 0xF0u || status == 0xF7u) return; /* notes and clock; no updates */
    uint32_t cin = status >= 0xF8u ? 0xFu : status == 0xF2u ? 3u : status >> 4;
    if (cin == 0xFu && status < 0xF8u) return;
    midi_in_event(cin | status << 8 | (a & 127u) << 16 | (b & 127u) << 24);
}
WEB_EXPORT(web_midi_out) uint32_t web_midi_out(void) /* the next USB-MIDI packet, 0 when there is none */
{
    so_r = so_w;
    return mo_r == mo_w ? 0u : midi_out_q[mo_r++ % MQ];
}

/* ---- the screen and the flash ---- */
WEB_EXPORT(web_screen_pixels) const uint16_t *web_screen_pixels(void) { return web_screen; }
WEB_EXPORT(web_screen_count) uint32_t web_screen_count(void) { return web_screen_draws; }
WEB_EXPORT(web_flash) uint8_t *web_flash(void) { return web_flash_at(0x4000u) - 0x4000u; }
WEB_EXPORT(web_flash_count) uint32_t web_flash_count(void) { return web_flash_writes; }
WEB_EXPORT(web_library_lo) uint32_t web_library_lo(void) { return ELITE_LIBRARY_LO; }
WEB_EXPORT(web_library_hi) uint32_t web_library_hi(void) { return ELITE_LIBRARY_HI; }

/* ---- the sound ---- */
enum { WEB_HALF_FRAMES = HALF_WORDS / 2, WEB_RING = 4096 };
static float web_ring[WEB_RING][2], web_out[2][1024];
static uint32_t web_ring_w, web_ring_r, web_next_half = HALF_TICKS;
static float web_loudest;

static void web_half(void)
{
    if (web_audio_on) {
        web_audio_pending = FM1_AUDIO_HALF;
        fm1_alnk0_irq();
    }
    const int32_t *from = dma + web_audio_half * HALF_WORDS;
    for (unsigned i = 0; i < WEB_HALF_FRAMES; i++, web_ring_w++)
        for (unsigned side = 0; side < 2u; side++) {
            float sample = web_audio_on ? (float)from[i * 2u + side] / 8388608.0f : 0.0f;
            float size = sample < 0 ? -sample : sample;
            if (size > web_loudest) web_loudest = size;
            web_ring[web_ring_w % WEB_RING][side] = sample;
        }
    web_audio_half ^= 1u;
}

WEB_EXPORT(web_ms) void web_ms(void)
{
    for (unsigned i = 0; i < 10u; i++) {
        uint32_t to = web_ticks + 2400u;
        while ((int32_t)(to - web_next_half) >= 0) {
            web_ticks = web_next_half;
            web_half();
            web_next_half += HALF_TICKS;
        }
        web_ticks = to;
        fm1_timer5_irq();
    }
}
WEB_EXPORT(web_ready) uint32_t web_ready(void) { return web_ring_w - web_ring_r; }
WEB_EXPORT(web_take) const float *web_take(uint32_t frames) /* left, then right at + 1024 */
{
    if (frames > 1024u) frames = 1024u;
    for (uint32_t i = 0; i < frames; i++) {
        unsigned have = web_ring_r != web_ring_w;
        for (unsigned side = 0; side < 2u; side++) web_out[side][i] = have ? web_ring[web_ring_r % WEB_RING][side] : 0.0f;
        web_ring_r += have;
    }
    return web_out[0];
}
WEB_EXPORT(web_peak) float web_peak(void) { float peak = web_loudest; web_loudest = 0; return peak; }
WEB_EXPORT(web_fault) uint32_t web_fault(void) { return audio_fault; }
WEB_EXPORT(web_now) uint32_t web_now(void) { return fm1_ms; }
WEB_EXPORT(web_build) uint32_t web_build(void) { return ELITE_BUILD; }
WEB_EXPORT(web_page) uint32_t web_page(void) { return recall_panel ? recall_panel->page : 0; }

/* ---- power ---- */
static uint8_t web_place[65536] __attribute__((aligned(8))); /* where Asyncify keeps main_loop()'s place */
WEB_EXPORT(web_place_at) uint8_t *web_place_at(void)
{
    ((uint32_t *)web_place)[0] = (uint32_t)(uintptr_t)(web_place + 8);
    ((uint32_t *)web_place)[1] = (uint32_t)(uintptr_t)(web_place + sizeof web_place);
    return web_place;
}
/* Before web_main: an erased chip. The page then puts back what it kept. */
WEB_EXPORT(web_flash_erase) void web_flash_erase(void) { memset(web_flash_at(0x4000u), 0xFF, 0x100000u - 0x4000u); }
WEB_EXPORT(web_main) void web_main(void)
{
    usb.detached = 1; /* no USB socket: the driver leaves the controller alone */
#ifndef BOARD_FM1
    fm1_in.wheel[0] = 512;
#endif
    bootguard_step(&guard, BG_P3_POWERON);
    main_loop();
}
