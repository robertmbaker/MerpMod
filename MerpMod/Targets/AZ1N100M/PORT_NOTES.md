# AZ1N100M: A8 extended read, B7 write, Dynamic Push v2

**Status: not bench tested. The acceptance gate passes. This ROM is a manual, so the MerpMod rev limiter is
used.** Evidence: the calibration byte 0xC4B75 is 0x55 (read at 0x2A31A, manual flag FFFF6C40); SSM parameter 0x61
bit 6 (AT vehicle) reads that flag. The definition also says MT.

Stock SHA-256 `f9d81b0882eaef462380ddc8fe70749b3daa75cea670b36c8d2e86acdc6efd01`. References: AZ1G202G ("G") and
AZ1J500G ("J"). "xmap" is `tools/xmap.py` from G and J; "logger" is the RomRaider logger definition for ECU
8B32783107.

## Unresolved

- **Target boost is looked up twice here, and MerpMod changes both.** 0x140C4 uses requested torque (result
  FFFF5F10, the target boost). 0x14110 reads the same table with the torque value FFFF6050 (result FFFF5F14, read
  at 0x15DE0). J has only the first. Both load the hooked slots, so both get `TargetBoostOutput`, also when
  the boost hack is switched off at run time. The effect on the code after 0x15DE0 is not known. Check it
  before boost tuning.
- **The car's CAN bus is different from the other targets.** The ECU does not use 0x0EC or 0x640-0x643, but nothing
  here shows whether another module does. Log the bus before enabling MerpMod CAN.
- CAN traffic, timing load and RAM ownership need a bench.

## Errors in the legacy header

| Item | Legacy | Now | Why |
|---|---|---|---|
| pRamHoleStart / End | FFFFA840 / BF50 | FFFFAD20 / BEFF | overlapped live ISO-TP buffers up to FFFFACF3 and the flag FFFFACF4; the end was too close to the stack |
| sRevLimEnd | 0x3EB0C | 0x3EB08 | the caller must continue at the tail jump at 0x3EB08; 0x3EB0C is past it |
| hMemoryResetLimit | 0x11C58 | 0x11A44 | 0x11C58 holds A002E540; 0x11A44 holds FFFFBF9F and has the four readers 0xFFF0, 0x1005E, 0x1014E, 0x103F8 |
| pClutchFlags | FFFF67BF | FFFF6C5F | SSM 0x121 getter 0x5EDB8; xmap from G and J |
| pCoast / Resume / BrakeFlags | FFFF61B6-61B8 | FFFF650E-6510 | same getter; xmap from G and J |
| pTestMode / pDefogFlags | FFFF679C / 67B7 | FFFF6C3C / 6C57 | SSM getters 0x61 / 0x64; xmap from G and J |
| pThrottlePlate | FFFF68B8 | FFFF68C0 | 68B8 is the raw value before the fault fallback |
| dRomHoleStart | 0xDC193 | 0xDE000 | unaligned |

`AZ1N100MConfig.h` was merged into the header and removed.

## Gate REVIEW entries

- Stock words into the MerpMod hole, 0x9644C to 0x9B3xx -> E000E, E0010, E0800 and similar: size and type fields of table
  descriptors (000E000E is 14x14). C14F4, C1500, C1504 are breakpoint values. None is a pointer.
- Push ids 11, 12, 14, 29, 33 "known by logger xml only": reached as base + offset, see "Push signals".
- FFFFB4E0 inside the RAM hole: at 0x594, boot receive queue, bootloader only. Static RAM ends below it (ASSERT).

## Added addresses

The remaining legacy values were checked with xmap or by the slot content and are unchanged.

