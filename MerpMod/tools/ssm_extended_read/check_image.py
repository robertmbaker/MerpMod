"""Check a built patch image against sections 9 and 10.1 of the specification.

    python3 check_image.py --target A2TB000N --rom STOCK.bin --mot PATCH.mot
        [--off-mot OFF.mot] [--write-rom PATCHED.bin]

--mot may be a build with only this feature (build.py) or a full MerpMod build.
The "nothing else changed" check is reported as skipped for a full build.
--off-mot is the same build with the feature off.

Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later
"""
import argparse
import pathlib
import random
import sys

import image
import service
from service import request, simulated_getter, simulated_ram
from sh2e import CpuError


def reply(*values):
    return "reply", bytes([0xE8, *values])


def vectors(name, rom):
    """Section 9. Vectors 3, 4 and 7 read stock flash, so they depend on the target."""
    calid = name.encode()
    ram = lambda first, n: [simulated_ram(0xFFFF0000 + first + i) for i in range(n)]
    ff = lambda first, n: [0xFF0000 + first + i for i in range(n)]
    bad = lambda code: ("reject", code)
    yield "1", request([0x11]), reply(0x7A)
    yield "2", request([0, 8, 0x34F]), reply(0x03, 0x3B, 0x2C)
    yield "3", request([0x350, 0x351, 0x352, 0x353]), reply(*rom[0x350:0x354])
    yield "4", request(range(0xC0000, 0xC0008)), reply(*calid)
    yield "5", request(ff(0x8078, 4)), reply(0xA2, 0xA3, 0xA0, 0xA1)
    yield "6", request([0xFFBFFF]), reply(0x1A)
    yield "7", request([0x12, 0xFF8078, 0xC0000, 0x11]), reply(0x81, 0xA2, calid[0], 0x7A)
    yield "8", request([0xFF8078] * 2), reply(0xA2, 0xA2)
    yield "9", request(ff(0x8000, 64)), reply(*ram(0x8000, 64))
    yield "10", request(ff(0x8000, 84)), reply(*ram(0x8000, 84))
    yield "11", request(range(0x100, 0x154)), reply(*map(simulated_getter, range(0x100, 0x154)))
    yield "12", b"", bad(0x13)
    for n in (1, 2, 3, 5, 6):
        yield f"13 (LEN={n})", bytes(n), bad(0x13)
    for n in (254, 255, 256):
        yield f"14 (LEN={n})", bytes(n), bad(0x13)
    yield "15", request([0x11], pad=1), bad(0x12)
    yield "16", request([0x100000]), bad(0x12)
    yield "17", request([0x800000]), bad(0x12)
    yield "18", request([0xF38078]), bad(0x12)
    yield "19", request([0x11, 0x800000]), bad(0x12)
    yield "20", request([0xF28078]), bad(0x12)


