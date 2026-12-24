"""Runs an A8 handler in the emulator against simulated stock helpers.

Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later
"""
import random

from sh2e import Cpu, M32

STACK_TOP = 0xFFFFBE00
STACK_LIMIT = 128
SERVICE = 0xA8


def simulated_ram(a):
    return (a ^ a >> 8 ^ 0x5A) & 0xFF


def simulated_getter(i):
    return (7 * i + 3) & 0xFF


class Memory:
    def __init__(self, rom):
        self.rom, self.ram = rom, {}
        self.reads, self.writes = [], []

    def byte(self, a):
        if a < len(self.rom):
            return self.rom[a]
        if a >= 0xFFFF0000:
            return self.ram.get(a, simulated_ram(a))
        raise AssertionError(f"access to unmapped address {a:08X}")

    def fetch(self, a):
        assert a % 2 == 0 and a + 1 < len(self.rom), f"execution at {a:08X}"
        return self.rom[a] << 8 | self.rom[a + 1]

    def read(self, a, size):
        self.reads.append((a, size))
        return int.from_bytes(bytes(self.byte(a + i) for i in range(size)), "big")

    def write(self, a, size, value):
        assert a >= 0xFFFF0000, f"write to {a:08X}"
        self.writes.append((a, size))
        for i, b in enumerate(value.to_bytes(size, "big")):
            self.ram[a + i] = b


class Result:
    """events: ordered (name, details...) tuples for every stock function call."""

    def named(self, name):
        return [e for e in self.events if e[0] == name]

    @property
    def queued(self):
        return b"".join(e[1] for e in self.named("QUEUE"))


def run(rom, target, entry, payload, length=None, seed=0):
    """Calls the handler at entry. payload excludes the A8 service byte."""
    rng = random.Random(seed)
    length = len(payload) if length is None else length
    mem = Memory(rom)
    cpu = Cpu(mem)
    result = Result()
    result.events = events = []

    def returns(value=None):
        # A real callee may destroy these, so the handler must not rely on them.
        for i in range(8):
            cpu.r[i] = rng.getrandbits(32)
        cpu.t = rng.getrandbits(1)
        if value is not None:
            cpu.r[0] = value

    def receive(c):
        service, dst, count = c.r[4], c.r[5], c.r[6]
        events.append(("RECEIVE", service, dst, count))
        # The stock handler leaves noise in the upper half of count. check()
        # still requires the exact 32-bit value from the new handler.
        for i in range(count & 0xFFFF):
            mem.ram[dst + i & M32] = payload[i] if i < len(payload) else 0
        returns()

    def queue(c):
        service, src, count = c.r[4], c.r[5], c.r[6]
        assert service == SERVICE and count <= 1125
        events.append(("QUEUE", bytes(mem.byte(src + i) for i in range(count))))
        returns()

    def reject(c):
        events.append(("REJECT", c.r[4], c.r[5], c.r[6]))
        returns()

    def finish(c):
        assert c.r[4] % 4 == 0
        events.append(("FINISH", *(int.from_bytes(
            bytes(mem.byte(c.r[4] + 4 * i + k) for k in range(4)), "big") for i in range(4))))
        returns()

    def getter(c):
        events.append(("GETTER", c.r[4], c.pc))
        # Only the low byte is meaningful, so fill the rest with noise.
        returns(rng.getrandbits(24) << 8 | simulated_getter(c.r[4]))

    table = target["dSsmXrGetters"]
    for i in range(target["SSMXR_ID_LIMIT"]):
        cpu.hooks[int.from_bytes(rom[table + 4 * i:table + 4 * i + 4], "big")] = getter
    for name, fn in (("Receive", receive), ("Queue", queue),
                     ("Reject", reject), ("Finish", finish)):
        cpu.hooks[target["sSsmXr" + name]] = fn

    cpu.r = [rng.getrandbits(32) for _ in range(16)]
    cpu.r[4] = rng.getrandbits(16) << 16 | length
    cpu.r[15] = STACK_TOP
    cpu.mach, cpu.macl, cpu.gbr = (rng.getrandbits(32) for _ in range(3))
    saved = cpu.r[8:] + [cpu.mach, cpu.macl, cpu.gbr]
    cpu.call(entry)
    # PR is covered by the return itself: call() only stops at the original PR.
    result.registers_kept = cpu.r[8:] + [cpu.mach, cpu.macl, cpu.gbr] == saved
    result.stack = STACK_TOP - cpu.min_sp
    result.reads, result.writes, result.min_sp = mem.reads, mem.writes, cpu.min_sp
    return result


