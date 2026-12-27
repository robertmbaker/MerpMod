# A8DK100H port notes

Status: offline checks only, **not bench tested**. `SSM_B7_TARGET_VALIDATED` is 0.
The A8 extended read is on by default (`SSM_EXTENDED_READ_OVERRIDE=0` leaves it out). B7 write, push v2 and
`RAM_PERSIST` need `SSM_PORT_TEST_BUILD=1`; without it their code, hooks and records are absent.

References: A2UI001L for SSM, CAN and boot code; A8DH200V for application code (nearer relative).
"Lockstep" means both functions have the same instructions and differ only in literal addresses. "Votes"
are matching code sites found by `tools/xmap.py`. "ECUFlash" means the A8DK100H definition names the
data address held in the stock table descriptor.

## Automatic transmission (read first)
- This ROM is an **automatic**. The code at 25CB8 reads the calibration byte C22B8: AA clears FF6ADC bit 0
  and FF6ADE bit 0, 55 sets both, any other value follows an input pin. The byte is AA. SSM parameter 61
  bit 6 (AT Vehicle ID) is reported when FF6ADC bit 0 is 0. ECUFlash also lists AT.
- 260B6 returns FF6ADE bit 0. The boost and wastegate code uses it to choose between two table sets.
  The set for 1 (manual) holds 2x2 dummies in this ROM. **Copying the hook positions from A8DH200V, which
  has its live tables in the manual set, gives hooks that pass the old-value check but never act.**
  The hooks here are on the automatic set.
- `AUTO_TRANS` is 1 (legacy build: 0). The shared `RevLimCode()` then never sets the fuel cut, so
  `sRevLimEnd` equals `sRevLimStart` and the whole stock limiter still runs. The MerpMod rev limit,
  launch cut and flat-foot shift do nothing. Holding the brake at low speed with throttle sets the launch flag;
  its only effect is on timing, and `DefaultLCTimingMode` is disabled.

## Hooks
| Item | Address | Stock value | Evidence |
|---|---|---|---|
| Pull2D / Pull3D inject | 20B4-20DB / 2168-218F | code | 20AC-21BF identical bytes to A2UI001L |
| Rev limit | 151A0 | 33DA0 | task list position; lockstep with A8DH200V 30D10 |
| WGDC task | 14D5C | 180F8 | task list position; lockstep with 16BD8 |
| POLF task | 151CC | 308C4 | task list position; lockstep with 2D974 |
| Base timing task | 1528C | 37DCE | task list position; code lockstep with 3427A (only its embedded literal pool differs) |
| Memory reset | DD28 | FA6C | lockstep with FB54 and with A2UI001L FA60 |
| Reset limit | 12490 | FFFFBFBB | see RAM below |
| MAF | 8468 | 20AC | 840C lockstep with 8160 |
| WGDC pull | 18A88 | 2160 | loaded at 1893C, used for all three-dimensional wastegate pulls |
| Initial WGDC table | 18A98 | 885CC | loaded at 18970; ECUFlash Initial Wastegate Duty (C0AD8), 8x8 |
| Max WGDC table | 18AE8 | 88604 | loaded at 18A10; ECUFlash Max Wastegate Duty (C0BB0), 8x8 |
| Target boost pull / table | 185E8 / 185F0 | 2160 / 88674 | loaded at 183EC / 183FC; ECUFlash Target Boost (C0CC4), 8x11 |
| POLF pull / table | 30AF8 / 30B04 | 2160 / 89ECC | loaded at 3093C / 30954; ECUFlash Primary Open Loop Fueling (C911C) |
| Timing pull / table | 37F38 / 37F3C | 2160 / 8A644 | loaded at 37E58 / 37E56; ECUFlash Base Timing (CB5D0) |
| FBKC retard | 3A6F8 / 3A6D8 | CAA78 / CAA7C | xmap slot match from A8DH200V; ECUFlash names CAA78 |

Boost and wastegate tables take throttle (FF6818) as X, so `TARGETBOOST_THROTTLEPLATE` is 1.
The failsafe POLF table 89F04 (slot 30B0C, used when IAM is below 0.35) is not hooked: same as on the references.
The cranking, startup, tip-in, front O2 and intake temperature tables were all matched to ECUFlash names. Their
hooks are used by `E85_HACKS`, see "Flex fuel".