class Checks:
    def __init__(self):
        self.failed = 0

    def __call__(self, title, fn):
        try:
            note = fn()
            status = "SKIP" if note and note.startswith("skipped") else "PASS"
        except (AssertionError, image.ImageError, CpuError) as e:
            status, note, self.failed = "FAIL", f"{type(e).__name__}: {e}", self.failed + 1
        print(f"{status}  {title}" + (f"  ({note})" if note else ""))


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--target", required=True, choices=sorted(image.STOCK_SHA256))
    ap.add_argument("--rom", required=True)
    ap.add_argument("--mot", required=True)
    ap.add_argument("--off-mot")
    ap.add_argument("--write-rom")
    a = ap.parse_args()

    target = image.load_target(a.target)
    rom = image.load_stock_rom(a.rom, a.target)
    img = image.Image(a.mot)
    hook = target["hSsmXrDispatch"]
    hooks = [r for r in img.replacements if r[0] == hook]
    codes = [p for p in img.patches
             if image.CODE_WINDOW[0] <= p[1] < image.CODE_WINDOW[1]]
    if len(hooks) != 1 or len(codes) != 1:
        sys.exit(f"FAIL  expected one A8 hook and one code record, found "
                 f"{len(hooks)} and {len(codes)}")
    entry = hooks[0][2]
    code = codes[0][1:]
    raw, undo = img.apply(rom)
    patched = image.fix_checksums(raw)
    print(f"{a.target}: handler {entry:08X}, code {code[0]:08X}-{code[1] - 1:08X} "
          f"({code[1] - code[0]} bytes)")
    checks = Checks()
    stack = []

    def run(payload, want, length=None, seed=0):
        stack.append(service.check(patched, target, entry, code, payload, want,
                                   length, seed).stack)

    for label, payload, want in vectors(a.target, rom):
        checks(f"vector {label}", lambda: run(payload, want))

    def every_length():
        for n in [*range(0, 600), 0x7FFF, 0x8000, 0xFFFF]:
            data = bytes(n)
            run(data, service.expected(patched, target, data, n), n, seed=n)
        return "0-599, 32767, 32768 and 65535"
    checks("all request lengths", every_length)

    def boundaries():
        limits = target["SSMXR_ID_LIMIT"], target["SSMXR_FLASH_END"], 0xFF0000, 0x1000000
        for limit in limits:
            for i in (limit - 1, limit):
                if i < 0x1000000:
                    data = request([i])
                    run(data, service.expected(patched, target, data, len(data)))
        for position in range(84):          # one bad identifier in each position
            ids = [0x11] * 84
            ids[position] = 0x100000 + position
            run(request(ids), ("reject", 0x12))
    checks("identifier range edges", boundaries)

    def random_requests():
        rng = random.Random(1)
        busy = [(target["pSsmXrScratchStart"], target["pSsmXrScratchEnd"]),
                (service.STACK_TOP - service.STACK_LIMIT, service.STACK_TOP)]
        pools = [lambda: rng.randrange(0x350), lambda: rng.randrange(0x350, 0x100000),
                 lambda: rng.randrange(0xFF0000, 0x1000000)]
        for k in range(3000):
            ids = []
            for _ in range(rng.randint(1, 84)):
                i = rng.choice(pools)()
                # The simulated RAM formula does not hold where the handler works.
                if not any(lo <= 0xFF000000 | i < hi for lo, hi in busy):
                    ids.append(i)
            if rng.random() < 0.2:
                ids.append(rng.randrange(0x100000, 0xFF0000))
            data = request(ids[-84:] or [0], pad=int(rng.random() < 0.05))
            run(data, service.expected(patched, target, data, len(data)), seed=k)
        return "3000 mixed requests"
    checks("random requests against the reference model", random_requests)

    def same_as_stock():
        rng = random.Random(2)
        for k in range(1000):
            data = request([rng.randrange(0x350) for _ in range(rng.randint(1, 84))])
            old = service.run(rom, target, target["sSsmXrStockHandler"], data, seed=k)
            new = service.run(patched, target, entry, data, seed=k)
            assert old.queued == new.queued, data.hex()
            assert old.named("FINISH") == new.named("FINISH"), data.hex()
            assert old.named("GETTER") == new.named("GETTER"), data.hex()
            assert not old.named("REJECT"), data.hex()
        return "1000 parameter requests"
    checks("replies match the stock handler", same_as_stock)

    checks("stack use", lambda: f"{max(stack)} of {service.STACK_LIMIT} bytes")

    def placement():
        lo, hi = image.CODE_WINDOW
        assert lo <= code[0] and code[1] <= hi and codes[0][0], "outside window, or not 'new'"
        assert code[0] <= entry < code[1], "hook points outside the code"
        in_window = {x for x in img.bytes if lo <= x < hi}
        assert in_window == set(range(*code)), "code record does not match the section"
        assert hooks[0][1] == target["sSsmXrStockHandler"], "wrong guard value"
        for at in range(0, len(rom) - 3, 2):
            assert not lo <= image.u32(rom, at) < hi, f"stock ROM refers to it at {at:08X}"
    checks("code placement and guarded hook", placement)

    def guard():
        for at, value in ((hook + 3, rom[hook + 3] ^ 4), (code[0], 0)):
            other = bytearray(rom)
            other[at] = value
            try:
                img.apply(other)
            except image.ImageError:
                continue
            raise AssertionError(f"patch accepted a ROM that differs at {at:08X}")
    checks("patch refuses an unexpected ROM", guard)

    def only_expected_changes():
        if len(img.patches) > 2 or len(img.replacements) > 1:
            return "skipped: image has other MerpMod features"
        allowed = set(range(*code)) | set(range(hook, hook + 4))
        for _, start, end in img.patches:       # includes the identifier text
            allowed |= set(range(start, end))
        table = range(image.CHECKSUM_TABLE,
                      image.CHECKSUM_TABLE + 12 * image.CHECKSUM_ENTRIES)
        changed = {i for i in range(len(rom)) if rom[i] != patched[i]}
        assert not changed - allowed - set(table), "unexpected change"
        return f"{len(changed)} bytes differ"
    checks("only the patch and checksum change", only_expected_changes)

    def checksums():
        assert image.fix_checksums(rom) == rom, "stock ROM checksum not reproduced"
        assert image.fix_checksums(patched) == patched
        assert patched != raw, "checksum should have changed"
    checks("ROM checksum", checksums)

    checks("removal restores the stock ROM", lambda: _same(
        image.fix_checksums(image.remove(patched, undo)), rom))

    if a.off_mot:
        def off():
            o = image.Image(a.off_mot)
            assert not any(image.CODE_WINDOW[0] <= x < image.CODE_WINDOW[1] for x in o.bytes)
            assert not any(r[0] == hook for r in o.replacements), "hook present"
            assert set(img.patches) - set(o.patches) == {codes[0]}
            assert b"Extended Read" not in bytes(o.bytes[k] for k in sorted(o.bytes))
        checks("feature-off build has none of it", off)

    if a.write_rom and not checks.failed:
        pathlib.Path(a.write_rom).write_bytes(patched)
        print("wrote", a.write_rom)
    print("FAILED" if checks.failed else "ALL CHECKS PASSED")
    return 1 if checks.failed else 0


def _same(a, b):
    assert a == b


if __name__ == "__main__":
    sys.exit(main())