| Item | Value | Evidence |
|---|---|---|
| dCalId / dEcuId | 0x2004 / 0xD9860 | stock bytes "AZ1N100M" / 8B32783107 |
| pThrottlePlate | FFFF68C0 | xmap x12 from J; 0x25BBE-0x25BE2 same code as J |
| pInjectorPulseWidth | FFFF7BF0 | logger and xmap; without latency |
| hRevLimDelete / block | 0x4CBD4 / 0x3EAC8-0x3EB07 | loaded at 0x4C996; block identical to J |
| hInjectorScaling | 0x34B5C | holds 0xCB440, loaded at 0x34B30 |
| hWgdc / sWgdc | 0x4C678 / 0x13E50 | same code as J 0x13C94 apart from GBR offsets, which are 8 to 10 higher |
| hPolf / sPolf | 0x4CBF8 / 0x3987C | loads the Polf tables; same code as J 0x31404 |
| hBaseTiming / sBaseTiming | 0x4CCBC / 0x42C10 | same code as J 0x3A444 over 0x260 bytes |
| tIntakeTempCompensation, hook | 0x99608, 0x42FC4 | xmap from G and J |
| Pull2D / Pull3D inject | 0xBE9F0-0xBEA17 / 0xBEAA4-0xBEAC7 | functions identical to J apart from literals, moved by +0x274 |
| pSSMResetByte | FFFF30EE | AA55 stored at 0x5DA48, 4055 at 0x5DA76; xmap from J |
| pIntakeChargeTemp, pEngineCoolantTemperature | FFFF6948, FFFF6934 | xmap from G and J |

AVCS is off. The CEL hook stays disabled in `Metadata.c`.

## Hooked tables (dead-hook check)

`helpers/tablecheck.py` on every table in the header: each hooked slot is loaded by stock code and points at a
full-size, named table. No 2x2 dummy, nothing to fix.

| Hook slot | Descriptor | Size, data | ECUFlash name |
|---|---|---|---|
| 0x14314 | 0x9644C | 14x14, C1304 | Target Boost |
| 0x14624 | 0x96430 | 11x10, C11B8 | Initial Wastegate Duty |
| 0x14644 | 0x96414 | 11x10, C1088 | Max Wastegate Duty |
| 0x39ACC | 0x990C8 | 19x18, CF30C | Primary Open Loop Fueling (KCA Alternate Mode) |
| 0x39AE4 | 0x9911C | 19x18, CF6F8 | Primary Open Loop Fueling (KCA Additive B Low) |
| 0x39AE8 | 0x99138 | 19x18, CF8E4 | Primary Open Loop Fueling (KCA Additive B High) |
| 0x42EAC | 0x99C44 | 19x18, D38A8 | Base Timing Primary Cruise |
| 0x42EB8 | 0x99C60 | 19x18, D3A94 | Base Timing Primary Non-Cruise |
| 0x42EB4 | 0x99C7C | 19x18, D3C80 | Base Timing Reference Cruise (AVCS) |
| 0x42EBC | 0x99C98 | 19x18, D3E6C | Base Timing Reference Non-Cruise (AVCS) |

The boost Pull3D slot 0x14318 is also used at 0x14158 for table 0x963F8 (atmospheric compensation). That is
safe: `Pull3DRamHook` passes tables in flash on to the stock function.

## A8 and B7

From the stock handlers and dispatch table; checked by the gate.

| Item | Value | Item | Value |
|---|---|---|---|
| A8 / B7 dispatch words | 0x8947C / 0x894A0 | A8 / B7 handlers | 0x87CF0 / 0x87F2C |
| receive, queue | 0x8A8F2, 0x8A88E | reject, finish | 0x862BE, 0x8A35E |
| getters / trailer | 0x6698C / 0x893BC | scratch | FFFFA6C4-FFFFA817 |
| B7 RX / TX buffer | FFFFA6C6 / FFFFA7C3 | TX count | FFFFA818, loaded at 0x87E86 and 0x87EAA |
| ID limit | 0x350 (literal 0x87E1E) | B7 window | FFAE94-FFBF00 (4204 bytes) |

## Flash

Everything is in the one large blank area, 0xDC0F8-0xF88FF. The usual places hold stock data.

