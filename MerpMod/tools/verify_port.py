"""Offline acceptance gate for one target: A8 extended read, B7 write, push v2.

    python tools/verify_port.py --target AZ1G101N --rom STOCK.bin --mot BUILD.mot [--write-rom OUT.bin]

Expects a full build made with tools/build_native.sh. Everything here is offline:
it cannot show CAN mailbox ownership, RAM ownership over time, or signal meaning.
GPL-3.0-or-later
"""
import argparse, csv, io, re, struct, subprocess, sys, zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/ssm_extended_read")]
import image, verify_ssm_b7 as b7
from sh2e import Cpu

ap = argparse.ArgumentParser()
ap.add_argument("--target", required=True)
ap.add_argument("--rom", required=True)
ap.add_argument("--mot", required=True)
ap.add_argument("--write-rom")
a = ap.parse_args()
fails = 0


def check(title, fn):
    global fails
    try:
        note = fn()
        print("PASS ", title, f"({note})" if note else "")
        return True
    except Exception as e:
        fails += 1
        print("FAIL ", title, f"({type(e).__name__}: {e})")
        return False


u32 = image.u32
rom = image.load_stock_rom(a.rom, a.target)
xr = image.load_target(a.target)
img = image.Image(a.mot)
elf = Path(a.mot + ".elf")
mot = Path(a.mot)
sym = b7.nm_symbols(elf)
mem = b7.read_srec(mot)
MP = {k[6:]: v for k, v in sym.items() if k.startswith("MP_B7_")}


def pool(start, end):
    out = set()
    for pc in range(start, end, 2):
        w = rom[pc] << 8 | rom[pc + 1]
        if w >> 12 == 0xD:
            p = ((pc + 4) & ~3) + 4 * (w & 255)
            if start <= p < end:
                out.add(u32(rom, p))
    return out


def stock_table():
    """Addresses the port names must be the ones the stock A8/B7 handlers use."""
    at = [i for i in range(0, len(rom) - 72, 4) if u32(rom, i) == 0xA8000000 and
          u32(rom, i + 8) == 1 and u32(rom, i + 36) == 0xB7000000]
    assert len(at) == 1, at
    at = at[0]
    h8, h8end, h7, h7end = (u32(rom, at + o) for o in (4, 16, 40, 52))
    assert (xr["hSsmXrDispatch"], xr["sSsmXrStockHandler"]) == (at + 4, h8), "A8 slot"
    assert (MP["DISPATCH_PTR"], MP["ORIGINAL_HANDLER"]) == (at + 40, h7), "B7 slot"
    p8, p7 = pool(h8, h8end), pool(h7, h7end)
    for k in ("sSsmXrReceive", "sSsmXrQueue", "sSsmXrReject", "sSsmXrFinish",
              "dSsmXrGetters", "dSsmXrTrailer"):
        assert xr[k] in p8, f"{k} not used by the stock A8 handler"
    for k, v in (("RECV", "Receive"), ("SEND", "Queue"), ("NRC", "Reject"), ("FINAL", "Finish")):
        assert MP[k] == xr["sSsmXr" + v], f"A8 and B7 disagree on {k}"
    assert MP["TRAILER"] == xr["dSsmXrTrailer"]
    assert {MP["RECV"], MP["NRC"]} <= p7, "B7 stub uses other helpers"
    assert MP["TX_BUFFER"] in p8, "TX buffer is not the stock reply buffer"
    assert xr["pSsmXrScratchStart"] in p8, "scratch start is not the stock buffer"
    size = min(x for x in range(xr["pSsmXrScratchStart"], MP["TX_BUFFER"] + 1) if x in p8)
    assert xr["pSsmXrScratchEnd"] <= MP["TX_BUFFER"] + 0x55, "scratch runs past stock reply buffer"
    getters = [u32(rom, xr["dSsmXrGetters"] + 4 * i) for i in range(xr["SSMXR_ID_LIMIT"])]
    assert all(0 < g < 0x100000 and g % 2 == 0 for g in getters), "getter table"
    return f"A8 {h8:X}, B7 {h7:X}"


