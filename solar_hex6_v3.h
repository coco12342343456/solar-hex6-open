/*
 * SOLAR-HEX6 v3.1 — 1 KB Zero-Multiply 32x32 LUT + 6-Byte CRC-8 Power Kernel
 * License: MIT (100% Free & Open-Source)
 * Target:  STM32 / ESP32 / AVR / Industrial MCU (Zero-Malloc, O(1), < 1 us)
 *
 * 6-Byte Control Frame:
 *   [0] WAKE_KEY  : 0x25
 *   [1] SOLAR_LVL : 0..31 (5-bit, e.g. 0..120 kW @ 3.75 kW/step)
 *   [2] VBUS_LVL  : 0..31 (5-bit, e.g. 0..100% BESS/Cap voltage headroom)
 *   [3] FLAGS     : bit0=ICE_FULL, bit1=UVLO_TIER3, bit2=OVP_CURTAIL
 *   [4] MASK      : bit0=Ch1(Lock), bit1..4=GPU PWR_BRK# Zones, bit5=Ch6(Ice/Chiller)
 *   [5] CRC8      : CRC-8 (poly 0x07) over bytes [0..4]
 */

#ifndef SOLAR_HEX6_V3_H
#define SOLAR_HEX6_V3_H

#include <stdint.h>
#include <stdbool.h>

#define HEX6_WAKE_KEY   0x25u
#define HEX6_LUT_SIZE   1024u

#define HEX6_FLAG_ICE_FULL    0x01u
#define HEX6_FLAG_UVLO_TIER3  0x02u
#define HEX6_FLAG_OVP_CURTAIL 0x04u

/* Symmetric 4-step rotation masks for Modes 1, 2, 3 (equal wear across 4 GPU zones) */
static const uint8_t HEX6_MODE_MASKS[6][4] = {
    { 0x01u, 0x01u, 0x01u, 0x01u }, /* Mode 0: Ch-1 ON, all 4 GPU zones on PWR_BRK# */
    { 0x03u, 0x05u, 0x09u, 0x11u }, /* Mode 1: 1 GPU zone Full TDP, 3 on PWR_BRK# */
    { 0x07u, 0x0Du, 0x19u, 0x13u }, /* Mode 2: 2 GPU zones Full TDP, 2 on PWR_BRK# */
    { 0x0Fu, 0x1Du, 0x1Bu, 0x17u }, /* Mode 3: 3 GPU zones Full TDP, 1 on PWR_BRK# */
    { 0x1Fu, 0x1Fu, 0x1Fu, 0x1Fu }, /* Mode 4: All 4 GPU zones Full TDP */
    { 0x3Fu, 0x3Fu, 0x3Fu, 0x3Fu }  /* Mode 5: Full TDP + Ch-6 Chiller/Ice Bank */
};

typedef struct {
    uint8_t lut[HEX6_LUT_SIZE];
    uint8_t last_s_lvl;
    uint8_t last_v_lvl;
    uint8_t last_valid_mask;
    uint8_t phase_tick;
} SolarHex6Ctx;

/* CRC-8 (poly 0x07) — catches single & multi-bit same-column EMI flips */
static inline uint8_t solar_hex6_crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0x00u;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8u; b++) {
            crc = (crc & 0x80u) ? (uint8_t)((crc << 1u) ^ 0x07u) : (uint8_t)(crc << 1u);
        }
    }
    return crc;
}

/* Precompute 32x32 (1 KB) Zero-Multiply Physics-Aware LUT: idx = (s << 5) | v */
static inline void solar_hex6_init(SolarHex6Ctx *ctx) {
    static const float mode_load[5] = { 43.0f, 56.0f, 69.0f, 82.0f, 95.0f };
    for (uint8_t s = 0; s < 32u; s++) {
        float s_min = (float)s * (120.0f / 32.0f);
        for (uint8_t v = 0; v < 32u; v++) {
            uint8_t mode = 0u;
            if (s >= 28u && v >= 24u) {
                mode = 5u; /* Surplus Solar + High Headroom -> Enable Ch-6 Ice Bank */
            } else {
                float headroom = (v > 4u) ? ((float)(v - 4u) * 1.2f) : 0.0f;
                float avail = (s_min + headroom) * 0.96f;
                for (int8_t m = 4; m >= 0; m--) {
                    if (mode_load[m] <= avail) { mode = (uint8_t)m; break; }
                }
                if (v < mode) mode = v; /* Smooth 1-tier ramp near UVLO floor */
            }
            ctx->lut[(uint16_t)(((uint16_t)s << 5u) | v)] = mode;
        }
    }
    ctx->last_s_lvl = 0u;
    ctx->last_v_lvl = 16u;
    ctx->last_valid_mask = 0x01u;
    ctx->phase_tick = 0u;
}

/* Symmetric Hysteresis Quantizer (eliminates boundary chattering) */
static inline uint8_t solar_hex6_quantize_hyst(float val, uint8_t prev, float step, uint8_t max_lvl, float db) {
    uint8_t lvl = prev;
    while (lvl < max_lvl && val >= ((float)(lvl + 1u) * step + db)) lvl++;
    while (lvl > 0u && val < ((float)lvl * step - db)) lvl--;
    return lvl;
}

/* Pack 6-byte control frame from live Solar (kW) & Buffer/Voltage headroom (0..400V delta) */
static inline void solar_hex6_pack(SolarHex6Ctx *ctx, float solar_kw, float v_delta, uint8_t flags, uint8_t out_frame[6]) {
    ctx->last_s_lvl = solar_hex6_quantize_hyst(solar_kw, ctx->last_s_lvl, 3.75f, 31u, 1.5f);
    ctx->last_v_lvl = solar_hex6_quantize_hyst(v_delta,  ctx->last_v_lvl, 12.5f, 31u, 5.0f);

    uint8_t mode = ctx->lut[(uint16_t)(((uint16_t)ctx->last_s_lvl << 5u) | ctx->last_v_lvl)];
    uint8_t mask = HEX6_MODE_MASKS[mode][ctx->phase_tick++ & 0x03u];
    if ((flags & HEX6_FLAG_ICE_FULL) && (mode == 5u)) {
        mask &= (uint8_t)~0x20u; /* Auto-disable Ch-6 when Ice Bank is full */
    }

    out_frame[0] = HEX6_WAKE_KEY;
    out_frame[1] = ctx->last_s_lvl;
    out_frame[2] = ctx->last_v_lvl;
    out_frame[3] = flags;
    out_frame[4] = mask;
    out_frame[5] = solar_hex6_crc8(out_frame, 5u);
}

/* Unpack & verify 6-byte frame (Zero-Fault: holds last_valid_mask on EMI corruption) */
static inline bool solar_hex6_unpack(SolarHex6Ctx *ctx, const uint8_t in_frame[6], uint8_t *out_mask) {
    if (in_frame[0] != HEX6_WAKE_KEY || solar_hex6_crc8(in_frame, 5u) != in_frame[5]) {
        *out_mask = ctx->last_valid_mask;
        return false;
    }
    ctx->last_valid_mask = in_frame[4];
    *out_mask = ctx->last_valid_mask;
    return true;
}

#endif /* SOLAR_HEX6_V3_H */
