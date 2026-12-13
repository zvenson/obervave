/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 PolarPatch (Arctic Scream 2.1.9's radio_arctic.c, GPL-3.0-only); OberVave's changes */
/* (4.0) The radio on OberVave (the FM-1, not the SMK-37): Bluetooth MIDI and Wi-Fi (Ableton Link, MIDI over Wi-Fi,
 * the FM-1 as an access point) on Henri David's own stacks (Optimist), as Charles Vestal's fm1-base carries them and
 * Arctic Scream 2.1.9 (PolarPatch) wired them to this platform (Dinghy's, from SLOOP / Felucca): firmware/radio/ holds
 * their files unchanged (radio/README.md says from where); this file is Arctic Scream's radio_arctic.c, adapted.
 * Nothing of JieLi's is linked; no task, no shim: the stacks run in the radio's interrupts and the main loop
 * (radio_poll, from platform_poll).
 *   OFF until asked (radio_on): an FM-1 that never turns it on runs as before, the radio asleep
 *   the render is held (silence) for the first second of the radio's start: its calibration draws a lot of current
 *   and what is read from the flash meanwhile may come back wrong (fm1-base radio.c radio_quiet)
 *   what the radio keeps (its address; the networks: SSID and the WPA2 key, never the password; the access point's
 *   name and key) sits in the settings sector after the settings: RS_BLE_AT, RS_WIFI_AT (sector_save keeps them) */

#define FM1B_BLE 1
#define FM1B_BLE_OWN 1
#define FM1B_BLE_CENTRAL 0
#define FM1B_WIFI 1
#define FM1B_WIFI_OWN 1
#define FM1B_LINK 1
#define FM1B_WIFI_AP 1
#define FM1_RF_WIFI_IQ 1
#define BLE_DEVICE_NAME "OberVave"               /* "OberVave XXXX": this FM-1's own four digits */
enum { OBJ_BLE = 1, OBJ_WIFI = 2 };
#define clamp plat_clamp                         /* (plat.h's own) */
#include "plat.h"
#undef clamp

/* ---- plat.h: what the stacks ask of the platform */
uint32_t plat_ticks24(void) { return fm1_ticks(); }
uint32_t plat_ms(void) { return fm1_ms; }
uint32_t plat_lock(void) { return irq_save(); }   /* (it nests: hal/fm1_flash.h) */
void plat_unlock(uint32_t f) { irq_restore(f); }
static uint8_t flash_uid[16];
static uint8_t flash_uid_ok;
const uint8_t *plat_chip_uid(void)
{
    if (!flash_ok) return 0;
    if (!flash_uid_ok) {
        uint32_t f = plat_lock();
        flash_uid_ok = FL_FAR(fl_uid_ram)(flash_uid) == 0;
        plat_unlock(f);
    }
    return flash_uid_ok ? flash_uid : 0;
}
int plat_dev_id(void) { return plat_uid_hash16(plat_chip_uid()); }
static uint32_t nw_ble_in_n, nw_ble_in_t;     /* (Bluetooth MIDI in: counted, its last time; obv_net.h) */
uint32_t plat_midi_count(int port, int out) { return port == PORT_BLE && !out ? nw_ble_in_n : 0u; }
uint32_t plat_midi_ago(int port, int out) { return port == PORT_BLE && !out && nw_ble_in_n ? fm1_ms - nw_ble_in_t : 0xFFFFFFFFu; }

/* ---- the radio's records in the settings sector: [magic][length][crc32] then the bytes, each at its own place
 * (the settings themselves stay below RS_BLE_AT: obervave.c checks it) */
static int rs_record_save(uint32_t at, const void *src, uint32_t len);
static int plat_store_at(uint32_t obj) { return obj == OBJ_BLE ? (int)RS_BLE_AT : obj == OBJ_WIFI ? (int)RS_WIFI_AT : -1; }
int plat_store_load(uint32_t obj, void *dst, uint32_t max)
{
    uint32_t h[3];
    int at = plat_store_at(obj);
    if (!flash_ok || at < 0 || st_read(SETTINGS_AT + (uint32_t)at, h, sizeof h) || h[0] != RS_MAGIC || h[1] > max ||
        h[1] > 0x200u - sizeof h)
        return -1;
    if (st_read(SETTINGS_AT + (uint32_t)at + sizeof h, dst, h[1]) || crc32(dst, h[1]) != h[2])
        return -1;
    return (int)h[1];
}
int plat_store_save(uint32_t obj, const void *src, uint32_t len)
{
    int at = plat_store_at(obj);
    if (!flash_ok || at < 0 || len > 0x200u - 12u) return -9;
    return rs_record_save((uint32_t)at, src, len);
}

uint32_t nw_rx_prot, nw_rx_plain;              /* (wifi_own.c wl_rx: keyed, data frames with / without the Protected bit) */
/* ---- the stacks */
static void plat_yield_radio(void);
void plat_yield(void) { plat_yield_radio(); }
#include "radio.c"
#include "wifi_own.c"

/* ---- OberVave's side */
static uint8_t radio_wanted;                    /* the app asked for it (radio_on) */
static void radio_poll(void)                    /* platform_poll, every pass */
{
    if (!radio_wanted) return;
    ble_poll();
    wifi_poll();
}
static void plat_yield_radio(void) { fm1_wdt_feed(); }   /* (a wait inside the stacks: the watchdog; the main loop polls) */
/* MIDI out over the radio: everything USB-MIDI sends (midi_out_event: the main loop and the render), channel
 * messages and the realtime ones, to Bluetooth MIDI (a phone or a computer connected) and, once a session is up, to
 * MIDI over Wi-Fi (obv_net.h nm_*). The lock keeps the two senders apart; the main loop drains both */
#define NO_RING 64u
static uint32_t no_buf[NO_RING];
static volatile uint32_t no_w, no_r;
static volatile uint8_t nm_live;                /* (obv_net.h: a Wi-Fi MIDI session is up) */
static volatile uint8_t nw_ble_out;             /* (obv_net.h: BLUETOOTH on) */
static void nw_out_tap(uint32_t pkt)
{
    uint32_t f;
    if (!radio_wanted || (pkt & 15u) < 8u) return;   /* (SysEx and the rest stay on USB) */
    f = irq_save();
    if (nw_ble_out) ble_midi_tap(pkt, TO_BLE_HOST);
    if (nm_live && no_w - no_r < NO_RING) {
        no_buf[no_w % NO_RING] = pkt;
        RING_PUBLISH();
        no_w++;
    }
    irq_restore(f);
}
static void radio_on(void)                      /* main loop: the radio started, once (Bluetooth MIDI; Wi-Fi as its mode says) */
{
    if (radio_wanted) return;
    radio_wanted = 1;
    radio_boot_note();
    ble_start();
}
