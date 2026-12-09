# SOLAR-HEX6 Open-Source Power Kernel (v3.1)

**1 KB Zero-Multiply 32×32 LUT + 6-Byte CRC-8 Retrofit Controller**  
สำหรับต่อเสริม (Retrofit) บนระบบ **400V AC + Solar + LFP BESS + Chiller/Ice Bank** เพื่อคุมโหลด GPU/เครื่องจักรด้วยสัญญาณฮาร์ดแวร์ `PWR_BRK#` ภายใน `< 1 ms`

> **License:** MIT — แจกฟรี 100% เอาไปใช้ ดัดแปลง หรือผลิตบอร์ดได้เลยครับ

---

## จุดเด่น (Why SOLAR-HEX6?)
* **Zero-Multiply O(1) (`1 KB` RAM):** ตาราง 32×32 (`1,024 ช่อง`) เข้าถึงด้วย Bit-Shift `(s << 5) | v` จบใน 1 Clock Cycle รันได้บน STM32 / ESP32 / AVR ราคาหลักร้อย
* **6-Byte CRC-8 Pipe:** `[0x25, SOLAR(0..31), VBUS(0..31), FLAGS, MASK, CRC-8]` ดักจับ EMI 2 บิตพร้อมกันได้ 100% (Zero-Fault Hold-Last-State)
* **Hardware `PWR_BRK#` (ไม่ตัดไฟดิบ):** ลด TDP ของ GPU แทนการตัดไฟ ทำให้ OS ไม่ดับ และลดขนาด UPS/BESS ที่ต้องซื้อได้จริง
* **Symmetric 4-Phase Rotation:** หมุนเวียนโหลดทั้ง 4 โซนเท่ากัน ลดปัญหา Straggler Bottleneck
* **Ch-6 Ice Bank Overflow:** ส่งแดดส่วนเกินไปเปิด Inverter Chiller ทำน้ำแข็งเก็บความเย็นไว้ใช้ตอนกลางคืน (และปิดอัตโนมัติเมื่อถังเต็ม)

---

## การใช้งาน (C99 Header-Only)
```c
#include "solar_hex6_v3.h"

SolarHex6Ctx ctx;
uint8_t frame[6], active_mask;

void setup(void) {
    solar_hex6_init(&ctx); // สร้างตาราง 32x32 (1 KB)
}

void loop_1ms(float solar_kw, float v_headroom, uint8_t flags) {
    solar_hex6_pack(&ctx, solar_kw, v_headroom, flags, frame);
    // ส่ง frame[0..5] ผ่าน RS485 / CAN / UART ไปยังบอร์ด Relay & PWR_BRK#
    if (solar_hex6_unpack(&ctx, frame, &active_mask)) {
        // bit0: Ch-1 Lock, bit1..4: GPU PWR_BRK#, bit5: Ch-6 Chiller/Ice Bank
    }
}
```

## ฮาร์ดแวร์แนะนำสำหรับต่อใช้งานจริง (Retrofit บน 400V AC มาตรฐาน)
1. **MCU:** STM32F4 / ESP32-S3 (DIN-Rail Enclosure)
2. **Input:** RS485 Modbus / CAN อ่านค่ากำลัง Solar Inverter + SoC ของแบตเตอรี่ LFP
3. **Output:** 4× Opto-Isolated GPIO ต่อเข้าพิน `PWR_BRK#` ของแร็คเซิร์ฟเวอร์ + 1× Relay/Modbus สั่งงาน Inverter Chiller (`Ch-6`)

---

## ⚠️ ข้อจำกัดความรับผิดชอบ (Disclaimer — Research & Educational Use Only)
* **แจกฟรีเพื่อการศึกษาและการวิจัยเท่านั้น (AS-IS):** ซอฟต์แวร์ อัลกอริทึม และแผนผังทั้งหมดในโปรเจกต์นี้เผยแพร่เพื่อเป็น **ข้อมูลวิจัยและแนวทางวิศวกรรม** เท่านั้น
* **ไม่รับผิดชอบทุกกรณี (NO LIABILITY):** ผู้พัฒนาและผู้มีส่วนร่วม **ไม่รับผิดชอบต่อความเสียหายใดๆ ทั้งสิ้น** ที่อาจเกิดขึ้นจากการนำไปใช้งานจริง ไม่ว่าจะเป็นความเสียหายต่ออุปกรณ์ ฮาร์ดแวร์ ไฟฟ้าลัดวงจร อัคคีภัย หรือความสูญเสียทางธุรกิจ
* **คำเตือนความปลอดภัย:** ระบบไฟฟ้าแรงดันสูง (400V AC / 800V DC) และแบตเตอรี่กำลังสูงมีความอันตรายถึงชีวิต หากนำไปประยุกต์ใช้จริงต้องผ่านการออกแบบ ตรวจสอบ และรับรองโดยวิศวกรไฟฟ้าที่มีใบอนุญาตเท่านั้น

---
*Signed & Released Free to the World — **SOLAR-HEX6 Open Research** (2026) | MIT License*
