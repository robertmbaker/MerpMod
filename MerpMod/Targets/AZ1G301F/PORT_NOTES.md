# AZ1G301F: A8 extended read, B7 write, Dynamic Push v2

**Status: not bench tested. The acceptance gate passes. This ROM is a manual, so the MerpMod rev limiter
is used.** Evidence: the RomRaider definition says MT, and the calibration byte 0xC2C76 is 0x55, which makes
0x1DE68 set the manual flag FFFF6580. On the automatic AZ1G101N the matching byte 0xC2B9F is 0xAA. SSM
parameter 0x61 bit 6 (AT vehicle) reads that flag.

Stock SHA-256 `f215190070235670f28e4a299e2f2a10654dd0513fc23ea6235d22f355359251`. References: AZ1G202G ("G")
and AZ1J500G ("J") for addresses, A2UI001L for the A8 mechanism. "xmap" is `tools/xmap.py` from G and J (both
agree); "logger" is the RomRaider logger definition for ECU 5A04784207.

## Unresolved

- **Two logger addresses were not used.** Id 3 and id 26 differ from the logger; see "Push signals".
- **No cruise or brake switches.** The stock getter for SSM 0x121 reports those bits as constant 0, and G's
  cruise module has no counterpart. `pResumeFlags`, `pCoastFlags` and `pBrakeFlags` are not defined, so there is
  no live launch adjust, the `PROG_MODE` menu cannot change values, and launch control does not check the brake.
  `PROG_MODE` stays 1 because shared `BoostHacks.c` and `FailSafes.c` use `ValetMode` without a guard and do
  not compile at 0.
- CAN traffic, timing load and RAM ownership need a bench.

## Gate REVIEW entries

- Stock words 0xCBCF8 and 0xCC5A8 -> E1212: not pointers. They are bytes (00 0E 12 12 12 ...) of two one-byte
  map data blocks that start at 0xCBCF4 and 0xCC5A4, named by the table descriptors at 0x83428 and 0x83498.
- Push ids 11, 12, 14, 29, 33 "known by logger xml only": reached as base + offset, see "Push signals".
- FFFFAAAA and FFFFB4E0 inside the RAM hole: see "RAM hole".

## Added or changed addresses

The legacy header was an early one with few hooks. Its values were checked and kept, except pThrottlePlate.

| Item | Value | Evidence |
|---|---|---|
| dCalId / dEcuId | 0x2004 / 0xD569C | stock bytes "AZ1G301F" / 5A04784207 |
| pThrottlePlate | FFFF62AC (was 62A4) | 0x1AC82-0x1ACB2 copies 62A4 to 62AC with a fault default, same code as J 6540 |
| pInjectorPulseWidth | FFFF7580 | xmap x10; loop 0x31228-0x3124A stores 7570 = 7580 + latency 6C88 |
| hInjectorScaling | 0x25B0C | literal slot of 0xC7B94, loaded at 0x25AE0 |
| hPolf / sPolf | 0x3D010 / 0x2A604 | same caller sequence as G 0x42484; the function loads the Polf tables |
| hBaseTiming / sBaseTiming | 0x3D0D4 / 0x335C4 | lockstep with G 0x38B98, 308 of 308 instructions |
| Rev limit block | 0x2F554-0x2F593 | identical to G and J; caller word 0x3CFEC |
| hWgdc / sWgdc | 0x3CB08 / 0x13C98 | code equals G 0x13E80 |
| Pull2D / Pull3D inject | 0xBE71C-0xBE743 / 0xBE7D0-0xBE7F3 | functions identical to J, moved by -0x60 |
| pSiDrive | FFFF611E | SSM getter 0x16A (0x4E060) |
| pTGVLeft / RightVoltage | FFFF404A / FFFF403E | base FFFF4040 (0x5242) +A / -2, as G 0x542A |
| pClutchFlags | FFFF659F | SSM 0x121 getter, bit 7 (0x4DFEE) |
| pDefogFlags / pTestModeFlags | FFFF6597 / FFFF657C | SSM getters 0x64 / 0x61; xmap |
| pSSMResetByte | FFFF2F92 | AA55 stored at 0x4CD14, 4055 at 0x4CD3C, compared at 0x3A87E |
| pIntakeChargeTemp, pEngineCoolantTemperature | FFFF632C, FFFF6320 | xmap from G and J |
| hMemoryResetLimit | 0x11A70 = FFFFBF9F | four readers as on J: 0x100C0, 0x1012E, 0x1021E, 0x104C8 |
| Other table and hook slots | see header | xmap plus slot contents; the gate proves every old value that is patched |

