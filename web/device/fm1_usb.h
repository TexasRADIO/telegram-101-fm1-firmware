/* SPDX-License-Identifier: GPL-3.0-only */
/* Browser player: no USB controller. Web MIDI enters after it, at the driver's own packet parser (bb37_web.c). */
#pragma once
#include <stdint.h>
#include "fm1_cc.h"
static inline void fm1_usb_reset(void) {}
static inline void fm1_usb_attach(void *ep0) { (void)ep0; }
static inline void fm1_usb_off(void) {}
static inline uint32_t fm1_usb_sie_on(void) { return 0; }
static inline void fm1_usb_sie_wr_start(uint32_t r, uint32_t v) { (void)r; (void)v; }
static inline void fm1_usb_sie_rd_start(uint32_t r) { (void)r; }
static inline uint32_t fm1_usb_sie_done(void) { return 1; }
static inline uint32_t fm1_usb_sie_data(void) { return 0; }
static inline void fm1_usb_ep0_buf(void *p) { (void)p; }
static inline void fm1_usb_ep_txbuf(uint32_t ep, void *p) { (void)ep; (void)p; }
static inline void fm1_usb_ep_rxbuf(uint32_t ep, void *p) { (void)ep; (void)p; }
static inline void fm1_usb_ep0_send(void *p, uint32_t n) { (void)p; (void)n; }
static inline void fm1_usb_ep_send(uint32_t ep, void *p, uint32_t n) { (void)ep; (void)p; (void)n; }
static inline void fm1_usb_rx_sync(void) {}
static inline void fm1_usb_ep_enable(uint32_t eps) { (void)eps; }
static inline uint32_t fm1_usb_sof_take(void) { return 0; }