| Block | Range | Limit |
|---|---|---|
| A8 (`SSMXR_ROM_START`) | 0xDC200-0xDC3BF | 0x400 bytes |
| B7 | 0xDC800-0xDC913 | 0xDC914 |
| Push | 0xDD000-0xDD893 | 0xDDC00 |
| MerpMod hole | 0xDE000-0xEBC53 | 0xF8900 (stock data follows) |

## RAM hole FFFFAD20-FFFFBEFF

- Highest stock application variable is the flag FFFFACF4 (written at 0x86C5C, 0x86C9E, 0x86CF2), just after the
  ISO-TP buffers. The hole starts 0x2C above it.
- The only stock word into the hole is FFFFB4E0, see above.
- 16-bit constant B000 (0x101D8) is in the memory test, as on J. Other hits are literal-pool words, not code.
- Stacks start at BFA0 and BF7C, as in G and J.

## CAN: mailboxes, IDs, bus and rate

- Setup function 0x59FC has two callers. The application (0x19CA0) passes 26 records at 0x65C0C: mailboxes 1-25,
  IDs 140 (twice, both mailbox 1) 141 144 360 361 0D1 0D2 0D3 0D4 148 149 368 7DF 7E0 7E8 152 280 282 15A 370 372 161
  3D1 0D0 660. The bootloader (0xF9DC) passes one record, mailbox 0.
- **Mailboxes 26-31 are free.** MerpMod uses 26 (0x0EC) and 27-30. Spare slots are inactive.
- **IDs 0x0EC and 0x640-0x643** are in no stock record.
- This setup function also self-tests each mailbox it configures: it writes 5AA5 and A55A to the data area (0x11448) and
  reads them back (0x114AC). It takes the mailbox number from the record, so it never touches 26-31.
- Driver 0x10BAC-0x10F5F and interrupt handler 0xF3EC-0xF7EB have the same instructions as J; only literals
  differ. The init loop 0xB040, same as J, clears ID, mask and mode of mailboxes 1-31.
- **Bus:** the first argument is 0, which is HCAN0, as on J. 7E0/7E8 are on it.
- **Bit rate:** BCR0 is 1 as on J. BCR1 is E321 against A731. Both give 20 time quanta per bit, so the rate is the
  same; the sample point is at 80 % instead of 60 %.
- **Push timing:** `CustomCanService` runs from the MAF hook. sMafCalc 0x47A4 is called from the task at 0xDC50, which
  matches J 0xDD24 instruction by instruction, and its entry in the task table (0x3DA4, J 0x3F8C) has the same
  parameters.

## Push signals

Names, scales and units are copied from J. Ids 1 and 4 are SSM parameters 00000E and 000008. MerpMod ids 5,
7, 8 and 35-60 are `pRamVariables` members, checked by the gate against the linked layout.

| Ids | Sources |
|---|---|
| 2 6 9 10 13 15-26 28 30 32 34 | logger and xmap agree |
| 3: FFFF68C0 | **logger says 68B8**, the raw value before the fault fallback. Final value used, as on J |
| 12, 33: FFFF5F08, 5F0C | logger; 0x141D4 stores target boost 5F10 minus MAP at 5F08; 0x1410C stores 5F10 minus atmospheric pressure at 5F0C |
| 14, 11: FFFF5F18, 5F1C | logger; 0x141E4-0x14310 is J 0x13FF0 with base FFFF5F80 and offsets -68 and -64 |
| 27: FFFF5F30 | logger; product of max duty and corrections clamped at 0x144F0, stored at base FFFF5F84 - 54 |
| 29: FFFF6EF6, U16 | logger; 0x2C22A packs FFFF7738 to FFFF6ED8+1E, same code as J 0x248B6 |
| 31 61 62 63: FFFF7FB5-7FB8 | logger; SSM parameter pointer table; knock code 0x460B4 equals J 0x3D810 |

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
