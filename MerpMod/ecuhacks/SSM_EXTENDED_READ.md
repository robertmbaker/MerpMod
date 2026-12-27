# SSM extended read (service A8)

Replaces the stock SSM `A8` handler on A2TB000N and A2UI001L. Stock parameter
reads work as before. Identifiers `000350`-`0FFFFF` also read flash, and
`FF0000`-`FFFFFF` read `0xFFFF0000`-`0xFFFFFFFF`. The service never writes to an
address the tester supplies.

**Status: on by default for A2TB000N and A2UI001L. Offline checks pass on both.
Bench tested on both.**

## Enabling it

A2TB000N and A2UI001L turn this on in their target headers. Set
`SSM_EXTENDED_READ_OVERRIDE=0` to build either without it, using HEW or
`tools/build_native.sh`. It is also on by
default for the eleven ported targets that have a `PORT_NOTES.md`; those have passed
offline checks only. It is off for every other target.

To support another target, add its `SsmExtendedReadTarget.h` and this line in the
target header:

```c
#define SSM_EXTENDED_READ 1
```

or, with the Makefile, build with
`make TARGETROM=A2UI001L CC="sh-elf-gcc -DSSM_EXTENDED_READ=1" all`.
The HEW project already includes `ecuhacks/SsmExtendedRead.c`.

Do not enable it together with any other patch that replaces the `A8` handler.
Both would try to change the same dispatch pointer.

| File | Contents |
|---|---|
| `ecuhacks/SsmExtendedRead.c` | Handler |
| `include/SsmExtendedRead.h` | Switch, and checks that the target is complete |
| `Targets/<CALID>/SsmExtendedReadTarget.h` | Addresses for one ROM |
| `include/LinkerScript.txt` | Places the code at `0xD7500`, 1024 bytes at most |
| `ecuhacks/Metadata.c` | Dispatch pointer hook and new-code record |
| `tools/ssm_extended_read/` | Feature-only build, emulator and image checker |

## Design notes (2026-12-24)

- **Hook, not overwrite.** The dispatch pointer is changed and the stock handler
  is left alone. Both ROMs are blank from `0xD7500` to `0xD78FF`, and neither
  contains a 32-bit value pointing there.
- **Check first, act second.** One pass checks the length, pad and every
  identifier. A second pass reads values, so a refused request reads nothing.
- **Buffers.** The 253-byte request and 85-byte reply sit one after the other in
  the stock handler's 340 bytes of scratch RAM. They cannot overlap, and the
  compiler rejects a layout that does not fit.
- **Reply limit.** Each identifier gives one byte, so the request length limit
  already caps the reply at 84 values. No separate run-time check is needed.
- **No library calls.** `%` and `/` are avoided because they would call libgcc
  code that MerpMod does not copy into the ROM.
- **Size optimisation** is set on the functions themselves, because the project
  builds without `-O`.
- **Multi-byte modes** (`F2`, `F4`) are not implemented. They are refused with `12`.
- **Observed:** the stock handler leaves noise in the upper 16 bits of the
  `RECEIVE` count. This handler always passes a clean value.

## Building and checking

```
python3 tools/ssm_extended_read/build.py --toolchain <GNUSH v13.01> --target A2TB000N --out on
python3 tools/ssm_extended_read/build.py --toolchain <GNUSH v13.01> --target A2TB000N --out off --off
python3 tools/ssm_extended_read/check_image.py --target A2TB000N --rom <stock.bin> \
    --mot on/A2TB000N.mot --off-mot off/A2TB000N.mot
```

`build.py` makes an image with only this feature. `check_image.py` also accepts a
full MerpMod `.mot`. It needs an unmodified ROM and checks its SHA-256.

## Offline results (2026-12-24, sh-elf-gcc 4.7-GNUSH_v13.01)

