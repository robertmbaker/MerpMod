# A2UG002T port notes

Reference: A2UI001L. Status: offline checks only, **not bench tested**. `SSM_B7_TARGET_VALIDATED` is 0.
The A8 extended read, B7 write, push v2 and `RAM_PERSIST` are on by default, on offline checks alone.
`SSM_EXTENDED_READ_OVERRIDE=0` and `SSM_B7_WRITE_OVERRIDE=0` leave out A8 and B7; the target header sets the other two.

"Lockstep" below means the A2UI001L function and the A2UG002T function have the same instructions
and differ only in literal addresses. "Votes" are matching code sites found by `tools/xmap.py`.

## Hooks
| Item | Address | Stock value | Evidence |
|---|---|---|---|
| Pull2D / Pull3D inject | 20B4-20DB / 2168-218F | code | 20AC-21BF identical bytes in both ROMs |
| Rev limit | 15398 | 37174 | called from the task list at 15166; body lockstep with 38884 |
| WGDC task | 14F24 | 17658 | called at 14D6E; lockstep with 1701C |
| POLF task | 153CC | 331E0 | called at 151B4; lockstep with 342D8 |
| POLF pull / table | 33430 / 3343C | 2160 / 8CBDC | existing header / new: loaded at 33294, lockstep with 3438C |
| Base timing task | 1548C | 3B6CE | called at 152D4; lockstep with 3CDDE (the embedded literal pool 3B82C-3B85F holds relocated addresses) |
| Memory reset | DCEC | FA30 | lockstep with FA60 |
| Reset limit | 12454 | FFFFBFBB | see RAM below |
| MAF | 842C | 20AC | lockstep with 8400 |
| Other pull, table and FBKC hooks | header | header | xmap slot match equals the existing header; gate checks old values |

## SSM A8 / B7
| Item | Value | Evidence (disassembly, and xmap votes) |
|---|---|---|
| A8 slot / handler | 7B1EC / 7ACC4 | dispatch table record A8 |
| B7 slot / handler | 7B210 / 7AF10 | dispatch table record B7; handler lockstep with 8F3BC |
| Receive, queue, reject, finish | 7D7FA, 7D796, 79CC0, 7D266 | literals of 7ACC4; votes 14, 34, 13, 10 |
| Getters / trailer | 59A50 / 7B2C0 | literals of 7ACC4; votes 3, 17 |
| ID limit | 350 | `mov.w` at 7AD54, `cmp/hs` at 7AD6A |
| Scratch | FFFF9EF8-FFFFA04B | count word 9EF8, request 9EFA, reply 9FF7 + 85 bytes; next stock object at A04C |
| TX count word | FFFFA050 | stock B8 handler: address loaded at 7B010, reply length 2 stored at 7B012, read back at 7B02E |