## SSM A8 / B7
| Item | Value | Evidence |
|---|---|---|
| A8 slot / handler | 783E4 / 77B90 | dispatch record A8; no opcode difference to 8F170 |
| B7 slot / handler | 78408 / 77DDC | dispatch record B7; lockstep with 8F3BC |
| Receive, queue, reject, finish | 7A9F2, 7A98E, 76D28, 7A45E | literals of 77B90; same code as A2UI001L |
| Getters / trailer | 567EC / 784B8 | literals of 77B90 |
| ID limit | 350 | `mov.w` at 77C20, `cmp/hs` at 77C36 |
| Scratch | FFFF95F0-FFFF9743 | count word 95F0, request 95F2, reply 96EF + 85 bytes; next stock object at 9744 |
| TX count word | FFFF9748 | stock B8 handler 77E18 (lockstep with 8F3F8): length 2 stored at 77EDE, read back at 77EFA |

## Push signals
Access is from `helpers/uses.py`: r/w, then b (byte), w (word), F (float), l (long); three sites listed.

| Id | Name | Address | Type | Logger xml, ECU 4E52504007 | Votes from A8DH200V | Votes from A2UI001L | Access |
|---|---|---|---|---|---|---|---|
| 2 | Manifold Relative Pressure (4-byte) | FF6778 | F32 | E113 | 3 of 6 | 3 of 6 | rF x6 (15FE4,22E18,39D04); wF x1 (1FA80) |
| 3 | Throttle Plate Opening Angle (4-byte) | FF6818 | F32 | E38 | 15 of 18 | 6 of 20 | rF x17 (183B0,18888,1FE84); wF x1 (21D40) |
| 6 | Gear (Calculated) | FF6C19 | U8 | E59 | 4 of 9 | 0 of 3 | rb x8 (1AD4E,1AEF4,1AF50); other x1 (270BC) |
| 9 | IAM (4-byte) | FF2B0C | F32 | E31 | 16 of 17 | 8 of 18 | rF x12 (182D4,27774,308D8); other x6 (3B3D0,3B402,3B73A) |
| 10 | Engine Load (4-Byte) | FF6924 | F32 | E32 | 45 of 53 | 20 of 66 | rF x51 (17428,18DE0,1FA34); wF x2 (22ECC,22F44); other x1 (48BF2) |
| 11 | Turbo Dynamics Integral (4-byte) | FF6460 | F32 | E34 | 2 of 3 | 1 of 3 | rF x2 (1856C,273A4); wF x1 (18D00) |
| 12 | Boost Error | FF6454 | F32 | E35 | 2 of 2 | 0 of 2 | other x1 (18550); rF x1 (18570) |
| 13 | Target Boost (4-byte) | FF6458 | F32 | E36 | 5 of 6 | 1 of 5 | wF x2 (183DC,1845C); rF x4 (1854C,186A0,274DC) |
| 14 | Turbo Dynamics Proportional (4-byte) | FF645C | F32 | E37 | 2 of 3 | 1 of 4 | rF x2 (186E0,273B8); wF x1 (18CF4) |
| 15 | Feedback Knock Correction (4-byte) | FF7680 | F32 | E39 | 8 of 8 | 2 of 8 | rF x6 (275A0,37698,3A2C8); wF x2 (3A344,3A3E8) |
| 16 | Knock Correction Advance (IAM only) | FF76C4 | F32 | E40 | 5 of 5 | 3 of 6 | rF x4 (3769C,39DE4,3A2DA); wF x2 (3B4B4,3B5E0) |
| 17 | Fine Learning Knock Correction (4-byte) | FF76DC | F32 | E41 | 5 of 5 | 5 of 9 | other x2 (275CC,3BF6A); rF x4 (3A2DC,3B9CA,4E4A4); wF x1 (3BE3C) |
| 18 | Knock Correction Advance (4-byte) | FF767C | F32 | E43 | - | 2 of 4 | rF x3 (37704,37838,38CA0); wF x2 (3A298,3A2B8) |
| 19 | Fuel Injector #1 Latency (4-byte) | FF7400 | F32 | E50 | 5 of 5 | 3 of 5 | rF x4 (32FA0,3303C,35DCA); wF x1 (35D90) |
| 20 | Manifold Absolute Pressure (4-byte) | FF6774 | F32 | E51 | 20 of 28 | 9 of 41 | rF x28 (16EE4,18548,18DDC); wF x2 (1FA52,1FAC4) |
| 21 | Ignition Base Timing | FF7528 | F32 | E53 | 3 of 3 | 0 of 5 | rF x2 (3768A,662EC); wF x2 (37F9C,37FAE) |
| 22 | Tip-in Throttle | FF6820 | F32 | E54 | 3 of 4 | 1 of 3 | wF x1 (21E18); rF x3 (2289C,3288C,33028) |
| 23 | Tip-in Enrichment (Last Calculated) | FF7310 | F32 | E55 | 1 of 1 | 0 of 1 | wF x1 (33154) |
| 24 | Requested Torque | FF7974 | F32 | E56 | 4 of 6 | 0 of 8 | rl x1 (41E24); rF x5 (42238,47BF0,6D91C); wF x1 (BE8B2) |
| 25 | Target Throttle Plate Position | FF796C | F32 | E57 | 4 of 5 | 1 of 6 | rl x1 (41E30); rF x4 (6D924,8647C,BE1AC); wF x1 (BE6C4) |
| 26 | Fuel Injector #1 Pulse Width (4-byte) | FF73EC | F32 | E60 | 3 of 4 | 4 of 5 | other x1 (35D88); rF x3 (35DC8,3D848,4E448) |
| 27 | Primary Wastegate Duty Maximum (4-byte) | FF647C | F32 | E77 | 2 of 4 | 1 of 4 | rF x3 (187A0,18D18,2738C); wF x1 (18B34) |
| 28 | A/F Correction #1 (4-byte) | FF6F2C | F32 | E81 | 12 of 13 | 3 of 13 | rF x8 (273DC,2B79A,2D5A6); wF x2 (2CB38,2D4EC); other x3 (2D62C,2D86C,2DA88) |
| 29 | A/F Learning #1 (2-byte) | FF6C34 | U16 | E83 | 1 of 1 | 1 of 1 | ww x1 (2740C) |
| 30 | A/F Sensor #1 (4-byte) | FF6A84 | F32 | E91 | 9 of 11 | 6 of 20 | wF x2 (24C14,24FC0); rF x11 (274EC,2C790,32774) |
| 31 | Knock Sum | FF7658 | U8 | E114 | 1 of 1 | 1 of 1 | rb x1 (39FD6) |
| 32 | Knock Correction Advance Max Primary | FF76BC | F32 | - | - | 2 of 9 | rF x7 (38CA4,39DEA,3A8F0); wF x1 (3B588) |
| 33 | Atmospheric Pressure (substitute, see below) | FF8354 | F32 | - | - | - | rF x3 (4E464,4E478,86B42); other x2 (4E546,55C6A) |
| 34 | Closed Loop Fueling Target (4-byte) | FF6F74 | F32 | E121 | 15 of 17 | 9 of 18 | rF x16 (24D60,2751C,2D67C); wF x1 (2CB34); other x1 (2EA12) |

