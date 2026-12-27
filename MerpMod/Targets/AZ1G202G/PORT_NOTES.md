# AZ1G202G port notes: A8 extended read, B7 RAM write, dynamic push v2

**Not bench tested.** The port gate passes; everything here is offline analysis. Do not flash this on the
strength of these notes alone.

Base ROM: factory dump `AZ1G202G.bin`, SHA-256
`7ab946705e85525d60aee54c410153d8e86caea63040dc7c18de5b3873091e82`, ECU ID 5A42784207.
References: AZ1G101N, AZ1J500G and AZ1G301F. "xmap" means matching code sites voted for the address from those
ROMs. "Lockstep" means the AZ1G101N function and this one were walked together and only relocated literals differed.

## Do not use the older AZ1G202G file

`SubaruRoms/OEM/AZ1G202G.bin` is a tuned file. Compared with the factory dump it has a rewritten A8 handler
(0x790B6-0x79167), zeroed 0.5 closed loop limits (0x2E138, 0x2FAE0), a 100 % instead of 90 % wastegate clamp
(0x14624), changed constants at 0x13C7C, 0x1FFAC, 0x43450, 0x8416C and 0x8708C, cleared flag bytes at
0x7949C-0x79522, and many changed calibration tables. The gate pins the factory dump. The earlier packages were built on
the tuned file; every address taken from them was checked again on the factory dump and none had moved.

## Transmission: manual

`HB 6MT` in the version text at 0x2000, MT in the definitions, and calibration byte 0xC27E9 = 0x55, read at 0x223FE
(AZ1G101N, an automatic, has 0xAA in the matching byte). So `AUTO_TRANS 0`, and `sRevLimEnd` = 0x34B68 is the true end of the
stock limiter (0x34B28-0x34B67, disassembled). Linked `RevLimDeleteHooked` = 0x00034B68.

## Header changes

| Name | Value | Evidence |
|---|---|---|
| pThrottlePlate | 0xFFFF64CC (was 64C4) | 64C4 is the raw value. 0x1F286 copies it to 64CC, or a fallback after a sensor fault (lockstep). xmap from the three references: x11, x14, x14 |
| pIntakeChargeTemp | 0xFFFF654C (was missing) | xmap x43-45; target boost code 0x14034 |
| pEngineCoolantTemperature | 0xFFFF6540 (was missing, so SpeedDensity.c did not compile) | xmap x165-175; same code. This is the processed value; pCoolantTemp 413C is the raw sensor value |
| pRamHoleEnd | 0xFFFFBEFF (was BF4F) | the boot stack reaches BF24 |
| pSSMResetByte | 0xFFFF2FB6 (already corrected on `ports`) | stock writes 0xAA55 at 0x5213E and 0x4055 at 0x52162, tests it at 0x286F6. 2D8E is never referenced |
| Feature switches, SSM_B7_* block | added | see below |

There never was an `AZ1G202GConfig.h` here; the header already held those options.

## Checks of the rest of the old header

- Addresses: xmap agrees for all values it can match. Lockstep settles sWgdc 0x13E80, sBaseTiming 0x38B98 (start of the function), sPolf,
  sMafCalc, sCelTrigger 0x7CA94, the rev limiter, the reset code and the pull functions.
- Hook slots hold their expected stock values; the gate checks each one that is patched. hInjectorScaling 0x2B054
  holds 0xC78A8 and hCelSignal 0x7CB6C holds FFFF9B3A.
- Pull2D 0xBE80C-0xBE834 and Pull3D 0xBE8C0-0xBE8E4: same code as AZ1G101N 0x40 higher.
- pTGVRight 403E and pTGVLeft 404A: SSM parameters 0x33 and 0x34 read 4028 + 22 and 4028 + 34.
- Resume, coast, brake, clutch and defog flags: SSM switch getter 0x53432, lockstep with AZ1G101N.
- pMassAirFlow, pEngineLoad, pInjectorPulseWidth, pInjectorLatency, pReqTorque, pCurrentGear: xmap and logger xml.
- pFbkc1 and pIam1: not matched by xmap, not used by MerpMod code.
- EXPECTED_MAF_SENSOR and EXPECTED_MAF_SD are used by unit tests only and were not checked.

Hooked tables, all loaded by stock code and named in the ECUFlash definition (AZ1G202G or its parent AZ1G201G), no 2x2 dummies:

| Table | Descriptor, slot | Size and name in the definition |
|---|---|---|
| Target boost | 86C50, 14130 | 14x14 Target Boost |
| Wastegate | 86C34, 145F4 / 86C18, 14614 | 11x10 Initial / Max Wastegate Duty |
| Open loop fuel | 89024, 2FD9C / 89078, 2FDB4 / 89094, 2FDB8 | 19x18 KCA Alternate Mode / Additive B Low / Additive B High |
| Base timing | 89BA0, 38E34 / 89BBC, 38E40 | 19x18 Primary Cruise / Primary Non-Cruise |
| Base timing | 89BD8, 38E3C / 89BF4, 38E44 | 19x18 Reference Cruise / Reference Non-Cruise |

The tip-in, cranking, start-up, front O2, IAT and AVCS tables in the header were checked the same way; all are named.
AVCS and spark hacks are off. The CEL hook stays disabled in Metadata.c.

## A8 and B7

A8 is `ecuhacks/SsmExtendedRead.c`, as in the other ports.

