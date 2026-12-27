# AZ1G101M port notes: A8 extended read, B7 RAM write, dynamic push v2

**Not bench tested.** The port gate passes; everything here is offline analysis. Do not flash this on the
strength of these notes alone.

Base ROM: factory dump `AZ1G101M.bin`, SHA-256
`8ea25f2ad4866c6b16c67ee2a7618c0ae80b2f025788ab3124cf7bb117a10f8d`, ECU ID 5C42584007.
References: AZ1G101N (finished port, near-identical code) and AZ1G202G. "xmap xN" means N matching code
sites voted for the address against AZ1G202G.

## Base file: now the factory dump

This port was first built against `SubaruRoms/OEM/AZ1G101M.bin`, which is a tuned file. The gate now pins the
factory dump above and passes on it. The patch file (mot) did not change.

These earlier statements described the tuned file only and **no longer apply** to the base:
rewritten A8 handler (0x770D4-0x77187), zeroed 0.5 closed loop limits (0x2E698, 0x30040), 100 % wastegate clamp
(0x1472C), cleared table byte 0x774BC, and possibly tuned calibration. The factory dump has the factory handler, 0.5, 90 % and 01.
The comparison confirms that the tuned file also had many changed calibration tables. Do not use it as a base.

Still true: with the new A8 handler, tools that rely on the tuned file's special F2xxxx or F4xxxx IDs get a rejection (0x12).

## Transmission: manual

Version text at 0x2000 is `PF3H4T EU AU MB MT` (AZ1G101N says `AT`), the ECUFlash definition says MT, and the
old config had AUTO_TRANS 0. Calibration byte 0xC2B9F, read at 0x22806, is 0x55 (AZ1G101N, automatic: 0xAA). So `AUTO_TRANS 0`, MerpMod's own limiter is active, and `sRevLimEnd` = 0x35200 is
the true end of the stock limiter (0x351C0-0x351FF). Linked `RevLimDeleteHooked` = 0x00035200.

## Code and RAM equal AZ1G101N

A word-by-word comparison of the factory dump with AZ1G101N shows, outside calibration data, only pointers to
moved calibration data, ID text and the counters at 0xFF8. No RAM address literal
differs. Therefore the code and RAM proofs in AZ1G101N's PORT_NOTES.md (branch `port/AZ1G101N`) hold here.

## Corrected or added header values

| Name | Value | Evidence |
|---|---|---|
| pThrottlePlate | 0xFFFF6508 (was 6500) | 6500 is the raw value, also named by the logger xml. 0x1F7AA copies it to 6508, or a fixed fallback after a sensor fault. 6508 has 14 users |
| pCoastFlags, pResumeFlags, pBrakeFlags | 0xFFFF61F2, 61F3, 61F4 (were 61F3, 61F4, 61F8) | xmap; SSM switch getter 0x53B7E uses them in the same bit order as the references |
| hPull2DTipInEnrich | 0x000345D4 (was 343AC) | xmap; same code as AZ1G101N. Used by E85_HACKS only |
| hPull2DIntakeTempCompensation, tIntakeTempCompensation | 0x000395DC, 0x000875FC | xmap; definition "Timing Compensation A (IAT)" |
| pSSMResetByte | 0xFFFF2F9E | written at 0x528AE and 0x52888, tested at 0x28C54 |
| pIntakeChargeTemp, pEngineCoolantTemperature | 0xFFFF6588, 0xFFFF657C | xmap; target boost code 0x1412E |
| Pull2D / Pull3D inject | 0xBE84C-0xBE874 / 0xBE900-0xBE924 | code equals AZ1G101N |
| pRamHoleEnd | 0xFFFFBEFF (was BF70) | boot stack |

The other old header values were each confirmed by xmap, by slot contents, or by the identical code.
Base timing, fuel, boost and wastegate slots hold the tables that the ECUFlash definition names.
The CEL hook stays disabled in Metadata.c. AVCS hacks are off. `AZ1G101MConfig.h` moved into the header.

## A8 and B7

Same addresses as AZ1G101N: slots 0x78618 / 0x7863C, handlers 0x770C0 / 0x772FC, receive 0x79AA2, queue 0x79A3E,
reject 0x7569E, finish 0x7950E, getters 0x5958C, trailer 0x78558, ID limit 0x350 (word 0x771EE), scratch
0xFFFFA034-0xFFFFA187, TX count 0xFFFFA188 (stock store at 0x77258). All read from this ROM's code.
B7 window 0xFFA874-0xFFBEFF.

## Gate review items

| Item | Explanation |
|---|---|
| Stock words -> E1D31, 12 places in D2C5C-D2CEC | Calibration bytes, not pointers. Descriptors 0x887F4 and 0x88810 are 8 x 6 tables with one-byte cells and data at 0xD2C5C / 0xD2CC4. Each row is `00 0E 1D 31 48 63 81 A4`. AZ1G101N holds the same bytes at 0xD2A94 / 0xD2AFC |
| "logger xml only: 11 12 14 29 33" | Reached as base + offset. Producers 0x142B0, 0x142C0, 0x14184, 0x242A8 are the same code as AZ1G101N |
| FFFFB4E0 in RAM hole | boot receive queue, bootloader only, known and accepted |
| FFFFAAAA in RAM hole | operand of a multiply self test (0x50404), not an address |

## Push signals

Same ids and stock addresses as AZ1G101N. Nothing was substituted. The logger xml for 5C42584007 agrees, except:

- **id 3**: logger gives raw 6500; 6508 is used, see above.
- **id 26** (injector pulse width): logger gives 784C, 785C is used. The loop at 0x36EE0 writes the computed pulse
  width to 785C and pulse width + latency (6F64) to 784C. 785C is the reference meaning, and MerpMod's duty cycle
  code adds the latency itself.
- **ids 31, 61, 62, 63** (knock sums): not in the logger xml for this ECU. Sources: pointer table 0x59228 and
  the code using it at 0x3C914.

## Mailboxes 19-30 and IDs 0x642/0x643: free

Setup 0x5D0C, tables 0x11B34 (1 entry) and 0x58A6C (19 entries, mailboxes 1-18). Contents and all CAN code equal
AZ1G101N. No 0x642/0x643 in them. Unproven: whether another module on the car uses those IDs.

## Memory

- RAM hole 0xFFFFA700-0xFFFFBEFF: highest stock object is the byte at 0xFFFFA664. Static end 0xFFFFA87C.
  Boot stack reaches at most BF24. Reset limit word 0x11C58 has three readers, as on AZ1G101N; patched to A6FF.
- ROM: A8 0xD7500-0xD76BF, B7 0xD7900-0xD7A13, push 0xDB000-0xDB893 (blank run 0xD5CC8-0xDC5FF); ROM hole
  0xE1200-0xEEE40 (blank run 0xDF804-0xFFAF7). Linker ASSERTs guard sizes, order and limits.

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
