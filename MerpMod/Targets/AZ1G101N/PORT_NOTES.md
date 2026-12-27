# AZ1G101N port notes: A8 extended read, B7 RAM write, dynamic push v2

**Not bench tested.** The port gate passes; everything here is offline analysis. Do not flash this on the
strength of these notes alone.

Stock ROM SHA-256 `8de91ab382cd04fec9bad4594939170fc7761f8b58d7fe114e61c68df072e7ab`, ECU ID 5C42504007,
automatic transmission. Reference for addresses: AZ1G202G. Reference for A8 and layout: A2UI001L.
"xmap xN" means N matching code sites voted for the address against AZ1G202G.

## Gate status

`PORT GATE PASSED`, every check, with the shared fixes from branch `ports`. Items the gate asks to review:

| Item | Explanation |
|---|---|
| "ids known by logger xml only: 11 12 14 29 33" | Stock reaches these as base + displacement, so no literal exists. AZ1G202G does the same. Second source for each is the producer code, see "Push signals". |
| Stock words in RAM hole: FFFFAAAA, FFFFB4E0 | see "RAM hole" |

The gate also confirms that the stock limiter is kept on this automatic, and that the mailboxes MerpMod
uses (19-30) are not among the stock ones (1-18).

## Rev limiter (safety, read first)

`AUTO_TRANS 1` selects a `RevLimCode()` in the shared `RevLimiter.c` that never touches the fuel cut flag.
`RevLimHook()` then jumps to `sRevLimEnd`, past the stock limiter. With the original value 0x35200 the
engine would have **no rev limit**. Here `sRevLimEnd` = `sRevLimStart` = 0x351C0, so the hook runs the whole
stock routine (0x351C0-0x351FE, then its normal exit at 0x35200). Linked word `RevLimDeleteHooked` = 0x000351C0.
Consequences: the stock limit applies; MerpMod red line, launch and valet rpm limits have no effect.

## Corrected or added header values

| Name | Value | Evidence |
|---|---|---|
| sRevLimEnd | 0x000351C0 (was 0x35200) | see above |
| pSiDrive | 0xFFFF6166 (was 6162) | SSM getter 0x16A in both ROMs; xmap. 6162 is never referenced |
| tFrontO2Scaling | 0x00088BF0 (was 87BF0) | value in slot 0x506AC, loaded at 0x50586 |
| hPull2DTipInEnrich | 0x000345D4 (was 343AC) | xmap x5; same function loads tTipInEnrich. Used by E85_HACKS only |
| pSSMResetByte | 0xFFFF2F9E | xmap x8. Stock writes 0x4055 there at 0x528AE and 0xAA55 at 0x52888, tests both at 0x28C54. Same code as A2UI001L 0xFFFF31AA |
| pIntakeChargeTemp | 0xFFFF6588 | xmap x43; target boost code 0x14132 |
| pEngineCoolantTemperature | 0xFFFF657C | xmap x166; target boost code 0x1412E |
| hPull2DIntakeTempCompensation, tIntakeTempCompensation | 0x000395DC, 0x00087604 | xmap; slot contents |
| Pull2D inject | 0x000BE84C-0x000BE874 | code equals AZ1G202G + 0x40 |
| Pull3D inject | 0x000BE900-0x000BE924 | same |
| pRamHoleEnd | 0xFFFFBEFF (was BF70) | boot stack, see RAM hole |

pThrottlePlate stays 0xFFFF6508: header and logger xml agree, and 0x1F7AC copies it from 0xFFFF6500 after a
fault check. AZ1G202G names its raw value (64C4) instead, so xmap points to 6500.
All other legacy hook slots hold their expected stock values and have the same loaders as AZ1G202G.
The gate confirms every guard value that is patched. The CEL hook stays disabled in Metadata.c.
AVCS hacks are off, as in the references; exhaust AVCS addresses were not matched and are omitted.
The options of `AZ1G101NConfig.h` moved into the header and that file was removed.

## A8 and B7

| Item | Value | Evidence |
|---|---|---|
| Dispatch slots A8 / B7 | 0x78618 / 0x7863C | stock table, gate |
| Stock handlers A8 / B7 | 0x770C0 / 0x772FC | slot contents, gate |
| Receive, queue, reject, finish | 0x79AA2, 0x79A3E, 0x7569E, 0x7950E | A8 handler literals, gate |
| Getters, trailer | 0x5958C, 0x78558 | A8 handler literals, gate |
| Parameter ID limit | 0x350 | word at 0x771EE compared by the stock handler |
| A8 scratch | 0xFFFFA034-0xFFFFA187 | stock buffers; reply at A133 |
| B7 TX count | 0xFFFFA188 | literal at 0x772A8, stock store at 0x77258 |
| B7 window | 0xFFA804-0xFFBEFF | linked registry to hole end, gate |

## Push signals

Ids 1-60 mean the same as on AZ1G202G; 31 and 61-63 are knock sums for cylinders 1-4. Nothing was substituted.
Every stock address is in `logger_STD_EN_v290.xml` for ECU 5C42504007. Second source:

