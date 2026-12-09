# SOLAR-HEX6 Open-Source Power Kernel (v3.1)

**1 KB Zero-Multiply 32×32 LUT + 6-Byte CRC-8 Retrofit Controller**  
An ultra-fast (`< 1 µs`), zero-malloc C99 power control kernel designed to retrofit onto standard **400V AC + Solar + LFP BESS + Chiller/Ice Bank** systems. Uses hardware `PWR_BRK#` TDP capping instead of hard power-cuts to eliminate brownouts and shrink UPS/battery sizing.

> **License:** MIT — 100% Free & Open-Source for Research & Engineering.

---

## Key Features
* **Zero-Multiply O(1) (`1 KB` RAM):** 32×32 (`1,024-slot`) physics-aware Lookup Table indexed via bit-shift `(s << 5) | v` — runs in 1 clock cycle on any low-cost MCU (STM32 / ESP32 / AVR).
* **6-Byte CRC-8 Control Pipe:** `[0x25, SOLAR(0..31), VBUS(0..31), FLAGS, MASK, CRC-8]` catches single and multi-bit same-column EMI flips (`100%`) with Zero-Fault hold-last-state protection.
* **Hardware `PWR_BRK#` (No Hard Crashes):** Throttles GPU TDP in microseconds without crashing the OS or losing VRAM state.
* **Symmetric 4-Phase Rotation:** Rotates load equally across 4 GPU zones to prevent distributed AI straggler bottlenecks.
* **Ch-6 Ice Bank Overflow:** Diverts surplus solar into an inverter chiller / ice bank for nighttime cooling, with automatic shutoff when full (`HEX6_FLAG_ICE_FULL`).

## Quick Start (C99 Header-Only)
```c
#include "solar_hex6_v3.h"

SolarHex6Ctx ctx;
uint8_t frame[6], active_mask;

void setup(void) {
    solar_hex6_init(&ctx); // Precompute 32x32 (1 KB) LUT
}

void loop_1ms(float solar_kw, float v_headroom, uint8_t flags) {
    solar_hex6_pack(&ctx, solar_kw, v_headroom, flags, frame);
    // Transmit frame[0..5] over RS485 / CAN / UART to Relay & PWR_BRK# board
    if (solar_hex6_unpack(&ctx, frame, &active_mask)) {
        // bit0: Ch-1 Lock, bit1..4: GPU PWR_BRK#, bit5: Ch-6 Chiller/Ice Bank
    }
}
```

## Recommended Retrofit Hardware (Standard 400V AC Systems)
1. **MCU:** STM32F4 / ESP32-S3 in a DIN-Rail enclosure
2. **Input:** RS485 Modbus / CAN reading live Solar Inverter power & LFP BESS SoC
3. **Output:** 4× Opto-Isolated GPIO wired to server rack `PWR_BRK#` pins + 1× Relay/Modbus controlling the Inverter Chiller (`Ch-6`)

## ⚠️ Disclaimer (Research & Educational Use Only)
* **AS-IS / Free Research Release:** All code, algorithms, and diagrams in this repository are provided strictly for **research and educational purposes**.
* **No Liability:** The authors and contributors accept **no liability whatsoever** for any hardware damage, electrical faults, fires, or business losses resulting from real-world deployment.
* **High-Voltage Safety:** 400V AC / 800V DC and high-power battery systems are lethal. Any physical installation must be engineered, inspected, and certified by a licensed electrical engineer.

---

# ภาษาไทย (Thai Overview)

**ตัวควบคุมพลังงาน `32×32 LUT (1 KB)` + ท่อ `6-Byte CRC-8`**  
ออกแบบมาเพื่อเสียบเสริม (Retrofit) บนระบบ **400V AC + Solar + แบตเตอรี่ LFP + ถังน้ำเย็น/น้ำแข็ง (Ice Bank)** มาตรฐานตามตลาด สั่งลดโหลด GPU ผ่านพินฮาร์ดแวร์ `PWR_BRK#` ภายใน `< 1 ms` เพื่อกันไฟดับและลดขนาด UPS/แบตเตอรี่ที่ต้องซื้อ

* **เล็กและไวจัด (`1 KB` RAM):** เข้าถึงตารางด้วย Bit-Shift `(s << 5) | v` ไม่ใช้ตัวคูณ รันได้บน STM32 / ESP32 ราคาหลักร้อย
* **กันคลื่นรบกวน 100% (`CRC-8`):** ดักจับบิตเพี้ยนจาก EMI ได้แม่นยำ และค้างสถานะล่าสุดอัตโนมัติเมื่อสัญญาณเสีย
* **ข้อจำกัดความรับผิดชอบ:** แจกฟรีเพื่อการศึกษาและการวิจัยเท่านั้น (AS-IS) ผู้พัฒนา **ไม่รับผิดชอบต่อความเสียหายใดๆ ทุกกรณี** หากนำไปต่อใช้งานจริงต้องอยู่ภายใต้การดูแลของวิศวกรไฟฟ้าที่มีใบอนุญาต

---
*Signed & Released Free to the World — **SOLAR-HEX6 Open Research** (2026) | MIT License*
