# AZ1E400C port notes: A8 extended read, B7 RAM write, dynamic push v2

**Not bench tested.** The port gate passes; everything here is offline analysis. Do not flash this on the
strength of these notes alone.

Stock ROM SHA-256 `c2fdebbd1f2015c194d8c0afe1937acf22a124ac717adb62c45fb73146da31f5`, ECU ID 5152584007.
Reference for addresses: AZ1G202G. Reference for shape: AZ1G101N and AZ1J500G. "xmap xN" means N matching
code sites voted for the address. "Lockstep" means the function was walked together with AZ1G101N and only
literals differ.

**Manual transmission.** Calibration byte 0xC265B is 0x55, so 0x22576-0x22592 sets the manual flag. SSM parameter
0x61 bit 6 is the inverse of flag 0xFFFF67A4 (0x22914). The matching byte is 0xAA on the automatic AZ1G101N
(0xC2B9F) and 0x55 on AZ1J500G. ECUFlash also says MT. `AUTO_TRANS 0`; the MerpMod rev limiter is used.

## Substituted and missing push signals (read first)

This ROM has **no per-cylinder knock sums**. The catalog has 60 ids, not the 63 of the other AZ1 ports.

- Proof: the reference counts knock through a table of four pointers (AZ1G101N 0x59228, used at 0x3C914). The
  same constant block here (0x58340-0x5837C) goes straight from the descriptors to CD9E4, with no pointers.
  The logger xml has no knock sum (E165-E168) for this ECU.
- **Ids 61-63 are left out.** They are the end of the list.
- **Id 31 is a substitute**: ids must be consecutive. It carries the 1-byte IAM (FF6A53, x 0.0625) and its name says
  so. Anything that treats id 31 as a knock count by number is wrong here.
- Better candidate, **not used**: the same routine keeps one counter for all cylinders in byte FFFF7BD9 (0x3C346-0x3C36C,
  gbr FFFF7B30 + 169). It steps on each new knock event and returns to 0 at 35. It has only this one source, no
  literal and no logger entry, so the gate would reject it.

## Gate status

`PORT GATE PASSED`, every check. Items the gate asks to review:

| Item | Explanation |
|---|---|
| "ids known by logger xml only: 11 12 14 29 31 33" | Stock reaches these as base + displacement, so no literal exists. The producer code is the second source, see "Push signals" |
| Stock words in RAM hole: FFFFAAAA, FFFFB4E0 | see "RAM hole" |

## Corrected or added header values

| Name | Value | Evidence |
|---|---|---|
| pInjectorPulseWidth | FFFF7834 (was 7824) | logger E60; xmap from three references. 7824 is a second pulse width written beside it at 0x36BB2 and read by SSM parameter 0x21 |
| pEngineLoad | FFFF65F8 (was 79E0) | xmap x53-56 from three references; load input of the timing (0x38E82) and POLF (0x2FE18) functions. **Logger E32 names 79E0 and is wrong for this ECU**: 0x385A4 adds 79E0 up with ignition timing terms |
| pThrottlePlate | FFFF64F0 (was 64E8) | final value: 0x1F556-0x1F56A stores 64E8, or 6.0 on a fault, in 64F0. xmap x14 from AZ1G101N, x11 from AZ1J500G. Logger E38 and AZ1G202G name the raw value |
| pSSMResetByte | FFFF2F92 | xmap x8 |
| pIntakeChargeTemp, pEngineCoolantTemperature | FFFF6570, FFFF6564 | xmap x45, x171; read by the target boost code |
| hPull2DIntakeTempCompensation, tIntakeTempCompensation | 0x39290, 0x8655C | xmap; ECUFlash "Timing Compensation A (IAT)" |
| Pull2D / Pull3D inject | 0xBE76C-0xBE794, 0xBE820-0xBE844 | bytes identical to AZ1G101N + 0xE0 |
| pRamHoleEnd | FFFFBEFF (was BF70) | boot stack, see RAM hole |

