"""Small SH-2E interpreter: integer instructions only, big-endian.

Written from the SH-2E programming manual for testing one routine. Anything it
does not implement (all FPU instructions included) raises CpuError, as do
misaligned accesses, so an unexpected instruction cannot pass unnoticed.

Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later
"""
M32 = 0xFFFFFFFF


class CpuError(Exception):
    pass


def s8(v):
    return (v & 0xFF ^ 0x80) - 0x80


def s16(v):
    return (v & 0xFFFF ^ 0x8000) - 0x8000


def s32(v):
    return (v & M32 ^ 0x80000000) - 0x80000000


class Cpu:
    """memory needs read(address, size) and write(address, size, value)."""

    def __init__(self, memory):
        self.mem = memory
        self.r = [0] * 16
        self.pc = self.pr = self.gbr = self.vbr = self.mach = self.macl = 0
        self.t = self.s = self.q = self.m = 0
        self.min_sp = M32
        self.hooks = {}         # address -> function(cpu), stands in for a subroutine

    def load(self, address, size):
        address &= M32
        if address % size:
            raise CpuError(f"address error: read{size * 8} {address:08X} pc {self.pc:08X}")
        return self.mem.read(address, size)

    def store(self, address, size, value):
        address &= M32
        if address % size:
            raise CpuError(f"address error: write{size * 8} {address:08X} pc {self.pc:08X}")
        self.mem.write(address, size, value & ((1 << size * 8) - 1))

    def call(self, address, limit=200000):
        """Run a subroutine until it returns."""
        stop = 0xFFFFFFFE
        self.pc, self.pr, self.min_sp = address, stop, self.r[15]
        for _ in range(limit):
            if self.pc == stop:
                return
            if self.pc in self.hooks:
                self.hooks[self.pc](self)
                self.pc = self.pr
                continue
            self.step()
            self.min_sp = min(self.min_sp, self.r[15])
        raise CpuError("instruction limit reached")

    def step(self):
        op = self.mem.fetch(self.pc)
        target = self.execute(op, self.pc, False)
        self.pc = (self.pc + 2 if target is None else target) & M32

    def slot(self, pc):
        self.execute(self.mem.fetch(pc + 2), pc + 2, True)

    def execute(self, op, pc, in_slot):
        """Returns the next PC for a taken branch, otherwise None."""
        r, n, m, d = self.r, op >> 8 & 15, op >> 4 & 15, op & 15
        top = op >> 12

        def bad():
            raise CpuError(f"unsupported instruction {op:04X} at {pc:08X}")

        def branch(target):
            if in_slot:
                raise CpuError(f"branch in a delay slot at {pc:08X}")
            self.slot(pc)
            return target & M32

        def pc_relative():
            if in_slot:
                raise CpuError(f"PC-relative access in a delay slot at {pc:08X}")
            return pc + 4

        def sized_load(size, address):
            v = self.load(address, size)
            return (s8(v) if size == 1 else s16(v) if size == 2 else v) & M32

        if top == 0x0:
            low = op & 0xFF
            if d in (4, 5, 6):
                self.store(r[0] + r[n], 1 << d - 4, r[m])
            elif d in (12, 13, 14):
                r[n] = sized_load(1 << d - 12, r[0] + r[m])
            elif d == 7:
                self.macl = r[n] * r[m] & M32
            elif d == 15:
                self.mac(n, m, 4)
            elif low == 0x02:
                r[n] = self.get_sr()
            elif low == 0x12:
                r[n] = self.gbr
            elif low == 0x22:
                r[n] = self.vbr
            elif low == 0x03:
                pc_target = pc + 4 + r[n]
                if in_slot:
                    bad()
                self.pr = pc + 4
                return branch(pc_target)
            elif low == 0x23:
                return branch(pc + 4 + r[n])
            elif low == 0x0A:
                r[n] = self.mach
            elif low == 0x1A:
                r[n] = self.macl
            elif low == 0x2A:
                r[n] = self.pr
            elif low == 0x29:
                r[n] = self.t
            elif op == 0x0008:
                self.t = 0
            elif op == 0x0018:
                self.t = 1
            elif op == 0x0028:
                self.mach = self.macl = 0
            elif op == 0x0019:
                self.q = self.m = self.t = 0
            elif op == 0x0009:
                pass
            elif op == 0x000B:
                return branch(self.pr)
            else:
                bad()
        elif top == 0x1:
            self.store(r[n] + d * 4, 4, r[m])
        elif top == 0x2:
            if d < 3:
                self.store(r[n], 1 << d, r[m])
            elif 4 <= d <= 6:
                size, value = 1 << d - 4, r[m]
                r[n] = r[n] - size & M32
                self.store(r[n], size, value)
            elif d == 7:
                self.q, self.m = r[n] >> 31, r[m] >> 31
                self.t = self.q ^ self.m
            elif d == 8:
                self.t = int(r[n] & r[m] == 0)
            elif d == 9:
                r[n] &= r[m]
            elif d == 10:
                r[n] ^= r[m]
            elif d == 11:
                r[n] |= r[m]
            elif d == 12:
                x = r[n] ^ r[m]
                self.t = int(any(x >> k & 0xFF == 0 for k in (0, 8, 16, 24)))
            elif d == 13:
                r[n] = (r[m] << 16 | r[n] >> 16) & M32
            elif d == 14:
                self.macl = (r[n] & 0xFFFF) * (r[m] & 0xFFFF)
            elif d == 15:
                self.macl = s16(r[n]) * s16(r[m]) & M32
            else:
                bad()
        elif top == 0x3:
            a, b = r[n], r[m]
            if d == 0:
                self.t = int(a == b)
            elif d == 2:
                self.t = int(a >= b)
            elif d == 3:
                self.t = int(s32(a) >= s32(b))
            elif d == 4:
                self.div1(n, m)
            elif d in (5, 13):
                p = a * b if d == 5 else s32(a) * s32(b)
                self.mach, self.macl = p >> 32 & M32, p & M32
            elif d == 6:
                self.t = int(a > b)
            elif d == 7:
                self.t = int(s32(a) > s32(b))
            elif d == 8:
                r[n] = a - b & M32
            elif d == 10:
                v = a - b - self.t
                r[n], self.t = v & M32, int(v < 0)
            elif d == 11:
                v = s32(a) - s32(b)
                r[n], self.t = v & M32, int(v != s32(v))
            elif d == 12:
                r[n] = a + b & M32
            elif d == 14:
                v = a + b + self.t
                r[n], self.t = v & M32, v >> 32
            elif d == 15:
                v = s32(a) + s32(b)
                r[n], self.t = v & M32, int(v != s32(v))
            else:
                bad()
        elif top == 0x4:
            return self.group4(op, pc, in_slot, bad, branch)
        elif top == 0x5:
            r[n] = self.load(r[m] + d * 4, 4)
        elif top == 0x6:
            b = r[m]
            if d < 3:
                r[n] = sized_load(1 << d, b)
            elif d == 3:
                r[n] = b
            elif 4 <= d <= 6:
                size = 1 << d - 4
                value = sized_load(size, b)
                r[m] = b + size & M32
                r[n] = value
            elif d == 7:
                r[n] = ~b & M32
            elif d == 8:
                r[n] = b & 0xFFFF0000 | b >> 8 & 0xFF | (b & 0xFF) << 8
            elif d == 9:
                r[n] = (b << 16 | b >> 16) & M32
            elif d == 10:
                v = -b - self.t
                r[n], self.t = v & M32, int(v < 0)
            elif d == 11:
                r[n] = -b & M32
            elif d == 12:
                r[n] = b & 0xFF
            elif d == 13:
                r[n] = b & 0xFFFF
            elif d == 14:
                r[n] = s8(b) & M32
            else:
                r[n] = s16(b) & M32
        elif top == 0x7:
            r[n] = r[n] + s8(op) & M32
        elif top == 0x8:
            if n == 0:
                self.store(r[m] + d, 1, r[0])
            elif n == 1:
                self.store(r[m] + d * 2, 2, r[0])
            elif n == 4:
                r[0] = sized_load(1, r[m] + d)
            elif n == 5:
                r[0] = sized_load(2, r[m] + d * 2)
            elif n == 8:
                self.t = int(r[0] == s8(op) & M32)
            elif n in (9, 11, 13, 15):
                if in_slot:
                    bad()
                taken = self.t == (1 if n in (9, 13) else 0)
                target = pc + 4 + s8(op) * 2 & M32
                if n in (9, 11):
                    return target if taken else None
                self.slot(pc)
                return target if taken else pc + 4
            else:
                bad()
        elif top == 0x9:
            r[n] = sized_load(2, pc_relative() + (op & 0xFF) * 2)
        elif top in (0xA, 0xB):
            disp = ((op & 0xFFF ^ 0x800) - 0x800) * 2
            if top == 0xB:
                if in_slot:
                    bad()
                self.pr = pc + 4
            return branch(pc + 4 + disp)
        elif top == 0xC:
            i = op & 0xFF
            if n < 3:
                self.store(self.gbr + (i << n), 1 << n, r[0])
            elif 4 <= n <= 6:
                r[0] = sized_load(1 << n - 4, self.gbr + (i << n - 4))
            elif n == 7:
                r[0] = (pc_relative() & ~3) + i * 4
            elif n == 8:
                self.t = int(r[0] & i == 0)
            elif n == 9:
                r[0] &= i
            elif n == 10:
                r[0] ^= i
            elif n == 11:
                r[0] |= i
            else:
                bad()
        elif top == 0xD:
            r[n] = self.load((pc_relative() & ~3) + (op & 0xFF) * 4, 4)
        elif top == 0xE:
            r[n] = s8(op) & M32
        else:
            bad()
        return None

    def group4(self, op, pc, in_slot, bad, branch):
        r, n, low = self.r, op >> 8 & 15, op & 0xFF
        v = r[n]
        shifts = {0x08: 2, 0x18: 8, 0x28: 16}
        push = {0x02: "mach", 0x12: "macl", 0x22: "pr", 0x13: "gbr", 0x23: "vbr"}
        pop = {0x06: "mach", 0x16: "macl", 0x26: "pr", 0x17: "gbr", 0x27: "vbr"}
        copy = {0x0A: "mach", 0x1A: "macl", 0x2A: "pr", 0x1E: "gbr", 0x2E: "vbr"}
        if low in shifts:
            r[n] = v << shifts[low] & M32
        elif low - 1 in shifts:
            r[n] = v >> shifts[low - 1]
        elif low in push:
            r[n] = v - 4 & M32
            self.store(r[n], 4, getattr(self, push[low]))
        elif low in pop:
            setattr(self, pop[low], self.load(v, 4))
            r[n] = v + 4 & M32
        elif low in copy:
            setattr(self, copy[low], v)
        elif low in (0x00, 0x20):
            r[n], self.t = v << 1 & M32, v >> 31
        elif low == 0x01:
            r[n], self.t = v >> 1, v & 1
        elif low == 0x21:
            r[n], self.t = s32(v) >> 1 & M32, v & 1
        elif low == 0x04:
            r[n], self.t = (v << 1 | v >> 31) & M32, v >> 31
        elif low == 0x05:
            r[n], self.t = v >> 1 | (v & 1) << 31, v & 1
        elif low == 0x24:
            r[n], self.t = (v << 1 | self.t) & M32, v >> 31
        elif low == 0x25:
            r[n], self.t = v >> 1 | self.t << 31, v & 1
        elif low == 0x10:
            r[n] = v - 1 & M32
            self.t = int(r[n] == 0)
        elif low == 0x11:
            self.t = int(s32(v) >= 0)
        elif low == 0x15:
            self.t = int(s32(v) > 0)
        elif low == 0x0B:
            if in_slot:
                bad()
            self.pr = pc + 4
            return branch(v)
        elif low == 0x2B:
            return branch(v)
        elif low & 15 == 15:
            self.mac(n, op >> 4 & 15, 2)
        else:
            bad()
        return None

    def get_sr(self):
        return self.m << 9 | self.q << 8 | self.s << 1 | self.t

    def mac(self, n, m, size):
        raise CpuError("MAC instructions are not implemented")

    def div1(self, n, m):
        r = self.r
        old_q, self.q = self.q, r[n] >> 31
        divisor = r[m]
        value = (r[n] << 1 | self.t) & M32
        if old_q == self.m:
            result = value - divisor
            carry = int(result < 0)
        else:
            result = value + divisor
            carry = result >> 32
        r[n] = result & M32
        self.q ^= self.m ^ carry
        self.t = int(self.q == self.m)