| Ids | Address (0xFFFF....) | Second source |
|---|---|---|
| 1, 2, 3, 6, 9, 10, 15, 19, 20, 24, 26 | 682C, 643C, 6508, 6A19, 2D1C, 6610, 7C60, 6F64, 6438, 7FC4, 785C | header; xmap (id 3: see above) |
| 4 | 413C | header (standard parameter 8) |
| 13 | 5EEC | xmap x4 |
| 16, 17, 18 | 7CD0, 7CFC, 7C5C | xmap x5 each |
| 21, 22, 25 | 79A8, 6510, 7FBC | xmap x6, x3, x5 |
| 23, 27 | 76FC, 5F08 | xmap x1 each, agrees with logger |
| 28, 30, 32, 34 | 7230, 674C, 7CC8, 7318 | xmap x9, x12, x11, x12 |
| 11, 14 | 5EF4, 5EF0 | 0x142C0: base 5F5C - 0x68 (clamped sum) and - 0x6C (current product) |
| 12 | 5EE4 | 0x142B0: target boost 5EEC minus MAP 6438, stored at 5EEC - 8 |
| 33 | 5EE8 | 0x14184: target boost stored at 5F44 - 0x58, minus 6A84 stored at 5F44 - 0x5C |
| 29 (U16) | 6A4A | 0x242A8: `mov.w r0,@(30,gbr)`, gbr = 6A2C, same instruction in AZ1G202G |
| 31, 61, 62, 63 (U8) | 7C1D, 7C1E, 7C1F, 7C20 | pointer table 0x59228, same order (1, 3, 2, 4) as AZ1G202G 0x5A50C |

MerpMod signals: the gate matches each address with the linked structure.

Clutch and gear on this automatic: pClutchFlags 67DB (xmap x10, no split) and pCurrentGear 6A19 (xmap x3,
logger) are the same variables as on the manual AZ1G202G. What they read on a real automatic is unproven.
The clutch flag only feeds a log entry and `ClutchSwitchLast`. Gear feeds id 6 and the per-gear boost tables.

## Mailboxes 19-30 and IDs 0x642/0x643: free

- CAN driver code (0x5C00-0x6500, 0xAE00-0xB500, 0xF600-0xF900, 0x11200-0x117A0) equals AZ1G202G except for
  relocated pointers to helper functions and data.
- `0x5D0C` sets up mailboxes. It has two callers. 0xFA48 passes one entry at 0x11B34 (mailbox 1). 0x149D0
  passes the 19 entries at 0x58A6C, which use mailboxes 1-18 only and hold the same IDs as AZ1G202G:
  410, 411, 412, 420, 421, 422, 501, 512-515, 520, 600, 601, 620, 7DF, 7E0, 7E8.
- 0x642 and 0x643 are in neither table. Raw 16-bit 0x0643 occurs only in copyright text (0x2026, 0xC0022).
- Init (0xB364) clears mailboxes 1-31 and leaves them inactive (0x2700). The rest stay so.
- ISRs work on whole pending masks and then on table entries; none names a mailbox above 18.
- Unproven: whether another module on the car uses 0x642/0x643.

## RAM hole 0xFFFFA690-0xFFFFBEFF

- Highest stock application object: byte flag at 0xFFFFA664. Linked `_pRamVariables` = 0xFFFFA694, static end A80C.
- Stock words inside the hole listed by the gate:
  - `FFFFB4E0` (word 0x594): boot receive queue, bootloader only. Known and accepted.
  - `FFFFAAAA` (load at 0x50404): operand of a multiply self test, not an address.
- Sign-extended word constant 0xB000 (0x104EE) is a page size limit in the RAM test, bounded by the reset limit.
- Boot stack from BFA0: static depth 0x78 (BF28). Loader stack from BF7C: 0x58 (BF24). Both above BEFF.
- Reset limit: pointers to word 0x11C58 at 0x10384 (RAM test 0x102A4), 0x10508 (DMA clear 0x103AC) and 0x1070C
  (error classification 0x106A2). Patched to 0xFFFFA68F, all three leave the hole alone, as on the references.

## ROM placement

| Section | Range | Blank run it sits in |
|---|---|---|
| A8 | 0xD7500-0xD76BF | 0xD5B00-0xDC5FF |
| B7 | 0xD7900-0xD7A13 | same |
| Push v2 | 0xDB000-0xDB893 | same (limit 0xDC600) |
| ROM hole | 0xE1D40-0xEF21C | 0xDF804-0xFFAF7 |

The gate printed **no** "REVIEW stock words" entry: no aligned stock word points into these ranges.
Linker ASSERTs guard sizes, order and limits.

## Default build

The A8 extended read, B7 write, push v2 and `RAM_PERSIST` are on by default, on offline checks alone.
`SSM_EXTENDED_READ_OVERRIDE=0` and `SSM_B7_WRITE_OVERRIDE=0` leave out A8 and B7; the target header sets the other two.

## Unresolved

- Bus traffic on 0x642/0x643, clutch and gear behaviour, timing load and RAM ownership need a bench.
- Shared `RevLimiter.c` should handle AUTO_TRANS safely by itself.
- AZ1G202G's header has pSSMResetByte 0xFFFF2D8E, which no stock literal there references. The same reset code uses 0xFFFF2FB6.

## Flex fuel (2026-12-27)

`E85_HACKS` is 1. Hooked: injector scalar, tip-in, cranking, start-up 1 to 3 and Timing Compensation A (IAT).
The start-up 2 routine takes the larger of two components. The header names the tables of the first; those of the
second are all zero in the stock ROM, so they need no hook. If a tune fills them, the flex multiplier does not apply to them.
Checked offline: the port gate, and the stock routines run in an SH-2E emulator. With the fuel and timing hacks off
their results equal stock; with a changed multiplier only the named tables change. Not tested on an ECU.
With `DefaultTimingHackEnabled` on, the two MerpMod IAT tables replace the stock one, so set them first.
