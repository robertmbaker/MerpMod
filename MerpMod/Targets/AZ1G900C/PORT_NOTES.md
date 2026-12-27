# AZ1G900C port notes: A8 extended read, B7 RAM write, dynamic push v2

**Not bench tested.** The port gate passes; everything here is offline analysis. Do not flash this on the
strength of these notes alone.

Base ROM: factory dump `AZ1G900C.bin`, SHA-256
`2707903eb447d2ff95876e87418176bcd7f23234a8f4ec727a0db7c4984826ed`, ECU ID 7452584007.
References: AZ1G101N (finished port) and AZ1G202G. "xmap xN" means N matching code sites voted for the address
against AZ1G202G. "Lockstep" means the AZ1G101N function and this one were walked together and only relocated
literals differed.

## Base file: now the factory dump

This port was first built against `SubaruRoms/OEM/AZ1G900C.bin`, which is a tuned file. The gate now pins the
factory dump above and passes on it. The patch file (mot) did not change.

These earlier statements described the tuned file only and **no longer apply** to the base: checksums disabled
(`0, 0, 5AA5A55A` at 0xFFB80), the "ROM checksum" gate failure, and the reflash mark at 0xFFC4C. The factory dump has real
checksum entries and a blank word there. The question of other edits is settled too: below 0xC0000 the tuned file
differs in one byte (0x773BA), and above it in calibration tables. Do not use it as a base.

## Transmission: manual

Version text at 0x2000 is `WN1H4T EU NB MT`, the ECUFlash definition says MT, the old config had AUTO_TRANS 0, and
calibration byte 0xC2A5A, read at 0x22612, is 0x55 (AZ1G101N, automatic: 0xAA).
So `AUTO_TRANS 0` and MerpMod's own limiter is active. `sRevLimEnd` = 0x3500C is the true end of the stock limiter
(0x34FCC-0x3500B, lockstep). Linked `RevLimDeleteHooked` = 0x0003500C.

## Corrected or added header values

| Name | Value | Evidence |
|---|---|---|
| pThrottlePlate | 0xFFFF6520 (was 6518) | 6518 is the raw value. 0x1F5B6 copies it to 6520, or a fallback after a sensor fault (lockstep). Logger xml says 6520 |
| Base timing PNonCruise | slot 0x392D8 = 0x87B84 | code order: this result becomes the non-cruise primary, as on AZ1G101N |
| Base timing RNonCruiseAvcs | slot 0x392DC = 0x87BBC | same. Old header and ECUFlash definition have the two names swapped. The table data is identical and MerpMod treats all four slots alike, so there is no effect |
| pIam1 | 0xFFFF6A83 (was 0xFFFF6A883, a typo) | logger xml. Not used by MerpMod code |
| hPull2DIntakeTempCompensation, tIntakeTempCompensation | 0x000393E8, 0x00087524 | xmap; definition "Timing Compensation A (IAT)" |
| pSSMResetByte | 0xFFFF2FAA | xmap x8. Stock writes 0x4055 there at 0x526A2 and 0xAA55 at 0x5267C, tests it at 0x28A60 (lockstep) |
| pIntakeChargeTemp, pEngineCoolantTemperature | 0xFFFF65A0, 0xFFFF6594 | xmap; target boost code 0x13F24 (lockstep) |
| Pull2D / Pull3D inject | 0xBE84C-0xBE874 / 0xBE900-0xBE924 | code 0xBE800-0xBE99F identical to AZ1G101N |
| pRamHoleEnd | 0xFFFFBEFF (was BF70) | boot stack |

Confirmed by lockstep because xmap had no match: sWgdc 0x13D70, sBaseTiming 0x38FBE, sMemoryReset 0x100C0,
sCelTrigger 0x7AA04, and the hook slots in the task lists. The other old values match xmap or slot contents.
The CEL hook stays disabled in Metadata.c. AVCS hacks are off. `AZ1G900CConfig.h` moved into the header.

## A8 and B7

| Item | Value | Evidence |
|---|---|---|
| Dispatch slots A8 / B7 | 0x78568 / 0x7858C | stock table, gate |
| Stock handlers A8 / B7 | 0x76FBC / 0x771F8 | slot contents, gate |
| Receive, queue, reject, finish | 0x799F2, 0x7998E, 0x7559A, 0x7945E | A8 handler literals, gate |
| Getters, trailer | 0x59368, 0x784A8 | A8 handler literals, gate |
| Parameter ID limit | 0x350 | word at 0x770EA, compared at 0x77060 |
| A8 scratch | 0xFFFFA060-0xFFFFA1B3 | stock buffers; reply at A15F |
| B7 TX count | 0xFFFFA1B4 | literal at 0x771A4, stock store at 0x77154 |
| B7 window | 0xFFA834-0xFFBEFF | linked registry to hole end, gate |

## Push signals

Ids mean the same as on AZ1G202G. Nothing was substituted. The logger xml for 7452584007 names every stock address
except id 18.

