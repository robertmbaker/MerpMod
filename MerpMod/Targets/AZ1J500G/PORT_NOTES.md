# AZ1J500G: A8 extended read, B7 write, Dynamic Push v2

**Status: not bench tested. The acceptance gate passes. This ROM is a manual,
so the MerpMod rev limiter is used.** Evidence: the RomRaider definition says MT, and the calibration byte
0xC2849 is 0x55, which makes 0x22E0C set the manual flag FFFF681C. On the automatic AZ1G101N the matching
byte 0xC2B9F is 0xAA. SSM parameter 0x61 bit 6 (AT vehicle) reads that flag.

References: AZ1G202G ("G") for addresses, A2UI001L for the A8 mechanism. "xmap" is
`tools/xmap.py` from G; "logger" is the RomRaider logger definition for ECU 7442594007.

## Resolved: HCAN0 mailbox 19

Stock receives ID 0x51B in mailbox 19 (record 0x5BCAC, polled at 0x1498E), and the shared default also uses
it for ID 0x0EC. This target sets `CUSTOM_CAN_ECA_MB 20`, which no stock record or literal uses, and
`CUSTOM_CAN_SPARE_MCS mcsInactive`: `CanSetup` skips inactive slots, so 19 and 21-26 are not written.
MerpMod now uses 20 and 27-30 only. The acceptance mask, which `CanSetup` leaves alone for 0x0EC, is already
zero: stock init 0xB13C clears ID, mask and mode of mailboxes 1-31 (loop 0xB152-0xB166).
Checked in code and by the gate, not on a bus.

## Unresolved

- Nothing blocks the build. CAN traffic, timing load and RAM ownership need a bench.

## Gate REVIEW entries

- Push ids 11, 12, 14, 29, 33 "known by logger xml only": stock reaches them as base + offset, so no literal
  holds the address. The store instructions are listed under "Push signals"; G has no literal for them either.
- FFFFAAAA and FFFFB4E0 inside the RAM hole: see "RAM hole".

## Identity and corrected legacy addresses

| Item | Value | Evidence |
|---|---|---|
| dCalId / dEcuId | 0x2004 / 0xD5310 | stock bytes "AZ1J500G" / 7442594007 |
| hPolf / sPolf | 0x4411C / 0x31404 (was 0x42C98 / 0x313F2) | same caller sequence and prologue as G 0x426A8 / 0x2FB4C; the function loads the Polf tables. The old pair is another routine |
| pInjectorLatency | FFFF6EC8 (was FFFF6E68) | logger E50; xmap x3 |
| pSSMResetByte (new) | FFFF305A | marker word: AA55 stored at 0x53E04, 4055 at 0x53E26, compared at 0x4179A; same routine pair as A2UI001L 0x52BC0 / 0x52BE4 |
| pIntakeChargeTemp | FFFF65C0 | xmap x45; packed-value block 0x247A4 matches G 0x23D38 |
| pEngineCoolantTemperature | FFFF65B4 | xmap x169; same block, 0x24792 |
| pThrottlePlate | FFFF6540 (kept) | logger E38; legacy header. G uses the raw sibling, here FFFF6538; 6540 is the same value with a fault default |
| pTGVLeft / RightVoltage | FFFF4046 / FFFF403A (kept) | base FFFF403C (0x5302) +A / -2, as G base FFFF4040 (0x542A) |
| Rev limit block | 0x363E0-0x3641F | identical instructions to G 0x34B28-0x34B67; caller word 0x440F8 |
| Pull2D / Pull3D inject | 0xBE77C-0xBE7A4 / 0xBE830-0xBE854 | functions identical to G, moved by -0x90 |
| Other hooks | unchanged | stock bytes, xmap or disassembly; the gate proves every old value |

G note: the G header has pSSMResetByte = FFFF2D8E, which no stock literal names. The matching
routine in G (0x5213E, 0x52164) writes FFFF2FB6. That header looks wrong. AVCS stays off;
its addresses are single-vote xmap results and are unused.

## Hooked tables (dead-hook check)

`helpers/tablecheck.py` on every table in the header. Each hooked slot is loaded by stock code (`mov.l`) and points at a
full-size table that the ECUFlash definition names; no 2x2 dummy and nothing to fix.

| Hook slot | Descriptor | Size, data | Definition name |
|---|---|---|---|
| 0x13F44 | 0x8A208 | 14x14, C0BCC | Target Boost |
| 0x14408 | 0x8A1EC | 11x10, C0A80 | Initial Wastegate Duty |
| 0x14428 | 0x8A1D0 | 11x10, C0950 | Max Wastegate Duty |
| 0x31654 | 0x8C688 | 19x18, CBC84 | Primary Open Loop Fueling (KCA Alternate Mode) |
| 0x3166C | 0x8C6DC | 19x18, CC070 | same (KCA Additive B Low) |
| 0x31670 | 0x8C6F8 | 19x18, CC25C | same (KCA Additive B High) |
| 0x3A6E0 | 0x8D204 | 19x18, CFF40 | Base Timing Primary Cruise |
| 0x3A6EC | 0x8D220 | 19x18, D012C | Base Timing Primary Non-Cruise |
| 0x3A6E8 | 0x8D23C | 19x18, D0318 | Base Timing Reference Cruise (AVCS) |
| 0x3A6F0 | 0x8D258 | 19x18, D0504 | Base Timing Reference Non-Cruise (AVCS) |