AVCS stays off; its addresses are xmap results, unused. The CEL hook stays disabled in `Metadata.c`. `AZ1G301FConfig.h` was merged into
the header and removed.

## Hooked tables (dead-hook check)

`helpers/tablecheck.py` on every table in the header. Each hooked slot is loaded by stock code (`mov.l`) and points at a
full-size table; no 2x2 dummy and nothing to fix. Names come from the
AZ1G300F definition, which the 301F one includes; the two ROMs differ in 16 bytes, none in a table.

| Hook slot | Descriptor | Size, data | Definition name |
|---|---|---|---|
| 0x13F48 | 0x8105C | 13x18, C0E58 | Target Boost |
| 0x1440C | 0x81040 | 14x18, C0BE4 | Initial Wastegate Duty |
| 0x1442C | 0x81024 | 14x18, C096C | Max Wastegate Duty |
| 0x2A854 | 0x83400 | 22x18, CBAC8 | Primary Open Loop Fueling |
| 0x2A86C | 0x83454 | 22x18, CC14C | unnamed; loaded at 0x2A702 and 0x2A726, J's counterpart is KCA Additive B Low |
| 0x2A870 | 0x83470 | 22x18, CC378 | unnamed; loaded at 0x2A710, J's counterpart is KCA Additive B High |
| 0x33860 | 0x83F88 | 22x18, D0178 | Base Timing Primary Cruise |
| 0x3386C | 0x83FA4 | 22x18, D03A4 | Base Timing Primary Non-Cruise |
| 0x33868 | 0x83FC0 | 22x18, D05D0 | Base Timing Reference Cruise (AVCS) |
| 0x33870 | 0x83FDC | 22x18, D07FC | Base Timing Reference Non-Cruise (AVCS) |

## A8 and B7

All values come from the stock handlers 0x734EC (A8) and 0x73728 (B7) and the dispatch table; checked by the gate.

| Item | Value | Item | Value |
|---|---|---|---|
| A8 / B7 dispatch words | 0x74A44 / 0x74A68 | receive, queue | 0x75ECE, 0x75E6A |
| ID limit | 0x350 (literal 0x7361A) | reject, finish | 0x71AD2, 0x7593A |
| getters / trailer | 0x551E4 / 0x74984 | scratch | FFFF9F08-FFFFA05B |
| B7 RX / TX buffer | FFFF9F0A / FFFFA007 | TX count | FFFFA05C, loaded at 0x73682 and 0x736A6 |

B7 window FFA6E4-FFBF00: start is the linked `ROMtoRAMArrayOffset`, end is hole end + 1.

## Flash

| Block | Range | Limit |
|---|---|---|
| A8 (`SSMXR_ROM_START`) | 0xD8400-0xD85BF | 0x400 bytes |
| B7 | 0xD8800-0xD8913 | 0xD8914 |
| Push | 0xDB000-0xDB893 | 0xDBC00 |
| MerpMod hole | 0xE1000-0xEE938 | 0xFFAF8 |

0xD7500 holds stock data; fill 0xD7F00-0xDC5FF is FF. The one aligned stock word into the fill, 0x73D54 =
000D8000, is a diagnostic id in the list 000D0400, 000D4000, 000D8000 (same list in G), and no block covers
0xD8000. In the MerpMod hole, other stock words of the form 000Fxxxx lie above the used part; those
examined are table sizes and CAN record bytes, not pointers.