def request(ids, pad=0):
    return bytes([pad]) + b"".join(i.to_bytes(3, "big") for i in ids)


def expected(rom, target, payload, length):
    """Reference model of the specification: ('reply', bytes) or ('reject', code)."""
    if length < 4 or length > 253 or length % 3 != 1:
        return "reject", 0x13
    data = payload[:length].ljust(length, b"\0")
    if data[0]:
        return "reject", 0x12
    values = []
    for i in range(1, length, 3):
        ident = int.from_bytes(data[i:i + 3], "big")
        if ident < target["SSMXR_ID_LIMIT"]:
            values.append(simulated_getter(ident))
        elif ident < target["SSMXR_FLASH_END"]:
            values.append(rom[ident])
        elif ident >= 0xFF0000:
            values.append(simulated_ram(0xFFFF0000 + (ident & 0xFFFF)))
        else:
            return "reject", 0x12
    return "reply", bytes([0xE8, *values])


def check(rom, target, entry, code, payload, want, length=None, seed=0):
    """Runs one request and checks every rule that applies to all requests.

    code is the (start, end) flash range of the handler. want is the result of
    expected(), or a hand-written equivalent.
    """
    length = len(payload) if length is None else length
    res = run(rom, target, entry, payload, length, seed)
    ev = res.events
    scratch = target["pSsmXrScratchStart"], target["pSsmXrScratchEnd"]
    count = min(length, 253)

    assert ev[0][0] == "RECEIVE" and len(res.named("RECEIVE")) == 1, ev[:3]
    _, service, dst, got = ev[0]
    assert (service, got) == (SERVICE, count), ev[0]
    assert scratch[0] <= dst and dst + 253 <= scratch[1], "receive buffer out of range"
    assert res.registers_kept, "a preserved register changed"
    assert res.stack <= STACK_LIMIT, f"{res.stack} bytes of stack"
    for a, size in res.writes:
        assert (scratch[0] <= a and a + size <= scratch[1]) or \
               (res.min_sp <= a and a + size <= STACK_TOP), f"stray write to {a:08X}"

    def private(a):
        return code[0] <= a < code[1] or scratch[0] <= a < scratch[1] or \
            res.min_sp <= a < STACK_TOP

    outside = [x for x in res.reads if not private(x[0])]
    kind, value = want
    if kind == "reject":
        assert ev[1:] == [("REJECT", SERVICE, value, 2)], ev[1:]
        assert not outside, "memory was read for a refused request"
        return res

    ids = [int.from_bytes(payload[i:i + 3], "big") for i in range(1, length, 3)]
    table = target["dSsmXrGetters"]
    wanted_reads, wanted_getters = [], []
    for i in ids:
        if i < target["SSMXR_ID_LIMIT"]:
            wanted_reads.append((table + 4 * i, 4))
            entry_point = int.from_bytes(rom[table + 4 * i:table + 4 * i + 4], "big")
            wanted_getters.append(("GETTER", i, entry_point))
        else:
            a = i if i < target["SSMXR_FLASH_END"] else 0xFF000000 | i
            if not private(a):
                wanted_reads.append((a, 1))
    assert outside == wanted_reads, "wrong, repeated or reordered reads"
    names = [e[0] for e in ev]
    assert ev[1:1 + len(wanted_getters)] == wanted_getters, "wrong getter calls"
    rest = names[1 + len(wanted_getters):]
    assert len(rest) >= 2 and set(rest[:-1]) == {"QUEUE"} and rest[-1] == "FINISH", names
    assert res.queued == value + bytes(8), f"{res.queued.hex()} != {value.hex()} + trailer"
    assert ev[-1] == ("FINISH", SERVICE, len(value), 0, 0), ev[-1]
    return res