Ids 1 and 4: `pEngineSpeed` FFFF6B10 (SSM getter 0E) and `pCoolantTemp` FFFF5CB4. Ids 5, 7, 8 and 35-60
are `pRamVariables` members, checked against the linked debug information by the gate. The `builtin_*`
columns are copied unchanged, as the brief asks. Their addresses have not been shown to be right for this ROM.

**Id 32** is not in the logger xml for this ECU. Proof: 3B50C reads table 8A820 (data CBC18, ECUFlash
Knock Correction Advance Max) and stores the result at FF76BC (3B594). The next function, 3B5A6, multiplies it
by IAM to give FF76C4 (id 16). A2UG002T does the same with its logged id 32 address FF7C9C (3F442).

**Id 33 is a substitute.** This ROM has no Target Boost Relative variable: 1845C stores only the absolute
target (FF6458), 18548 subtracts manifold pressure from it, and the logger xml has no entry. Ids must be
consecutive, so 33 cannot be left out. It carries **atmospheric pressure** (FF8354) and its name and unit say so.
Relative target = id 13 raw value minus id 33. Anything that treats id 33 as target boost by number is wrong here.

Id 3: FF6818 is the final value (stored at 21D40, input FF6810), and here the logger xml agrees.

## Other header values
| Item | Value | Evidence |
|---|---|---|
| pCoastFlags, pResumeFlags, pBrakeFlags | FF6565, 6566, 6567 | stock getter for SSM parameter 121, bits 5, 4, 3. The legacy header had coast and resume swapped |
| pClutchFlags | FF6AE1 mask 80 | parameter 121 bit 7 (via 261BC) |
| pTestModeFlags | FF6ADC mask 20 | parameter 61 bit 5 (via 25F56) |
| pDefogFlags | FF6ADF mask 20 | parameter 64 bit 5 (via 26094). A8DH200V's header uses mask 80 |
| pAtmoPress | FFFF8354 | parameter 23 getter, lockstep with A2UI001L. Legacy header: 8374 |
| pTGVLeft/RightVoltage | FFFF5C0E / FFFF5C10 | parameters 34 and 33 |
| pIntakeChargeTemp | FFFF68B0 | producer 2235C matches A2UI001L 24B60; feeds the ECUFlash (IAT) wastegate table |
| pEngineCoolantTemperature | FFFF68A4 | 48 votes; feeds the ECUFlash (ECT) wastegate table 8845C |
| pDeltaMap | FFFF6768 | 1FA46-1FA50: same arithmetic as A2UI001L 221AA |
| pSSMResetByte | FFFF2D5E | 4 votes; reader at 12A18 matches 12A0C |
| dInjectorScaling | C7388 | ECUFlash Injector Flow Scaling |
| pCurrentGear | FFFF6C19 | logger E59, votes above. Its meaning on an automatic was not checked |
| dLoadSmoothingA/B/Final | C247C, C2480, C248C | same slots as A8DH200V; used only as definition labels |