## RAM hole FFFFA570-FFFFBEFF

- Highest stock application variable is the flag FFFFA538 (0x7246A, 0x724AC), the counterpart of J FFFFA7C0.
- FFFFAAAA (gate): at 0x4A88C, loaded at 0x4A6D8 as an arithmetic constant, as in G and J.
- FFFFB4E0 (gate): at 0x594, boot receive queue, bootloader only. Static RAM ends below it (ASSERT).
- Stacks start at BFA0 and BF7C, as in G and J; the hole ends at BEFF.
- 16-bit constants that would fall in the hole are data: B000 (0x10306, memory test), AA55 (0x4CEA2, a value).

## CAN mailboxes and IDs 0x642/0x643

- Application init 0x146E0 passes 19 records at 0x546C4: mailboxes 1-18, IDs 411 501 512 410 420 412 601 600 514
  422 421 513 7E8 7DF 7E0 7E8 620 515 520. Boot init 0xF864 uses mailbox 0 only (0x1194C).
- MerpMod uses 19 (0x0EC) and 27-30. Spare slots are inactive, so 20-26 are not written.
- Stock init (loop 0xB182-0xB196) clears ID, mask and mode of mailboxes 1-31, so the mask of 19 is zero.
- Drivers match J apart from literals and alignment; bootloader 0x1720-0x1960 is identical.
- Not proven: whether another module on the car uses 0x642/0x643.

## Push signals

Names, scales and units are copied from G. Ids 1 and 4 are SSM parameters 00000E and 000008. MerpMod ids 5,
7, 8 and 35-60 are `pRamVariables` members, checked by the gate against the linked layout.

| Ids | Sources |
|---|---|
| 2 6 9 10 13 15-25 27 28 30 32 34 | logger and xmap agree |
| 3: FFFF62AC | **logger says 62A4**, the raw value before the fault fallback. Final value used, as on J |
| 26: FFFF7580 | **logger says 7570**, which includes latency. xmap x10 from G and J; 7580 keeps the meaning id 26 has on G |
| 31 61 62 63: FFFF794D-7950 | **not in the logger.** Parameter pointer table 0x54E80 / 88 / 84 / 8C (in id order), same place and order as J 0x5C3B8 and G 0x5A50C. Knock code 0x36978 equals J 0x3D810 (0xA0 bytes) with base 794C for 7B90, so the bytes sit at +1 to +4 in both |
| 12: FFFF5EE4 | logger; target boost 5EEC minus MAP, code equals J 0x13FE0 |
| 33: FFFF5EE8 | logger; code 0x13E4C equals J 0x13E48 |
| 14, 11: FFFF5EF0, 5EF4 | logger; code 0x13FE4 onward equals J 0x13FE0-0x14124, base FFFF5F5C |
| 29: FFFF680E, U16 | logger; block 0x1F6DC packs FFFF70D4 to FFFF67F0+1E, as G FFFF7390 to FFFF6A10+1E |

## Builds

The A8 extended read, B7 write, push v2 and `RAM_PERSIST` are on by default, on offline checks alone.
`SSM_EXTENDED_READ_OVERRIDE=0` and `SSM_B7_WRITE_OVERRIDE=0` leave out A8 and B7; the target header sets the other two.

## Flex fuel (2026-12-27)

`E85_HACKS` is 1. Hooked: injector scalar, tip-in, cranking, start-up 1 to 3 and Timing Compensation A (IAT).
`hPull2DTipInEnrich` 0x2EA78 is new: the function at 0x2E9CE passes both tip-in tables through it.
The start-up 2 routine takes the larger of two components. The header names the tables of the first; those of the
second are all zero in the stock ROM, so they need no hook. If a tune fills them, the flex multiplier does not apply to them.
Checked offline: the port gate, and the stock routines run in an SH-2E emulator. With the fuel and timing hacks off
their results equal stock; with a changed multiplier only the named tables change. Not tested on an ECU.
With `DefaultTimingHackEnabled` on, the two MerpMod IAT tables replace the stock one, so set them first.