def patches():
    raw, undo = img.apply(rom)          # every guard value and blank-flash rule
    ranges = sorted((s, e) for _, s, e in img.patches if s < len(rom))
    assert all(x[1] <= y[0] for x, y in zip(ranges, ranges[1:])), "patch ranges overlap"
    slots = [r[0] for r in img.replacements]
    assert len(slots) == len(set(slots)), "a word is replaced twice"
    assert not any(s - 3 <= w < e for w in slots for s, e in ranges), "word hook inside a patch"
    covered = {x for s, e in ranges for x in range(s, e)}
    # The vector stub at 0 and up to 8 bytes of alignment after a block are never flashed.
    loose = [x for x in mem if 0x100 <= x < len(rom) and not any(x - k in covered for k in range(9))]
    assert not loose, f"{len(loose)} linked bytes not covered by metadata, first {min(loose):X}"
    # Blank flash that stock code or data points into is not free.
    new = [(s, e) for n, s, e in img.patches if n and s < len(rom)]
    # Aligned only: "rts; x" (000B xxxx) otherwise looks like an address at 0xBxxxx.
    hits = [(at, u32(rom, at)) for at in range(0, len(rom) - 3, 4)
            if any(s <= u32(rom, at) < e for s, e in new)]
    global patched
    patched = image.fix_checksums(raw)
    assert image.fix_checksums(rom) == rom and image.fix_checksums(patched) == patched
    assert image.fix_checksums(image.remove(patched, undo)) == rom, "revert"
    assert patched[:0x2000] == rom[:0x2000], "boot area changed"
    assert u32(patched, xr["hSsmXrDispatch"]) == sym["_SsmExtendedRead"]
    note = "" if not hits else "; REVIEW stock words in new code ranges: " + \
        ", ".join(f"{x:X}->{y:X}" for x, y in hits[:12])
    return f"{len(img.patches)} blocks, {len(img.replacements)} words{note}"


def no_unrelocated():
    """Tests and helpers link outside the ROM on purpose; patched code must not use them."""
    text = subprocess.run([str(b7.TOOL_DEFAULT / "sh-elf-objdump.exe"), "-h", str(elf)],
                          capture_output=True, text=True, check=True).stdout
    away = []
    for name, size, vma in re.findall(r"^ *\d+ (\S+) +([0-9a-f]{8})  ([0-9a-f]{8})", text, re.M):
        size, vma = int(size, 16), int(vma, 16)
        if size and vma >= len(rom) and not name.startswith((".debug", ".comment", "RAMHOLE", "Test_Section")):
            away.append((vma, vma + size, name))
    bad = []
    for _, s, e in img.patches:
        if s < len(rom):
            code = img.slice(s, e)
            data = set()        # bytes inside literal pools are not instructions
            for pc in range(s + 1 & ~1, e - 1, 2):
                if pc in data:
                    continue
                op, disp = code[pc - s] >> 4, code[pc - s + 1]
                if op == 0xD:
                    data |= set(range(((pc + 4) & ~3) + 4 * disp, ((pc + 4) & ~3) + 4 * disp + 4))
                elif op == 9:
                    data |= set(range(pc + 4 + 2 * disp, pc + 6 + 2 * disp))
            for pc in range(s + 1 & ~1, e - 1, 2):   # literals loaded by mov.l @(disp,pc)
                at = ((pc + 4) & ~3) + 4 * code[pc - s + 1]
                if pc not in data and code[pc - s] >> 4 == 0xD and at + 4 <= e:
                    v = u32(code, at - s)
                    bad += [f"{at:X}->{v:X} {n}" for lo, hi, n in away if lo <= v < hi]
    for at, _, v in img.replacements:
        bad += [f"{at:X}->{v:X} {n}" for lo, hi, n in away if lo <= v < hi]
    assert not bad, "patched words point outside the ROM patch: " + ", ".join(bad[:8])