TGV voltages 404A / 403E: SSM parameters 0x34 / 0x33. pSiDrive 6162: parameter 0x16A. Clutch, cruise and brake flags:
parameter 0x121. All other legacy values were kept after xmap or lockstep agreed. The rev limit block (0x34E88-0x34EC8),
WGDC, MAF, memory reset, base timing and CEL routines are lockstep with AZ1G101N. The gate proves every guard value
that is patched. The CEL hook stays disabled in Metadata.c. AVCS hacks are off and their addresses are omitted.
`AZ1E400CConfig.h` was merged into the header and removed.

## Hooked tables (dead-hook check, `helpers/tables.py`)

Every slot is loaded by stock code and points at a full-size table; no dummy.

| Hook slot | Descriptor | Size, data | ECUFlash name |
|---|---|---|---|
| 0x14214 | 0x83C68 | 11x15, C0ED4 | Target Boost |
| 0x146EC | 0x83C4C | 15x13, C0CE4 | Initial Wastegate Duty |
| 0x1470C | 0x83C30 | 15x13, C0AEC | Max Wastegate Duty |
| 0x30050 | 0x85FE8 | 15x18, CAF4C | Primary Open Loop Fueling |
| 0x30058, 0x3005C | 0x86020, 0x8603C | 15x18, CB274 / CB408 | not in the definition |
| 0x39174, 0x39180 | 0x86C74, 0x86C90 | 15x18, CF9E4 / CFB78 | Base Timing Primary Cruise / Non-Cruise |
| 0x3917C, 0x39184 | 0x86CAC, 0x86CC8 | 15x18, CFD0C / CFEA0 | Base Timing Reference Cruise / Non-Cruise |

Fueling: byte 0xCD7CD is 0, so stock uses 85FE8 while IAM is at least 0.35. **Below that it uses the failsafe table 86004
(slot 0x3004C), which is not hooked**, as in the legacy header. 86020 and 8603C apply only when that byte is not 0.

## A8 and B7

| Item | Value | Evidence |
|---|---|---|
| Dispatch slots A8 / B7 | 0x7765C / 0x77680 | stock table, gate |
| Stock handlers A8 / B7 | 0x760B0 / 0x762EC | slot contents; lockstep |
| Receive, queue, reject, finish | 0x78ADE, 0x78A7A, 0x7468E, 0x7854A | handler literals, xmap, gate |
| Getters, trailer | 0x586AC, 0x7759C | handler literals, xmap, gate |
| Parameter ID limit | 0x350 | word at 0x761DE compared at 0x76154 |
| A8 scratch | FFFF9FB4-FFFFA107 | stock buffers; reply at A0B3 |
| B7 TX count | FFFFA108 | stored at 0x76246, read at 0x7626A |
| B7 window | FFA784-FFBEFF | linked registry to hole end, gate |

## Push signals

Names, scales and units are copied from AZ1G202G except id 31. Logger means `logger_STD_EN_v290.xml`, ECU 5152584007.

| Ids | Address (0xFFFF....) | Sources |
|---|---|---|
| 1, 4 | parameters 00000E, 000008 | header 6814, 413C |
| 2, 6, 9, 15, 19, 20, 24, 26 | 6424, 6A01, 2D10, 7C18, 6F48, 6420, 7F58, 7834 | logger; xmap |
| 3, 10 | 64F0, 65F8 | xmap and producer code; **logger differs**, see above |
| 13, 16, 17, 18, 21, 22, 23, 25 | 5EEC, 7C7C, 7C9C, 7C14, 7980, 64F8, 76D4, 7F50 | logger; xmap |
| 27, 28, 30, 32, 34 | 5F08, 7214, 6734, 7C74, 72FC | logger; xmap |
| 11 | 5EF4 | logger; 0x1437A and 0x143CA store the clamped sum at 5F5C - 0x68, fed by the Turbo Dynamics Integral tables |
| 14 | 5EF0 | logger; 0x14340 stores Turbo Dynamics Proportional x IAT compensation at 5F5C - 0x6C |
| 12 | 5EE4 | logger; 0x142B0 stores target boost 5EEC minus MAP 6420 at 5EEC - 8 |
| 33 | 5EE8 | logger; 0x14184 stores target boost minus 6A6C at 5F44 - 0x5C |
| 29 (U16) | 6A32 | logger; 0x24018 packs 7394 with `mov.w r0,@(30,gbr)`, gbr = 6A14 |
| 31 (U8, substitute) | 6A53 | logger E96; 0x240C6 packs IAM 2D10 with `mov.b r0,@(63,gbr)` |