| Item | Value | Evidence |
|---|---|---|
| Dispatch slots A8 / B7 | 0x7A5F8 / 0x7A61C | stock table, gate |
| Stock handlers A8 / B7 | 0x790A0 / 0x792DC | slot contents, gate; lockstep |
| Receive, queue, reject, finish | 0x7BA82, 0x7BA1E, 0x7767E, 0x7B4EE | A8 handler literals, gate; xmap |
| Getters, trailer | 0x5A870, 0x7A538 | A8 handler literals, gate |
| Parameter ID limit | 0x350 | word at 0x791CE, compared at 0x79144 |
| A8 scratch | 0xFFFFA1F0-0xFFFFA343 | stock buffers; reply at A2EF |
| B7 TX count | 0xFFFFA344 | stock store at 0x79236 |
| B7 window | 0xFFA9B4-0xFFBEFF | linked registry to hole end, gate |

## Push signals

Same ids, names and scales as the earlier AZ1G202G catalog. Nothing was substituted. One address differs:

- **id 3 (throttle)** now uses 64CC, the final value, as in the other ports. The earlier catalog and the logger xml use
  the raw 64C4. The two differ only when the stock code detects a sensor fault. The catalog key therefore changed from F583A24B to BB7B365F.

The logger xml for 5A42784207 names every other stock address (ids 1 and 4 are standard parameters 0E and 08). Second source:

| Ids | Address (0xFFFF....) | Second source |
|---|---|---|
| 2, 6, 9, 10, 15, 19, 20, 24, 26 | 6400, 69FD, 2D34, 65D4, 7C40, 6F44, 63FC, 7FA4, 783C | header; xmap |
| 13, 16, 17, 18, 21, 22, 23, 25, 27, 28, 30, 32, 34 | 5EEC, 7CB0, 7CDC, 7C3C, 7988, 64D4, 76DC, 7F9C, 5F08, 7210, 6730, 7CA8, 72F8 | xmap from AZ1G101N |
| 11, 14 | 5EF4, 5EF0 | 0x141DC, lockstep: base 5F5C - 0x68 and - 0x6C |
| 12 | 5EE4 | 0x141CC, lockstep: 5EEC - 8 |
| 33 | 5EE8 | 0x140AA: 5F44 - 0x5C |
| 29 (U16) | 6A2E | 0x23E58: `mov.w r0,@(30,gbr)`, gbr = 6A10 |
| 31, 61, 62, 63 (U8) | 7BFD, 7BFE, 7BFF, 7C00 | pointer table 0x5A50C (order 1, 3, 2, 4), used at 0x3C1D8 |

Id 26: 783C is the pulse width without latency (782C has it added, 0x367F4). MerpMod adds the latency itself.
The gate's "logger xml only: 11 12 14 29 33" are the base + offset signals above.

## Mailboxes 19-30 and IDs 0x642/0x643: free

- Setup 0x5D0C has two callers. 0xFA4C passes one entry at 0x11B34 (mailbox 0). 0x148CA passes the 19 entries at 0x59D50:
  mailboxes 1-18 only, IDs 410, 411, 412, 420, 421, 422, 501, 512-515, 520, 600, 601, 620, 7DF, 7E0, 7E8.
- 0x642 and 0x643 are in neither table. Raw 0x0643 occurs once, in calibration data at 0xD37CC.
- Init 0xB354 clears mailboxes 1-31, including their acceptance masks, and leaves them inactive. CAN driver code matches AZ1G101N.
- Unproven: whether another module on the car uses 0x642/0x643.

## RAM hole 0xFFFFA840-0xFFFFBEFF

- Highest stock application object: byte flag at 0xFFFFA820 (users 0x7801C-0x780DC, 0x7D842, 0x7D89E). Static end A9BC.
- Stock words inside the hole listed by the gate: `FFFFB4E0`, boot receive queue, bootloader only, accepted;
  `FFFFAAAA` (word 0x4FCB8), operand of a multiply self test, not an address.
- Boot code 0-0x1FFF equals AZ1G101N except the counters at 0xFF8. Boot stack 0x78 below BFA0, loader stack 0x58 below BF7C.
- Reset limit word 0x11C58 has three readers (literals 0x10384, 0x10508, 0x1070C). Patched to 0xFFFFA83F.

## ROM placement

A8 0xD7500-0xD76BF, B7 0xD7900-0xD7A13, push 0xDB000-0xDB893 (blank run 0xD74C0-0xDC5FF); ROM hole
0xE1400-0xEF058 (blank run 0xDF804-0xFFAF7). The gate printed no "REVIEW stock words" entry.
Linker ASSERTs guard sizes, order and limits.

## Default build

The A8 extended read, B7 write, push v2 and `RAM_PERSIST` are on by default, on offline checks alone.
`SSM_EXTENDED_READ_OVERRIDE=0` and `SSM_B7_WRITE_OVERRIDE=0` leave out A8 and B7; the target header sets the other two.

## Unresolved

- Bus traffic on 0x642/0x643, timing load and RAM ownership need a bench.

## Flex fuel (2026-12-27)

`E85_HACKS` is 1. Hooked: injector scalar, tip-in, cranking, start-up 1 to 3 and Timing Compensation A (IAT).
The start-up 2 routine takes the larger of two components. The header names the tables of the first; those of the
second are all zero in the stock ROM, so they need no hook. If a tune fills them, the flex multiplier does not apply to them.
Checked offline: the port gate, and the stock routines run in an SH-2E emulator. With the fuel and timing hacks off
their results equal stock; with a changed multiplier only the named tables change. Not tested on an ECU.
With `DefaultTimingHackEnabled` on, the two MerpMod IAT tables replace the stock one, so set them first.
