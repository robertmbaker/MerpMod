# AZ1G701V: A8 extended read, B7 write, Dynamic Push v2

**Status: not bench tested. The acceptance gate passes. This ROM is a manual, so the MerpMod rev limiter is
used.** Evidence: the calibration byte 0xC2AA2 is 0x55 and 0x21D12-0x21D28 sets the manual flag FFFF677C from
it; SSM parameter 0x61 bit 6 (AT vehicle) reads that flag. On an automatic the byte is 0xAA.

Stock SHA-256 `046021ce9fada0a837b27ff6c1d83ed22b1e9a3a459d4525ce851b98fcb40956`. References: AZ1G202G ("G") and
AZ1J500G ("J"). "xmap" is `tools/xmap.py` from G and J; "logger" is the RomRaider logger definition for ECU
6E12786007.

## Unresolved

- **Smaller live-tuning window.** Stock RAM is used up to FFFFADAC here, so the B7 window is FFAF44-FFBF00
  (4028 bytes; J has 5548).
- **AVCS is off.** The exhaust tables were not found from G or J and are left out of the header.
- CAN traffic, timing load and RAM ownership need a bench.

## Errors in the legacy header

- **RAM hole FFFFA788-FFFFAA4A was wrong.** It lay on the stock SSM scratch FFFFA77C-FFFFA8D0 and other live
  buffers. Now FFFFADD0-FFFFBEFF.
- `pThrottlePlate` FFFF64B0 is the raw value. Now FFFF64B8, after the sensor-fault fallback.

`AZ1G701VConfig.h` was merged into the header and removed.

## Gate REVIEW entries

- Stock words CCCD4, CD1E8, CD3A8 -> E1011: bytes (00 0E 10 11 12 13 ...) of one-byte fuel map blocks that start
  at 0xCCCD0, 0xCD1E4 and 0xCD3A4 (descriptors 0x9B7C4, 0x9B818, 0x9B834). Not pointers.
- D4810 to D48A0 -> E1D31: a row of repeated breakpoint bytes (000E1D31 486381A4). Not pointers.
- Push ids 11, 12, 14, 29, 33 "known by logger xml only": reached as base + offset, see "Push signals".
- FFFFB4E0 inside the RAM hole: at 0x594, boot receive queue, bootloader only. Static RAM ends below it (ASSERT).

## Added or changed addresses

The other legacy values were checked with xmap or by the slot content and are unchanged.

| Item | Value | Evidence |
|---|---|---|
| dCalId / dEcuId | 0x2004 / 0xD61A0 | stock bytes "AZ1G701V" / 6E12786007 |
| pThrottlePlate | FFFF64B8 | logger; xmap x11; 0x1EC26-0x1EC4A same code as J |
| pInjectorPulseWidth | FFFF7B44 | logger; xmap from G and J; without latency |
| hRevLimDelete | 0x46F70 | holds 0x39040, loaded at 0x46D2C; block 0x39040-0x3907F identical to J |
| hInjectorScaling | 0x2E930 | holds 0xC8E54, loaded at 0x2E904 |
| hWgdc / sWgdc | 0x46954 / 0x133D0 | code equals J 0x13C94 over 0x180 bytes |
| hPolf / sPolf | 0x46F94 / 0x33EF0 | loads the Polf tables; same code as J 0x31404 |
| hBaseTiming / sBaseTiming | 0x47058 / 0x3D06A | called at 0x46E88; prologue equals J 0x3A444, a literal pool sits inside |
| tPolfKca Alt / BLo / BHi | 0x9B7C4 / 0x9B818 / 0x9B834 | xmap from G and J; slots 0x34140, 0x34158, 0x3415C |
| tIntakeTempCompensation, hook | 0x9BD2C, 0x3D494 | xmap from G and J |
| Pull2D / Pull3D inject | 0xBE84C-0xBE873 / 0xBE900-0xBE923 | functions identical to J apart from literals, moved by +0xD0 |
| Cruise, brake, clutch flags | FFFF61A2-61A4, FFFF679B | SSM 0x121 getter 0x57CE2; xmap |
| pTestModeFlags / pDefogFlags | FFFF6778 / FFFF6793 | SSM getters 0x61 / 0x64; xmap |
| pSSMResetByte | FFFF32CA | AA55 stored at 0x569B0, 4055 at 0x569DE; xmap from J |
| pIntakeChargeTemp, pEngineCoolantTemperature | FFFF6538, FFFF652C | xmap from G and J |
| hMemoryResetLimit | 0x11A64 = FFFFBF9F | four readers: 0x100C4, 0x10132, 0x10222, 0x104CC |

The CEL hook stays disabled in `Metadata.c`.

## Hooked tables (dead-hook check)

`helpers/tablecheck.py` on every table in the header: each hooked slot is loaded by stock code and points at a
full-size table. No 2x2 dummy, nothing to fix.