Most FF7xxx addresses and all table addresses in the legacy header were wrong for this ROM, and its rev limit
and WGDC hooks named other tasks, so the old-value checks would have rejected it.
Left undefined: `pSiDrive` (no such variable found), `pWgdc4` and `dLoadSmoothingAlt` (not proven, not needed).

## CAN mailboxes 29/30 and IDs 642/643
- Setup function D3D8 has two callers, F732 and 18E84. Their tables are 12654 (1 record, mailbox 0) and
  55D18 (16 records, mailboxes 1-10 and 13-15). IDs: FFFFE, 410-412, 420-422, 501, 512, 600, 601, 7DF, 7E0, 7E8.
- HCAN registers are used only in the driver blocks 1C4-1A24, 4E14-4E18, 510A-51C0, 64B0-6578, D40A-D94C and
  FD48-10254. Against A2UI001L they differ only in relocated pointers and offsets (and data words at FFA/FFC).
  `helpers/ptruse.py` finds no HCAN pointer elsewhere (its one hit, 2B912, is literal-pool data).
- 00000642 and 00000643 do not occur as aligned words. MerpMod mailboxes 19-28 are also free in stock.

## RAM hole FFFF9CA0-FFFFBEFF
- The last stock object is the byte at 9C4C (6 uses, all byte wide). A2UI001L: AD38.
- No `mov.w` constant in 9C48-BEFF is used as a pointer; the hits of `helpers/ptruse.py` are calibration data.
  Accesses computed at run time cannot be excluded.

| Gate entry | Explanation |
|---|---|
| FFFFA5A5 | unaligned overlap at 7CBD2: padding, then the constant A5A5A5A5 at 7CBD4 |
| FFFFAAAA | CPU self-test at 12A28 (loaded at 126C6, 126D6, 12874) |
| FFFFB4E0 | boot receive queue, bootloader only (588, 5D0); 100-1FFF is identical to A2UI001L except FFA/FFC |
| FFFFBE99 | unaligned overlap in calibration data at C8236, CF51A and CF56A |

- Static variables end at 9E1B, below B4E0 (linker ASSERT).
- Boot stack: starts at BFA0. The low mark BF20 was measured on A2UI001L, not here.
- Reset limit word 12490 is named only by FA70/FA9A (RAM check) and FB7A (length of the DMA RAM clear). FA6C-FC4F is
  the same code as A2UI001L FA60. With the hook both stop at 9C9F.

## Flash
| Section | Range | Limit |
|---|---|---|
| Push v2 | BF400-BFC7F | C0000 |
| A8 reader | D7500-D76BF | D7900 |
| ROM hole | E1000-EE45F | FF9E0 |
| B7 writer | FF9E0-FFAF3 | FFAF8 |

All are blank FF in stock. "REVIEW stock words" from the gate: 2B72C, 35A7C and 6F79C are `rts` (000B) followed by
an `fmov.s` store in the delay slot; C92E8 is byte data inside the POLF map. None is a pointer.

## Build note
The GNUSH 2.23 linker sometimes stops with "assertion fail ... elf32-sh.c:7371" while writing the qualification
ELF (the mot is already written and correct; the script returns 1). It depends on the size of the process
environment, not on the port: the same objects link when any extra variable is set, for example
`LDPAD=x SSM_PORT_TEST_BUILD=1 bash tools/build_native.sh ...`. Every successful run gave the same mot and ELF.

## Unresolved
- Nothing has run on an ECU.
- Application stack depth and run-time computed RAM accesses are not proven.
- Brake polarity and gear values on a real automatic are not proven.
- Id 33 is a substitute, as described above.

## Flex fuel (2026-12-27)

`E85_HACKS` is 1. Hooked: injector scalar, tip-in, cranking, start-up 1 to 3 and Timing Compensation A (IAT).
`hPull2DIntakeTempCompensation` 0x38470 is new: the only lookup of "Timing Compensation A (IAT)", called at 0x3843E.
Checked offline: the port gate, and the stock routines run in an SH-2E emulator. With the fuel and timing hacks off
their results equal stock; with a changed multiplier only the named tables change. Not tested on an ECU.
With `DefaultTimingHackEnabled` on, the two MerpMod IAT tables replace the stock one, so set them first.