## Push signals
| Id | Name | A2UI001L | A2UG002T | Type | Logger xml, ECU 4B52584207 | Votes | Access type, first write |
|---|---|---|---|---|---|---|---|
| 2 | Manifold Relative Pressure (4-byte) | FF690C | FF6974 | F32 | E113 | 6 of 6 | F 225E0 |
| 3 | Throttle Plate Opening Angle (4-byte) | FF69B0 | FF6A18 | F32 | - | 14 of 20 | F 2487C |
| 6 | Gear (Calculated) | FF6EAD | FF6F09 | U8 | E59 | 2 of 3 | b - |
| 9 | IAM (4-byte) | FF2F5C | FF2C30 | F32 | E31 | 17 of 18 | F - |
| 10 | Engine Load (4-Byte) | FF6AD4 | FF6B30 | F32 | E32 | 58 of 66 | F 25A70 |
| 11 | Turbo Dynamics Integral (4-byte) | FF63CC | FF6434 | F32 | E34 | 3 of 3 | F 180B4 |
| 12 | Boost Error | FF63C0 | FF6428 | F32 | E35 | 2 of 2 | F - |
| 13 | Target Boost (4-byte) | FF63C4 | FF642C | F32 | E36 | 5 of 5 | F 178F8 |
| 14 | Turbo Dynamics Proportional (4-byte) | FF63C8 | FF6430 | F32 | E37 | 4 of 4 | F 17AD4 |
| 15 | Feedback Knock Correction (4-byte) | FF7EA0 | FF7C40 | F32 | E39 | 8 of 8 | F 3DE38 |
| 16 | Knock Correction Advance (IAM only) | FF7F04 | FF7CA4 | F32 | E40 | 5 of 6 | F 3F3A4 |
| 17 | Fine Learning Knock Correction (4-byte) | FF7F24 | FF7CC4 | F32 | E41 | 6 of 9 | F 3FC64 |
| 18 | Knock Correction Advance (4-byte) | FF7E9C | FF7C3C | F32 | E43 | 4 of 4 | F 3DD88 |
| 19 | Fuel Injector #1 Latency (4-byte) | FF7BB0 | FF7950 | F32 | E50 | 5 of 5 | F 39110 |
| 20 | Manifold Absolute Pressure (4-byte) | FF6908 | FF6970 | F32 | E51/E52 | 31 of 41 | F 22620 |
| 21 | Ignition Base Timing | FF7CEC | FF7A8C | F32 | E53 | 4 of 5 | F 3B826 |
| 22 | Tip-in Throttle | FF69B8 | FF6A20 | F32 | E54 | 3 of 3 | F 24A04 |
| 23 | Tip-in Enrichment (Last Calculated) | FF7A78 | FF781C | F32 | E55 | 1 of 1 | F 3624C |
| 24 | Requested Torque | FF81AC | FF7F4C | F32 | E56 | 8 of 8 | F/l BD7A8 |
| 25 | Target Throttle Plate Position | FF8194 | FF7F34 | F32 | E57 | 5 of 6 | F/l BD70C |
| 26 | Fuel Injector #1 Pulse Width (4-byte) | FF7B9C | FF793C | F32 | E60 | 5 of 5 | F - |
| 27 | Primary Wastegate Duty Maximum* (4-byte) | FF63E8 | FF6450 | F32 | E70/E77 | 4 of 4 | F 17F08 |
| 28 | A/F Correction #1 (4-byte) | FF74D8 | FF72BC | F32 | E81 | 9 of 13 | F 2F754 |
| 29 | A/F Learning #1 (2-byte) | FF6ECC | FF6F28 | U16 | E83 | 1 of 1 | w 29998 |
| 30 | A/F Sensor #1 (4-byte) | FF6C0C | FF6C68 | F32 | E91 | 14 of 20 | F 27022 |
| 31 | Knock Sum | FF7E78 | FF7C18 | U8 | E114 | 1 of 1 | b - |
| 32 | Knock Correction Advance Max Primary | FF7EFC | FF7C9C | F32 | E118 | 8 of 9 | F 3F42E |
| 33 | Target Boost Relative (4-byte) | FF640C | FF6474 | F32 | E120 | 2 of 2 | F 17968 |
| 34 | Closed Loop Fueling Target (4-byte) | FF74E8 | FF72CC | F32 | E121 | 15 of 18 | F 2F750 |

Ids 1 and 4: `pEngineSpeed` FFFF6D34 (217 votes) and `pCoolantTemp` FFFF5CB4 (12 votes), both equal to
the existing header. Ids 5, 7, 8 and 35-60 are `pRamVariables` members, checked against the linked
debug information by the gate. The `builtin_*` columns are copied unchanged, as the brief asks. Their
addresses (for example FF6A78, FF6B14) have not been shown to be right for this ROM.

**Id 3 differs from the logger xml.** The xml (E38) and the old header give FF6A10. In this ROM 24890
reads 6A10 and 2487C-2489A stores it to 6A18, or stores a fixed 6.0 when either of two fault checks
is set. The A2UI001L address (FF69B0) is that second, final value: 14 votes, and 29AA4 builds the
logger's own 2-byte throttle value (E93, FF6F4C) from 6A18. `pThrottlePlate` and id 3 therefore use
6A18. The two are equal when there is no sensor fault.

## Other header values
| Item | Value | Evidence |
|---|---|---|
| pIntakeChargeTemp | FFFF6AB0 | 35 votes; written at 24F34 |
| pEngineCoolantTemperature | FFFF6AA4 | 157 votes; written at 24E78 |
| pDeltaMap | FFFF6964 | 2 votes; producer at 22550 lockstep with 221A0 |
| pWgdc4 | FFFF6420 | 5 votes; written at 17690 |
| pSSMResetByte | FFFF2E7E | 5 votes; reader at 12A00 lockstep |
| pTGVLeft/RightVoltage | FFFF5C0E / FFFF5C10 | same SSM parameter getters (34, 33) in both ROMs |
| tStartupEnrich2_1B / 2_2A | 8C388 / 8C374 | the old header had these two swapped; order from 2E898, lockstep with 2F8B0. |