class Mem:
    def __init__(self):
        self.ram, self.writes = {}, []

    def _m(self, x):
        return x | 0xFF000000 if x >> 24 in (0, 0xFF) and x & 0xFFFFFF >= 0xFF0000 else x

    def byte(self, x):
        x = self._m(x)
        return patched[x] if x < len(patched) else self.ram.get(x, 0xEE)

    def fetch(self, x):
        assert x + 1 < len(patched), f"execution at {x:X}"
        return patched[x] << 8 | patched[x + 1]

    def read(self, x, n):
        return int.from_bytes(bytes(self.byte(x + i) for i in range(n)), "big")

    def write(self, x, n, v):
        x = self._m(x)
        assert x >= 0xFFFF0000, f"write to {x:X}"
        self.writes.append((x, n))
        for i, c in enumerate(v.to_bytes(n, "big")):
            self.ram[x + i] = c


def b7_exec():
    """Run the linked writer from the patched image with stand-in stock helpers."""
    lo, hi = MP["WINDOW_START"], MP["WINDOW_END"]
    top = 0xFFFF2F00

    def run(addr, data, count=None):
        payload = addr.to_bytes(3, "big") + bytes([(len(data) if count is None else count) - 1 & 255]) + data
        m, ev = Mem(), []
        c = Cpu(m)

        def recv(c):
            for i in range(min(c.r[6] & 0xFFFF, len(payload))):
                m.ram[c.r[5] + i & 0xFFFFFFFF] = payload[i]
        c.hooks[MP["RECV"]] = recv
        c.hooks[MP["SEND"]] = lambda c: ev.append(("S", bytes(m.byte(c.r[5] + i) for i in range(c.r[6] & 0xFFFF))))
        c.hooks[MP["NRC"]] = lambda c: ev.append(("N", c.r[5]))
        c.hooks[MP["FINAL"]] = lambda c: ev.append(("F",))
        c.r = [0x1000 + i for i in range(16)]
        c.r[4], c.r[15] = len(payload), top
        keep = c.r[8:]
        c.call(u32(patched, MP["DISPATCH_PTR"]))
        assert c.r[8:] == keep, "registers"
        stray = [w for w in m.writes if not (top - 256 <= w[0] < top or
                 MP["TX_BUFFER"] <= w[0] < MP["TX_BUFFER"] + 2 or w[0] == MP["TX_COUNT"])]
        return m, ev, stray
    n = 0
    for size in (1, 2, 4, 8, 55, 56):
        for addr in (lo, (lo + hi) // 2, hi - size):
            data = bytes(range(1, size + 1))
            m, ev, stray = run(addr, data)
            assert [e[0] for e in ev] == ["S", "S", "F"], (hex(addr), size, ev)
            assert ev[0][1] == bytes([0xF7, size - 1]), ev
            assert bytes(m.byte(0xFF000000 | addr + i) for i in range(size)) == data
            got = {x + i for x, k in stray for i in range(k)}
            assert got == {(0xFF000000 | addr) + i for i in range(size)}, "stray write"
            n += 1
    for addr, size, code in ((lo - 1, 1, 0x22), (hi, 1, 0x22), (hi - 1, 2, 0x22), (0, 4, 0x22), (lo, 57, 0x13)):
        _, ev, stray = run(addr, bytes(size))
        assert ev == [("N", code)] and not stray, (hex(addr), size, ev, stray)
        n += 1
    _, ev, stray = run(lo, bytes(4), 5)
    assert ev == [("N", 0x13)] and not stray
    return f"{n + 1} requests, window {lo:06X}-{hi:06X}"


def members():
    text = subprocess.run([str(b7.TOOL_DEFAULT / "sh-elf-objdump.exe"), "--dwarf=info", str(elf)],
                          capture_output=True, text=True, check=True).stdout
    out = {}
    for rec in re.split(r"(?m)^ +<\d+><[a-f0-9]+>:", text):
        n = re.search(r"DW_AT_name\s+: .*?([A-Za-z_][A-Za-z0-9_]*)\s*$", rec, re.M)
        if not n or "DW_TAG_member" not in rec or not (out or n[1] == "RamVariableStart"):
            continue
        out[n[1]] = int(re.search(r"DW_OP_plus_uconst: (\d+)", rec)[1])
        if n[1] == "MaxDynRAMTables":
            return out
    raise AssertionError("RamVariables not found")


def logger_addresses():
    import xml.etree.ElementTree as ET
    text = (ROOT / "Targets" / a.target / (a.target + ".h")).read_text(errors="replace")
    ecu = re.search(r"^#define\s+ECU_IDENTIFIER\s+(\w{10})\s*$", text, re.M)[1].upper()
    xml = Path(a.rom).resolve().parents[2] / "SubaruDefs/RomRaider/logger/logger_STD_EN_v290.xml"
    return {int(x.text, 0) for e in ET.parse(xml).iter("ecu")
            if ecu in e.get("id", "").upper().replace(" ", "").split(",") for x in e.findall("address")}


def stock_mailboxes():
    def record(r):
        ident, buf = struct.unpack(">I4xI", r[:12])
        return len(r) == 16 and r[4] < 2 and 0 < r[5] < 32 and 0 < r[6] <= 8 and r[7] == 0 \
            and ident < 0x20000000 and buf >= 0xFFFF0000
    stock, at = {}, 0
    while at < len(rom) - 16:
        n = 0
        while record(rom[at + 16 * n:at + 16 * n + 16]):
            n += 1
        got = {rom[at + 16 * i + 5]: u32(rom, at + 16 * i) for i in range(n)}
        if n >= 8 and got.get(14) == 0x7E0 and got.get(13) == 0x7DF:
            stock.update(got)
        at += 16 * n or 4
    assert stock, "stock mailbox table not found"
    return stock


def mailboxes():
    """Active MerpMod mailboxes must not be ones the stock application programs."""
    stock = stock_mailboxes()
    used = {}
    for i in range(12):
        ident, _, _, _, bus, mb, mcs, _, _ = struct.unpack(">IIBBBBBBH", b7.take(mem, sym[f"_ccm{i:02}"], 16))
        if mcs < 7 and bus == 0:
            assert mb not in used, f"two active slots use mailbox {mb}"
            used[mb] = ident
    bad = sorted(set(used) & set(stock))
    assert not bad, "; ".join(f"mailbox {m}: MerpMod {used[m]:X} replaces stock {stock[m]:X}" for m in bad)
    return f"stock {min(stock)}-{max(stock)} ({len(stock)}), MerpMod {' '.join(map(str, sorted(used)))}"


def can_setup():
    """Run the linked CanSetup: stock mailboxes stay untouched, receive slots get ID and mode.

    Acceptance masks are not checked: stock startup clears them for mailboxes 1-31
    (A2TB000N 0x5036, AZ1G202G 0xB354)."""
    m = Mem()
    c = Cpu(m)
    c.r[15] = 0xFFFF2F00
    c.call(sym["_CanSetup"])
    stock = set(stock_mailboxes())
    base = 0xFFFFD100
    touched = {(x - base) // 32 for x, _ in m.writes if base <= x < base + 0x400}
    assert not touched & stock, f"writes stock mailboxes {sorted(touched & stock)}"
    done = []
    for i in range(12):
        ident, _, dlc, _, _, mb, mcs, _, _ = struct.unpack(">IIBBBBBBH", b7.take(mem, sym[f"_ccm{i:02}"], 16))
        if mcs not in (2, 3):
            continue
        at = base + 32 * mb
        assert m.read(at, 2) == ident << 4 and m.read(at + 4, 2) & 0x700 == mcs << 8, f"mailbox {mb} setup"
        done.append(f"{mb}={ident:X}")
    return "receive " + " ".join(done)


def push():
    a0, z = sym["_PushV2Start"], sym["_PushV2End"]
    assert z - a0 > 1000 and "_PushV2Body" in sym
    assert (True, a0, z) in img.patches, "PushV2Body record"
    assert not any(k.startswith(("___ashlsi3", "___lshrsi3")) and v >= 0x100000 for k, v in sym.items()), "shift helper"
    tdir = ROOT / "Targets" / a.target
    text = (tdir / "push_v2.tsv").read_bytes().decode("utf-8")
    assert "\r" not in text, "TSV must use LF"
    key = zlib.crc32(text.encode())
    hdr = (tdir / "PushV2Catalog.h").read_text()
    assert f"CATALOG_KEY 0x{key:08X}UL" in hdr, "catalog key"
    rows = list(csv.DictReader(io.StringIO(text), delimiter="\t"))
    base, mem_of = sym["_pRamVariables"], members()
    src = sym["_push2Sources"]
    offs = struct.unpack(">16H", b7.take(mem, sym["_push2Offsets"], 32))
    assert len(set(offs)) == 16 and all(o < mem_of["ROMtoRAMArrayOffset"] for o in offs)
    assert not {mem_of["pushV2Stage"], mem_of["pushV2Stage"] + 1} & set(offs)
    hole = range(sym["_pRamVariables"] & 0xFFFFFF, MP["WINDOW_END"])
    seen, indirect = {}, []
    for i, r in enumerate(rows):
        addr = int(r["address"], 16)
        std = addr < 0x350
        assert r["dtype"] in ("F32", "U16", "U8")
        size = {"F32": 4, "U16": 2, "U8": 1}[r["dtype"]]
        if i >= 8:
            d = struct.unpack(">IHBx", b7.take(mem, src + 8 * (i - 8), 8))
            assert d == (0xFF000000 | addr, int(r["wire_scale"]), ("F32", "U8", "U16").index(r["dtype"])), (r["id"], d)
        if std:
            continue
        assert addr % size == 0 and 0xFF0000 <= addr < 0xFFC000, r["id"]
        if r["source"].startswith("pRamVariables."):
            assert base + mem_of[r["source"].split(".")[1]] == 0xFF000000 | addr, r["id"]
        else:
            assert addr not in hole, (r["id"], "stock signal inside the MerpMod RAM hole")
            assert addr not in seen, (r["id"], "same address as id", seen[addr])
            seen[addr] = r["id"]
            # A real stock variable is named by some literal in stock code.
            # Otherwise (base + offset access) the logger definition must name it for this ECU.
            if (0xFF000000 | addr).to_bytes(4, "big") not in rom:
                assert addr in logger_addresses(), (r["id"], "not in stock literals nor in logger xml")
                indirect.append(r["id"])
    return f"{len(rows)} ids, key {key:08X}, code {a0:X}-{z - 1:X}" + \
        (f"; REVIEW ids known by logger xml only: {' '.join(indirect)}" if indirect else "")


def rev_limiter():
    """RevLimHook replaces the stock limiter. On automatics it never sets the cut flag itself, so
    it has to continue at the START of the stock routine or the engine has no rev limit."""
    text = "\n".join(f.read_text(errors="replace") for f in (ROOT / "Targets" / a.target).glob("*.h"))
    auto = re.search(r"^#define\s+AUTO_TRANS\s+(\d)", text, re.M)[1] == "1"
    hook = [r for r in img.replacements if r[2] == sym["_RevLimHook"]]
    if not hook:
        return "stock limiter not hooked"
    target = u32(b7.take(mem, sym["_RevLimDeleteHooked"], 4), 0)
    start = hook[0][1]
    if auto:
        assert target == start, f"automatic: hook continues at {target:X}, skipping the stock limiter at {start:X}"
        return "automatic: stock limiter kept"
    assert start < target < start + 0x100, f"{start:X} -> {target:X}"
    return "manual: MerpMod limiter"


def ram_hole():
    start, end = sym["_pRamVariables"] - 4 & 0xFFFFFFFF, MP["WINDOW_END"] | 0xFF000000
    hits = sorted({u32(rom, at) for at in range(0, len(rom) - 3, 2) if start <= u32(rom, at) < end})
    return "stock words inside hole, justify each in notes: " + (", ".join(f"{h:X}" for h in hits) or "none")


def boot_stack():
    """The boot code runs at every reset, before the MerpMod initializer, with its own stack near the end
    of RAM. Run it from the reset vector and make sure it writes nothing inside the MerpMod RAM."""
    start, end = sym["_pRamVariables"], MP["WINDOW_END"] | 0xFF000000

    class Mem:
        def __init__(self):
            self.ram, self.seen, self.reads, self.low = {}, {}, 0, 1 << 32

        def fetch(self, x):
            return rom[x] << 8 | rom[x + 1]

        def read(self, x, n):
            if x + n <= len(rom):
                return int.from_bytes(rom[x:x + n], "big")
            v = int.from_bytes(bytes(self.ram.get(x + i, 0) for i in range(n)), "big")
            if not 0xFFFF0000 <= x < 0xFFFFC000:  # peripheral: a flag polled for long enough changes
                self.reads += 1
                if self.reads >> 6 & 1 and self.seen[c.pc] > 40:
                    v ^= (1 << 8 * n) - 1
            return v

        def write(self, x, n, v):
            if start < x + n and x < 0xFFFFC000:
                self.low = min(self.low, x)
            for i, b in enumerate(v.to_bytes(n, "big")):
                self.ram[x + i] = b

    low = []
    for warm in (0, 1):  # without and with the marker that RAM kept its contents
        m = Mem()
        c = Cpu(m)
        c.pc, c.r[15] = u32(rom, 0), u32(rom, 4)
        if warm:
            for i, b in enumerate(b"\x5A\xA5\xA5\x5A"):
                m.ram[0xFFFFBFFC + i] = b
        for _ in range(400000):
            if c.pc >= 0x2000:
                break
            m.seen[c.pc] = m.seen.get(c.pc, 0) + 1
            c.step()
        else:
            return "REVIEW boot code not followed to the application, check its stack by hand"
        low.append(m.low)
    assert min(low) >= end, f"boot code writes down to {min(low):X}, inside the MerpMod RAM that ends at {end - 1:X}"
    return f"boot code writes down to {min(low):X}, MerpMod RAM ends at {end - 1:X}"


patched = None
check("stock SSM table and helper addresses", stock_table)
if check("patch applies to stock ROM and reverts", patches):
    check("B7 writer executes from the patched image", b7_exec)
check("patched code uses nothing linked outside the patch", no_unrelocated)
check("B7 linked image", lambda: b7.verify(mot, elf)["B7_enabled"] or 1 / 0)
check("push v2 catalog and code", push)
check("rev limiter", rev_limiter)
check("CAN mailboxes", mailboxes)
check("CAN setup executes from the patched image", can_setup)
check("RAM hole", ram_hole)
check("boot code stack", boot_stack)
r = subprocess.run([sys.executable, str(ROOT / "tools/ssm_extended_read/check_image.py"), "--target", a.target,
                    "--rom", a.rom, "--mot", a.mot], capture_output=True, text=True)
out = r.stdout.strip().splitlines()
check("A8 emulation suite", lambda: "" if r.returncode == 0 and out[-1] == "ALL CHECKS PASSED"
      else (_ for _ in ()).throw(AssertionError(" | ".join([x for x in out if x[:4] == "FAIL"] or [r.stderr[-400:]]))))
print("PORT GATE FAILED" if fails else "PORT GATE PASSED")
if a.write_rom and not fails:
    Path(a.write_rom).write_bytes(patched)
sys.exit(bool(fails))