| Hook slot | Descriptor | Size, data | ECUFlash name |
|---|---|---|---|
| 0x13680 | 0x990B4 | 11x15, C0DD4 | Target Boost |
| 0x13B64 | 0x99098 | 15x13, C0BE4 | Initial Wastegate Duty |
| 0x13B84 | 0x9907C | 15x13, C09EC | Max Wastegate Duty |
| 0x34140 | 0x9B7C4 | 17x18, CCCD0 | Primary Open Loop Fueling |
| 0x34158 | 0x9B818 | 17x18, CD1E4 | unnamed; loaded at 0x33FEE and 0x34012, J's counterpart is KCA Additive B Low |
| 0x3415C | 0x9B834 | 17x18, CD3A4 | unnamed; loaded at 0x33FFC, J's counterpart is KCA Additive B High |
| 0x3D378 | 0x9C370 | 17x18, D1434 | Base Timing Primary Cruise |
| 0x3D384 | 0x9C38C | 17x18, D15F4 | Base Timing Primary Non-Cruise |
| 0x3D380 | 0x9C3A8 | 17x18, D17B4 | Base Timing Reference Cruise (AVCS) |
| 0x3D388 | 0x9C3C4 | 17x18, D1974 | Base Timing Reference Non-Cruise (AVCS) |

## A8 and B7

From the stock handlers and dispatch table; checked by the gate.

| Item | Value | Item | Value |
|---|---|---|---|
| A8 / B7 dispatch words | 0x8BB00 / 0x8BB24 | A8 / B7 handlers | 0x8A4B8 / 0x8A6F4 |
| receive, queue | 0x8D1AE, 0x8D14A | reject, finish | 0x88946, 0x8CC1A |
| getters / trailer | 0x5D714 / 0x8BA34 | scratch | FFFFA77C-FFFFA8CF |
| B7 RX / TX buffer | FFFFA77E / FFFFA87B | TX count | FFFFA8D0, loaded at 0x8A64E and 0x8A672 |
| ID limit | 0x350 (literal 0x8A5E6) | B7 window | FFAF44-FFBF00 |

## Flash

| Block | Range | Limit |
|---|---|---|
| A8 (`SSMXR_ROM_START`) | 0xD7C00-0xD7DBF | 0x400 bytes |
| B7 | 0xD8000-0xD8113 | 0xD8114 |
| Push | 0xDB000-0xDB893 | 0xDBC00 |
| MerpMod hole | 0xE1000-0xEEC53 | 0xFFAF8 |

0xD7500 holds stock data; the fill starts at 0xD7A50. No aligned stock word points into the first three blocks. In
the MerpMod hole, stock words of the form 000Fxxxx lie above the used part and are table sizes or record bytes.

## RAM hole FFFFADD0-FFFFBEFF

- Highest stock application variable is the flag FFFFADAC (written at 0x892E4, 0x89326, 0x8937A), just after the
  ISO-TP buffers. The hole starts 0x24 above it.
- The only stock word into the hole is FFFFB4E0, see above.
- 16-bit constant B000 (0x102AC) is in the memory test, as on J. Other hits are literal-pool words, not code.
- Stacks start at BFA0 and BF7C, as in G and J.

## CAN mailboxes and IDs 0x642/0x643

- Application init 0x13E3E passes 19 records at 0x5CBD4 to 0x5BE4: mailboxes 1-18. Boot init uses mailbox 0 only.
- MerpMod uses 19 (0x0EC) and 27-30. Spare slots are inactive, so 20-26 are not written.
- The setup function, 0x5BE4, is the same as on J. Stock init clears ID, mask and mode of mailboxes 1-31.
- No stock CAN record and no aligned stock word holds 0x642 or 0x643.
- Not proven: whether another module on the car uses 0x642/0x643.

## Push signals

Names, scales and units are copied from J. Ids 1 and 4 are SSM parameters 00000E and 000008. MerpMod ids 5,
7, 8 and 35-60 are `pRamVariables` members, checked by the gate against the linked layout.

| Ids | Sources |
|---|---|
| 2 3 6 9 10 13 15-26 28 30 32 34 | logger and xmap agree |
| 12: FFFF5E94 | logger; target boost 5E9C minus MAP, 0x1371C equals J 0x13FE0 |
| 33: FFFF5E98 | logger; sits 4 bytes before the absolute target 5E9C, as on J (5F00, 5F04); stored by 0x13584, the counterpart of J 0x13E48 |
| 14, 11: FFFF5EA0, 5EA4 | logger; code 0x1373C equals J 0x14000, base FFFF5F0C, offsets -6C and -68 |
| 27: FFFF5EB8 | logger; product of max duty and corrections clamped at 0x13A30, stored at base FFFF5F08 - 50, as J 5F70 - 50 |
| 29: FFFF6A0A, U16 | logger; 0x237F0 packs FFFF7650 to FFFF69EC+1E, as J FFFF7324 to FFFF6AA0+1E |
| 31 61 62 63: FFFF7F05-7F08 | logger; SSM parameter pointer table 0x5D3B0; knock code 0x404C4 equals J 0x3D810 |

## Builds

The A8 extended read, B7 write, push v2 and `RAM_PERSIST` are on by default, on offline checks alone.
`SSM_EXTENDED_READ_OVERRIDE=0` and `SSM_B7_WRITE_OVERRIDE=0` leave out A8 and B7; the target header sets the other two.

## Flex fuel (2026-12-27)

`E85_HACKS` is 1. Hooked: injector scalar, tip-in, cranking, start-up 1 to 3 and Timing Compensation A (IAT).
The start-up 2 routine takes the larger of two components. The header names the tables of the first; those of the
second are all zero in the stock ROM, so they need no hook. If a tune fills them, the flex multiplier does not apply to them.
Checked offline: the port gate, and the stock routines run in an SH-2E emulator. With the fuel and timing hacks off
their results equal stock; with a changed multiplier only the named tables change. Not tested on an ECU.
With `DefaultTimingHackEnabled` on, the two MerpMod IAT tables replace the stock one, so set them first.