| Ids | Address (0xFFFF....) | Second source |
|---|---|---|
| 2, 6, 9, 10, 15, 19, 20, 24, 26 | 6454, 6A31, 2D28, 6628, 7C78, 6F7C, 6450, 7FDC, 7874 | xmap and old header |
| 3 | 6520 | producer 0x1F5B6, see above |
| 1, 4 | 6844, 4140 | header (standard parameters 0E and 08) |
| 13, 16, 17, 21, 22, 23, 25, 27, 28, 30, 32, 34 | 5F04, 7CE8, 7D14, 79C0, 6528, 7714, 7FD4, 5F20, 7248, 6764, 7CE0, 7330 | xmap |
| 18 | 7C74 | xmap x6; no logger entry. All its neighbours moved by the same 0x18 and agree with the logger |
| 11, 14 | 5F0C, 5F08 | 0x140CC, lockstep with AZ1G101N 0x142C0: base 5F74 - 0x68 and - 0x6C |
| 12 | 5EFC | 0x140BC, lockstep: stored at 5F04 - 8 |
| 33 | 5F00 | 0x13F9A, lockstep: stored at 5F5C - 0x5C |
| 29 (U16) | 6A62 | 0x240B4: `mov.w r0,@(30,gbr)`, gbr = 6A44 |
| 31, 61, 62, 63 (U8) | 7C35, 7C36, 7C37, 7C38 | pointer table 0x59004, same order (1, 3, 2, 4) as AZ1G101N |

The gate's "logger xml only: 11 12 14 29 33" are the base + offset signals above.

## Mailboxes 19-30 and IDs 0x642/0x643: free

- The CAN driver is a newer revision than AZ1G101N's, so this was checked on its own, not by equality.
- Setup 0x5BE4 has two callers. 0xFAB0 passes one entry at 0x11940 (mailbox 0). 0x147DE passes the 19 entries at
  0x58848: mailboxes 1-18 only, IDs 410, 411, 412, 420, 421, 422, 501, 512-515, 520, 600, 601, 620, 7DF, 7E0, 7E8.
- 0x642 and 0x643 are in neither table. Raw 0x0642 occurs once, at 0x5F526, among jump offsets.
- Init 0xB13C clears mailboxes 1-31 and sets them inactive (0x2700), instruction for instruction as AZ1G101N.
- Every reference to the HCAN register block was listed. Outside the bootloader, mailbox memory is reached only
  from the base addresses (mailbox 0 or 1) in init 0xB13C / 0xB1E4 and in the helpers at 0x110D8 and 0x11580, which
  index by a mailbox number. No candidate constant falls in the control blocks of mailboxes 29 and 30
  (D4A0-D4DF). Candidates in D360-D49F (19-28) lie far outside the CAN code and look like data decoded as code;
  they were not disassembled one by one.
- Unproven: whether another module on the car uses 0x642/0x643.

## RAM hole 0xFFFFA6C0-0xFFFFBEFF

- Highest stock application object: byte flag at 0xFFFFA690 (users 0x75F38-0x75FF8, 0x7B7B2, 0x7B80E). Static end A83C.
- Stock words inside the hole listed by the gate: `FFFFB4E0`, boot receive queue, bootloader only, accepted;
  `FFFFAAAA`, operand of a multiply self test (0x501FC), not an address.
- Sign-extended constant 0xB000 (0x102AC) is a page size limit in the RAM test. Other 16-bit candidates are data
  decoded as code.
- Boot code 0-0x1FFF is identical to AZ1G101N. Boot stack 0x78 below BFA0, loader stack 0x58 below BF7C.
- Reset limit word 0x11A64 has three readers (literals 0x101A0, 0x10324, 0x10528), the same functions as on
  AZ1G101N. Patched to 0xFFFFA6BF.

## ROM placement

A8 0xD7500-0xD76BF, B7 0xD7900-0xD7A13, push 0xDB000-0xDB893 (blank run 0xD6050-0xDC5FF); ROM hole
0xE2000-0xEFC40 (blank run 0xDF804-0xFFAF7). The gate printed no "REVIEW stock words" entry.
Linker ASSERTs guard sizes, order and limits.

## Default build

The A8 extended read, B7 write, push v2 and `RAM_PERSIST` are on by default, on offline checks alone.
`SSM_EXTENDED_READ_OVERRIDE=0` and `SSM_B7_WRITE_OVERRIDE=0` leave out A8 and B7; the target header sets the other two. The old linker sometimes stops with "BFD assertion fail elf32-sh.c:7371" while
writing the ELF. The sources are not the cause: the same tree failed in one shell and linked in every try once
the toolchain `bin` directory was already on PATH.

## Unresolved

- Bus traffic on 0x642/0x643, timing load and RAM ownership need a bench.

## Flex fuel (2026-12-27)

`E85_HACKS` is 1. Hooked: injector scalar, tip-in, cranking, start-up 1 to 3 and Timing Compensation A (IAT).
The start-up 2 routine takes the larger of two components. The header names the tables of the first; those of the
second are all zero in the stock ROM, so they need no hook. If a tune fills them, the flex multiplier does not apply to them.
Checked offline: the port gate, and the stock routines run in an SH-2E emulator. With the fuel and timing hacks off
their results equal stock; with a changed multiplier only the named tables change. Not tested on an ECU.
With `DefaultTimingHackEnabled` on, the two MerpMod IAT tables replace the stock one, so set them first.
