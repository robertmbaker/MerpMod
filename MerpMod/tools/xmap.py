"""Map addresses from a reference ROM to another ROM by matching instruction streams.

    python tools/xmap.py REF.bin NEW.bin 0xFFFF654C 0x0002FB4C ...
    python tools/xmap.py REF.bin NEW.bin --slot 0x0002B054 ...   (literal-pool slot: hooks)

Every place the reference loads the address from a literal pool is located in the new
ROM by the surrounding opcodes (displacements masked); each match votes. Unanimous
results with several votes are strong evidence, a split or single vote is not: confirm
those in the disassembly. GPL-3.0-or-later
"""
import collections, struct, sys

SPAN = (8, 12, 20, 32)


def load(p):
    d = open(p, "rb").read()[:0x100000]
    ops = struct.unpack(f">{len(d) // 2}H", d)
    # mask pc-relative and branch displacements, and immediates that hold offsets
    m = [o & 0xFF00 if o >> 12 in (9, 0xD) or o >> 8 in (0x89, 0x8B, 0x8D, 0x8F, 0xC7)
         else o & 0xF000 if o >> 12 in (0xA, 0xB) else o for o in ops]
    return d, ops, m


def slot_of(ops, i):
    return ((2 * i + 4) & ~3) + 4 * (ops[i] & 255)


def index(m, n):
    t = collections.defaultdict(list)
    for i in range(len(m) - n):
        t[tuple(m[i:i + n])].append(i)
    return t


def main():
    args = sys.argv[1:]
    slots = "--slot" in args
    args = [x for x in args if x != "--slot"]
    ref, rops, rm = load(args[0])
    new, nops, nm = load(args[1])
    want = [int(x, 16) for x in args[2:]]
    loads = collections.defaultdict(list)
    for i, o in enumerate(rops):
        if o >> 12 == 0xD:
            s = slot_of(rops, i)
            if s + 4 <= len(ref):
                loads[s if slots else struct.unpack_from(">I", ref, s)[0]].append(i)
    idx = {n: index(nm, n) for n in SPAN}
    for w in want:
        votes, sites = collections.Counter(), []
        for i in loads.get(w, []):
            got = set()
            for n in reversed(SPAN):
                for back in (n // 2, 0, n - 1):
                    if i - back < 0:
                        continue
                    hit = idx[n].get(tuple(rm[i - back:i - back + n]), ())
                    if len(hit) == 1:
                        j = hit[0] + back
                        s = slot_of(nops, j)
                        if s + 4 <= len(new):
                            got.add((s if slots else struct.unpack_from(">I", new, s)[0], 2 * j))
                if got:
                    break
            for v, at in got:
                votes[v] += 1
                sites.append(f"{2 * i:X}~{at:X}")
        print(f"{w:08X} -> " + (", ".join(f"{v:08X} x{c}" for v, c in votes.most_common(4)) or "no match")
              + f"   [{len(loads.get(w, []))} ref loads; {' '.join(sites[:4])}]")


if __name__ == "__main__":
    main()