Switches follow A2UI001L. `SPARK_HACKS` is 0 and its hook points were not located. The CEL hook stays disabled in Metadata.c.

## CAN mailboxes 29/30 and IDs 642/643
- The mailbox setup function is D39C (A2UI001L: D3CC). It has two callers, F6F6 and 18358.
- Their tables (16-byte records, mailbox number at byte 5) are 12618 (1 record, mailbox 0) and 58E88
  (17 records, mailboxes 1-16). IDs: FFFFE, 410-412, 420-422, 501, 512-514, 600, 601, 620, 7DF, 7E0,
  7E8. A2UI001L has the same list plus 515 and 520 in mailboxes 17 and 18.
- HCAN0 registers are reached through 16-bit literals. Every such literal in code is in 1C4-1A24, 4DD8, 50CE-5184, 6474-653C,
  D3xx-D9xx and FD0C-10218. Against A2UI001L these blocks have no byte differences except relocated
  pointers, one relocated calibration pointer (FCF8) and data words at FF8/FFC. Other scan hits (13536, 1C352, 51596 and similar)
  are literal-pool data, not instructions.
- Mailboxes 19-28 are used by the shared CustomCan tables, unchanged from A2UI001L.
- 00000642 and 00000643 do not occur as aligned words.

## RAM hole FFFFA570-FFFFBEFF
- The last stock object is the byte at A530 (6 uses, all byte wide). A2UI001L: AD38.
- No `mov.w` literal in A531-BEFF is used as a pointer. Accesses computed at run time cannot be excluded.

| Gate entry | Explanation |
|---|---|
| FFFFA5A5 | unaligned overlap at 7F97E: padding, then the constant A5A5A5A5 at 7F980 |
| FFFFAAAA | CPU self-test at 12838, used as a multiply operand (`mulu.w`) |
| FFFFB4E0 | boot receive queue, bootloader only (588, 5D0); code 400-1FF7 is byte-identical to A2UI001L |
| FFFFBE99 | unaligned overlap in calibration data at D1DC6 and D1E16; same words exist in A2UI001L |

- Static variables end at A6EB, below B4E0 (linker ASSERT).
- Boot stack: starts at BFA0. The low mark BF20 was measured on A2UI001L, not here.
- Reset limit word 12454 is named only by FAC8 and FC30. FA30 uses it for the RAM check and one call
  with limit + 1; FAE4 uses it for the length of the DMA RAM clear. With the hook both stop at A56F.

## Flash
| Section | Range | Limit |
|---|---|---|
| Push v2 | BF400-BFC7F | C0000 |
| A8 reader | D7500-D76BF | D7900 |
| ROM hole | E1000-EEC3C | FF9E0 |
| B7 writer | FF9E0-FFAF3 | FFAF8 |

All are blank FF in stock and none is named by a stock literal load.

"REVIEW stock words" from the gate, at 28A48, 28FD4, 2AFDC, 2E240, 38DFC, 4ABA4, 4AFF8, 724C4 and
746D4: each is `rts` (000B) followed by an `fmov.s` store in the delay slot (F44A, F53A, F55A, F63A,
F64A). All were read in the disassembly and no `mov.l` loads them as data.

## Unresolved
- Nothing has run on an ECU.
- Application stack depth and run-time computed RAM accesses are not proven.
- The logger xml and id 3 disagree, as described above.

## Flex fuel (2026-12-27)

`E85_HACKS` is 1. Hooked: injector scalar, tip-in, cranking, start-up 1 to 3 and Timing Compensation A (IAT).
`hPull2DIntakeTempCompensation` 0x3BABC is new: the only lookup of "Timing Compensation A (IAT)", called at 0x3BA8A.
Checked offline: the port gate, and the stock routines run in an SH-2E emulator. With the fuel and timing hacks off
their results equal stock; with a changed multiplier only the named tables change. Not tested on an ECU.
With `DefaultTimingHackEnabled` on, the two MerpMod IAT tables replace the stock one, so set them first.