## A8 and B7

All values come from the stock handlers 0x7BF2C (A8) and 0x7C168 (B7) and the dispatch table.

| Item | Value | Item | Value |
|---|---|---|---|
| A8 / B7 dispatch words | 0x7D568 / 0x7D58C | receive, queue | 0x7E9DE, 0x7E97A |
| ID limit | 0x350 (literal 0x7C05A) | reject, finish | 0x7A4FA, 0x7E44A |
| getters / trailer | 0x5C71C / 0x7D4A8 | scratch | FFFFA190-FFFFA2E3 |
| B7 RX / TX buffer | FFFFA192 / FFFFA28F | TX count | FFFFA2E4, stock AA length word (0x7C0C2-0x7C0EA) |

The four helpers match G instruction for instruction apart from call targets.
B7 window FFA954-FFBF00: start is the linked `ROMtoRAMArrayOffset`, end is hole end + 1.

## Flash

| Block | Range | Limit |
|---|---|---|
| A8 (`SSMXR_ROM_START`) | 0xD7C00-0xD7DBF | 0x400 bytes |
| B7 | 0xD8000-0xD8113 | 0xD8114 |
| Push | 0xDB000-0xDB893 | 0xDBC00 |
| MerpMod hole | 0xE1000-0xEEC40 | 0xFFAF8 |

Stock fill 0xD7BAC-0xDC5FF is FF and no aligned stock word points into it. 0xD7500 holds stock data. The
gate printed no "REVIEW stock words" entry.

## RAM hole FFFFA7E0-FFFFBEFF

- Highest stock application variable is FFFFA7C0 (0x7AE98 and others). G ends at FFFFA820 with its hole
  at FFFFA840: the same 0x20 gap.
- FFFFAAAA (gate): at 0x5191C, loaded at 0x51768 as an arithmetic constant, as G 0x4FCB8.
- FFFFB4E0 (gate): at 0x594, boot receive queue, bootloader only. Static RAM ends below it (ASSERT).
- Limit word 0x11A64 = FFFFBF9F is read at 0x100C4 and 0x10132 (boot memory clear), 0x10222 (RAM test
  length) and 0x104CC (range check for an error code): the same four readers as G.

## CAN mailboxes 29/30, IDs 0x642/0x643

- Application init 0x146F4 passes 19 records at 0x5BBEC: mailboxes 1-19, IDs 411 501 512 410 420 412 601
  600 514 422 421 513 7DF 7E0 7E8 620 515 520 51B. Boot init 0xFAAE uses mailbox 0 only (0x11940).
- No stock literal points into the mailbox 29/30 area (FFFFD4A0-FFFFD4DF).
- Drivers 0x5BB8-0x61D0, 0x10C08-0x11708 and bootloader 0x1720-0x1960 match G. The interrupt handlers
  (0xF4C2) act only on unmasked mailboxes.

## Push signals

Names, scales and units are copied from G. No signal was substituted. Ids 1 and 4 are SSM parameters
00000E and 000008. MerpMod ids 5, 7, 8 and 35-60 are `pRamVariables` members, checked by the gate
against the linked layout.

| Ids | Sources |
|---|---|
| 2 3 6 9 10 13 15-28 30 32 34 | logger and xmap agree (3: see pThrottlePlate) |
| 31 61 62 63: FFFF7B91-7B94 | logger; parameter pointer table 0x5C3B8 / C0 / BC / C4 (in id order), same layout as G 0x5A50C |
| 12: FFFF5EFC | logger; 0x13FE0 stores target boost FFFF5F04 minus MAP FFFF6470 |
| 33: FFFF5F00 | logger; 0x13EB8 stores target boost minus FFFF6AFC (FFFF5F5C-5C) |
| 14: FFFF5F08 | logger; 0x1406C stores the proportional product (FFFF5F74-6C) |
| 11: FFFF5F0C | logger; 0x140A8 adds the integral step and clamps (FFFF5F74-68) |
| 29: FFFF6ABE, U16 | logger; 0x248B6 packs FFFF7324 to FFFF6AA0+1E, as G FFFF7390 to FFFF6A10+1E |

## Builds

The A8 extended read, B7 write, push v2 and `RAM_PERSIST` are on by default, on offline checks alone.
`SSM_EXTENDED_READ_OVERRIDE=0` and `SSM_B7_WRITE_OVERRIDE=0` leave out A8 and B7; the target header sets the other two. The CEL hook stays disabled in `Metadata.c`.
`AZ1J500GConfig.h` was merged into the header and removed.

## Flex fuel (2026-12-27)

`E85_HACKS` is 1. Hooked: injector scalar, tip-in, cranking, start-up 1 to 3 and Timing Compensation A (IAT).
`hPull2DTipInEnrich` was 0x35650, whose function never loads the tip-in tables. It is now 0x35878: the function at
0x357CE passes both tip-in tables through it.
The start-up 2 routine takes the larger of two components. The header names the tables of the first; those of the
second are all zero in the stock ROM, so they need no hook. If a tune fills them, the flex multiplier does not apply to them.
Checked offline: the port gate, and the stock routines run in an SH-2E emulator. With the fuel and timing hacks off
their results equal stock; with a changed multiplier only the named tables change. Not tested on an ECU.
With `DefaultTimingHackEnabled` on, the two MerpMod IAT tables replace the stock one, so set them first.