| Check | A2TB000N | A2UI001L |
|---|---|---|
| Vectors 1-20 | Pass | Pass |
| Every length 0-599, plus 32767, 32768 and 65535 | Pass | Pass |
| 3000 random requests against a model of the specification | Pass | Pass |
| 1000 random parameter requests against the stock handler | Pass | Pass |
| Registers, stray writes, call order | Pass | Pass |
| Stack | 72 bytes | 72 bytes |
| Code size | 448 bytes | 448 bytes |
| Only hook, code, identifier text and checksum change | Pass | Pass |
| Removing the patch restores the stock ROM | Pass | Pass |
| Feature-off image contains none of it | Pass | Pass |
| Full MerpMod build with the feature on | Not possible here | Pass |

Also confirmed:

- With the feature off, full A2UI001L and AZ1G202G builds match commit `7af2b6a`
  byte for byte, apart from the output path in the S-record header.
- Nine faults put into the handler on purpose were all caught.
- A target without its header, a missing address, an oversized section and an
  overlapping section all stop the build.

Limits of these results:

- The emulator and the `RECEIVE`, `QUEUE`, `REJECT`, `FINISH` and getter
  stand-ins were written from the specification. The real stock helpers were
  not run.
- Patching was done by `image.py`, which follows SharpTune's rules. SharpTune
  itself was not run.
- Commit `7af2b6a` has no A2TB000N target, so only the feature-only build was
  possible for that ROM.

## Integration results (2026-12-24)

These cover the full MerpMod build with the feature on by default, and replace
the two "not possible" notes above for A2TB000N.

| Check | A2TB000N | A2UI001L |
|---|---|---|
| Full build passes `check_image.py` | Pass | Pass |
| B7 verifier and profile tests | Pass | Pass |

## Bench results

| Target | Result |
|---|---|
| A2TB000N | Pass, reported by Robert Baker on 2026-12-24 (full MerpMod build) |
| A2UI001L | Pass, 2026-12-24 (full MerpMod build with the larger RAM window) |

The individual A2TB000N test steps were not recorded here. Section 10.2 of the
specification lists the bench tests for each target.

A2UI001L steps, run by Claude Code on Robert Baker's bench ECU through an
OpenPort 2.0:

| Check | Result |
|---|---|
| Flash `000350`-`0FFFFF` read back and compared with the ROM file | Identical |
| Every request size from 1 to 84, and 200 scattered 84-address reads | Pass, 43 ms per full read |
| 84 RAM bytes, and all 848 stock parameters, batched against single reads | Same values |
| 17 malformed or unsupported requests, each followed by a normal read | Refused with `12` or `13` as specified |
| 7,612 random mixed requests in 3 minutes | No failures |
| RAM table loaded with B7, run from RAM for 60 s of logging, released | Pass |

- The ROM was a local build that also has Dynamic Push v2, which this branch
  did not have for A2UI001L at the time. The A8 handler, its dispatch pointer
  and the B7 code are byte-identical in this branch's build.
- Not tested: a 30-minute polling run, and a running engine.
- An OpenPort delivers a reply of more than 69 bytes in several pieces. A tester
  that keeps only the first sees 68 values and may miss its next request. That
  is a limit of the tester, not of this handler.

Recorded for: Robert Baker, 2026-12-25

## Provenance

This was written by Claude Code (an AI agent) for Robert Baker on 2026-12-24.

- Base: upstream commit `7af2b6a`, in a separate worktree. A search of that
  commit found no extended A8 handler.
- Sources: the specification (draft 1, 2026-12-24), that commit, the two
  unmodified ROMs, and SharpTune's public source for the metadata rules. The
  ROMs were used for address checks and tests. The stock A8 handler was
  executed, not disassembled or copied.
- The later commit `7637147` on `aijmod` adds an existing extended A8 handler.
  Its file names, commit subject and lists of matching file names were seen
  while finding a clean base. No content of those files was displayed or read.
- Integrator's note: commit `7637147` holds settings and a checker for an older
  reader, but not that reader's code. They were removed when this handler was
  integrated.
- An AI model cannot state what its training data contained, so it cannot
  certify that it never saw related code.

Clean-room statement:

    I confirm that, to my knowledge, the implementer was not given and did not
    open the existing enhanced A8 handler's source, disassembly or binary. It
    worked from a written behavioural specification, an unmodified upstream
    MerpMod tree, the unmodified stock ROMs and SharpTune's public source.

    Name: Robert Baker            Date: 2026-12-24
