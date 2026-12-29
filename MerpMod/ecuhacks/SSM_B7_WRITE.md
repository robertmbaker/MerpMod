# SSM B7 RAM-write integration

## Baseline

**A2TB000N is the bench-confirmed RAM-write target.** The shared handler is
`asm/SsmB7Write.inc`. Target headers supply addresses; DynamicRamtune.c emits
MP_B7_* constants, and SsmB7Write.h checks them. A port changes the profile and
linker reservation, not the common handler. Matching OEM stubs is not proof of
complete compatibility.

The integrated A2TB build reproduces the entire bench-confirmed 276-byte handler:
SHA-256 `4ff152145daa44cd944f2329095d20399fd945fb6a96703af278cd11cc7939c5`.
This does not certify unrelated patches in a rebuilt full MerpMod ROM.

## Actual protocol (application payload, not CAN/ISO-TP framing)

- Request: `B7 addr_hi addr_mid addr_lo count_minus_one data...`.
- Address is big-endian 24-bit; data length is 1..56 bytes. Dispatcher r4 is the
  length excluding B7 (5..60); it must equal 4 + data length.
- The complete write must fit `[WINDOW_START, WINDOW_END)`; END is exclusive.
  Accepted addresses are ORed with the shared RAM_PREFIX 0xFF000000.
- Reply: `F7 count_minus_one`. The handler sets the TX count word to 2, calls SEND
  for the response and eight-byte trailer, then FINAL. TRAILER is a ROM data
  pointer, not a function or literal byte.
- NRC: invalid length/count 0x13, invalid window 0x22.
- The handler itself implements no payload checksum. Do not use experimental
  `15 5A 06` framing or append a checksum to this service payload.
- Verify writes with an independent RAM read; restore original bytes after tests.

## Reference profile

The following values are A2TB000N only, not safe defaults for other calibrations:

```c
#define SSM_B7_TARGET_VALIDATED 1
#define SSM_B7_ROM_START 0x000EFB00
#define SSM_B7_ROM_LIMIT 0x000F0000
#define SSM_B7_DISPATCH_PTR 0x00093F4C
#define SSM_B7_ORIGINAL_HANDLER 0x00093C24
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFFA962
#define SSM_B7_TX_BUFFER 0xFFFFAA5F
#define SSM_B7_TX_COUNT 0xFFFFAAB8
#define SSM_B7_WINDOW_START 0x00FFB124
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x00096842
#define SSM_B7_SEND 0x000967DE
#define SSM_B7_NRC 0x000929D4
#define SSM_B7_FINAL 0x000962AE
#define SSM_B7_TRAILER 0x00093FFC
```

RAM_END is inclusive. WINDOW_START must equal the actual linked address of
`pRamVariables.ROMtoRAMArrayOffset`, masked to 24 bits. The host must write that
offset word as well as the following MaxDynRAMTables word. Other RamHole objects
and linker padding affect the struct base: the nominal hole start is not enough.
The verifier reads the generated _pROMtoRAMArrayOffs/_pMaxRAMTables pointer words
from the S-record and checks the window against them. The compile-time offset
check alone is not sufficient. WINDOW_END is `(pRamHoleEnd + 1) & 0x00FFFFFF`.
RAM_PREFIX is shared; do not redefine it per target.

Reserve the body in the target linker script:

```text
SSM_B7_WRITE 0x000EFB00 : AT (0x000EFB00)
{
    *(SvcWriteB7Code)
}
```

B7 metadata guards the old dispatch word at 0x93F4C (0x93C24), replaces it with
0xEFB00, and explicitly emits 0xEFB00..0xEFC13. It does not overwrite the old
stub with a trampoline. Other MerpMod features have separate patch records.

## Porting checklist

1. Verify architecture, dispatcher r4 length ABI, extraction helper and the
   SEND/NRC/FINAL call semantics and trailer meaning from the actual target code.
2. Identify its B7 service-pointer slot and original handler. Preserve the guard.
   A ROM without B7 needs separate transport work, not a copied profile.
3. Identify RX staging, TX buffer/count, capacities and lifetimes. Keep scratch
   spans outside the reserved MerpMod RAM hole.
4. Derive the accepted window from the compiled target RamVariables layout,
   checking inclusive/exclusive boundaries; do not widen it just to pass a test.
5. Reserve aligned ROM and check OEM contents, code/data references, other patch
   sections and checksum handling. FF runs or no dword references alone do not
   establish free space.
6. Leave TARGET_VALIDATED absent or 0 in drafts. A temporary 1 in an isolated
   qualification tree is an explicit bypass, not evidence of validation; do not
   ship it. Enable a supported profile only after target-specific bring-up and
   bench readback/restore succeed. SSM_B7_OFFLINE_CHECKED=1 says the target passed
   tools/verify_port.py but has not been on a bench. The eleven targets with a
   PORT_NOTES.md use it and have B7 on by default.

Declare the capability before a target includes Switch.h, or retain its own
explicit feature configuration. Unknown targets default off. Explicit
SSM_B7_WRITE=1 requires DYN_RAMTUNING and RAM_PERSIST plus a validated
profile, SSM_B7_OFFLINE_CHECKED=1 or the deliberate SSM_PORT_TEST_BUILD=1 qualification bypass. The bypass
does not set TARGET_VALIDATED and must not be confused with bench qualification.
Use SSM_B7_WRITE_OVERRIDE=1 and SSM_EXTENDED_READ_OVERRIDE=1 with that build flag for the
A2UI candidate. Static checks reject impossible constants;
they cannot prove semantic correctness or real free space.

## Offline regression checks

Run from MerpMod; use output paths outside the source tree:

```bash
bash tools/build_native.sh "$PWD" "$TMPDIR/A2TB000N-on.mot" A2TB000N
python tools/verify_ssm_b7.py "$TMPDIR/A2TB000N-on.mot" --report on.json
SSM_B7_WRITE_OVERRIDE=0 bash tools/build_native.sh "$PWD" "$TMPDIR/A2TB000N-off.mot" A2TB000N
python tools/verify_ssm_b7.py "$TMPDIR/A2TB000N-off.mot" --report off.json
MERPMOD_ROOT="$PWD" python tools/test_ssm_b7_profiles.py
```

The verifier checks big-endian ELF, S-record integrity, bench instruction hash,
profile pool, PC-relative loads, placement and guarded dispatch/body metadata.
Add `--image offline_patched.bin` after actual offline SharpTune application to
read back body and dispatch. Feature-off emits no B7 body or metadata; legacy
SvcWriteB7RamInjectStart/End hooks must not be present.

Compiler-backed tests cover A2TB, synthetic ROM relocation, unsupported and
unvalidated profiles, missing constants, zero/misaligned helpers, ROM placement,
buffer bounds/overlap, layout mismatch, prerequisite flags and feature-off.
Synthetic fixtures are not second-ECU profiles. No regression tool accesses an ECU.
Intentional handler changes require new analysis and bench qualification, not
merely changing the expected hash to silence a failed test.