MerpMod signals: the gate matches each address with the linked structure.

The `builtin_*` columns are copied unchanged, as the brief asks. Their addresses are not shown to be right for this ROM.

## Mailboxes 19-30 and IDs 0x642/0x643: free

- CAN driver code (0x5BB8-0x6500, 0xAE00-0xB500, 0xF600-0xF900, 0x11200-0x117A0, loader 0x1720-0x1960) equals
  AZ1G202G except for relocated pointers.
- 0x5D0C sets up mailboxes. 0xFA4C passes one entry at 0x11B34 (mailbox 0). 0x149C6 passes 19 entries at 0x57BBC, which use
  mailboxes 1-18 only: IDs 410, 411, 412, 420, 421, 422, 501, 512-515, 520, 600, 601, 620, 7DF, 7E0, 7E8.
- 0x642 and 0x643 are in neither table, and no aligned word holds them. No stock constant points at mailboxes 29/30.
- The shared mailbox defaults (19-28) are therefore kept.
- Unproven: whether another module on the car uses 0x642/0x643.

## RAM hole FFFFA610-FFFFBEFF

- Highest stock application object: byte FFFFA5E4 (0x7502C, 0x7A89E). AZ1G101N has the same byte at A664 and the same
  0x2C gap. Linked `_pRamVariables` = FFFFA614, static end A78B.
- `FFFFB4E0` (word 0x594): boot receive queue, bootloader only. Static RAM ends below it (ASSERT).
- `FFFFAAAA` (word 0x4F554): operand of a multiply self test, not an address.
- Boot code 0x400-0xD00 is lockstep with AZ1G101N, so the same stack bound applies: down to about BF24, above BEFF.
- Reset limit word 0x11C58 = FFFFBF9F. Its address is loaded at 0x102A8 and 0x10316 (RAM test), 0x10406 (DMA clear)
  and 0x106B0 (error classification). Patched to FFFFA60F, all leave the hole alone, as on the references.

## ROM placement

| Section | Range | Blank run it sits in |
|---|---|---|
| A8 | 0xD7500-0xD76BF | 0xD50F4-0xDC5FF |
| B7 | 0xD7900-0xD7A13 | same |
| Push v2 | 0xDB000-0xDB87F | same (limit 0xDC600) |
| ROM hole | 0xE2000-0xEFC40 | 0xDF804-0xFFAF7 |

The gate printed no "REVIEW stock words" entry. Linker ASSERTs guard sizes, order and limits.

## Default build

The A8 extended read, B7 write, push v2 and `RAM_PERSIST` are on by default, on offline checks alone.
`SSM_EXTENDED_READ_OVERRIDE=0` and `SSM_B7_WRITE_OVERRIDE=0` leave out A8 and B7; the target header sets the other two.

## Unresolved

- Bus traffic on 0x642/0x643, timing load and RAM ownership need a bench.
- Id 31: choose between the IAM substitute and the single counter FFFF7BD9.

## Flex fuel (2026-12-27)

`E85_HACKS` is 1. Hooked: injector scalar, tip-in, cranking, start-up 1 to 3 and Timing Compensation A (IAT).
The start-up 2 routine takes the larger of two components. The header names the tables of the first; those of the
second are all zero in the stock ROM, so they need no hook. If a tune fills them, the flex multiplier does not apply to them.
Checked offline: the port gate, and the stock routines run in an SH-2E emulator. With the fuel and timing hacks off
their results equal stock; with a changed multiplier only the named tables change. Not tested on an ECU.
With `DefaultTimingHackEnabled` on, the two MerpMod IAT tables replace the stock one, so set them first.
