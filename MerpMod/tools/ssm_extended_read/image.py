"""Target values, linked patch images, and applying them to a ROM.

The metadata rules follow SharpTune, which applies MerpMod patches: end
addresses are inclusive, a "new" patch needs blank (FF) flash, and a 4-byte
replacement needs the expected old value.

Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later
"""
import hashlib
import pathlib
import re
import struct

HERE = pathlib.Path(__file__).resolve().parent
PROJECT = HERE.parent.parent
STOCK_SHA256 = {
    "A2TB000N": "2b205780fe90ad4c40475bf748a303f02663666ef1fa5c3099874d1c3f69ca68",
    "A2UI001L": "e12b2ff4db70f86208cb98529121a23072f1b7e703806e3eb4d8ca34eb5100dc",
}
CODE_WINDOW = (0xD7500, 0xD7900)
METADATA_ADDRESS = 0x80001000
OP_PATCH, OP_NEW_PATCH, OP_REPLACE = 0x12340002, 0x12340004, 0x12340003
OP_MOD_INFO, OP_END = 0x1234000D, 0x00090009
CHECKSUM_TABLE, CHECKSUM_ENTRIES, CHECKSUM_TOTAL = 0xFFB80, 17, 0x5AA5A55A


class ImageError(Exception):
    pass


def u32(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def load_target(name):
    text = (PROJECT / "Targets" / name / "SsmExtendedReadTarget.h").read_text()
    return {k: int(v, 16) for k, v in
            re.findall(r"^#define\s+(\w+)\s+\(0x([0-9A-Fa-f]+)\)", text, re.M)}


def load_stock_rom(path, name):
    rom = pathlib.Path(path).read_bytes()
    if hashlib.sha256(rom).hexdigest() != STOCK_SHA256[name]:
        raise ImageError(f"{path} is not the unmodified {name} ROM")
    return rom


class Image:
    """A linked .mot file: loaded bytes plus the patch records in its metadata."""

    def __init__(self, path):
        self.bytes = {}
        for line in pathlib.Path(path).read_text().split():
            size = {"S1": 2, "S2": 3, "S3": 4}.get(line[:2])
            raw = bytes.fromhex(line[2:])
            if raw[0] != len(raw) - 1 or sum(raw) & 0xFF != 0xFF:
                raise ImageError(f"bad S-record: {line}")
            if size:
                base = int.from_bytes(raw[1:1 + size], "big")
                for i, b in enumerate(raw[1 + size:-1]):
                    self.bytes[base + i] = b
        self.patches, self.replacements = [], []
        self._read_metadata()

    def slice(self, start, end):
        try:
            return bytes(self.bytes[a] for a in range(start, end))
        except KeyError as e:
            raise ImageError(f"metadata names {e.args[0]:08X}, which has no content") from None

    def _read_metadata(self):
        end = METADATA_ADDRESS
        while end in self.bytes:
            end += 1
        meta = self.slice(METADATA_ADDRESS, end)
        words = [u32(meta, i) for i in range(0, len(meta) - 3, 4)]
        i = words.index(OP_MOD_INFO)
        while i < len(words) and words[i] != OP_END:
            if words[i] in (OP_PATCH, OP_NEW_PATCH):
                self.patches.append((words[i] == OP_NEW_PATCH, words[i + 1], words[i + 2] + 1))
                i += 3
            elif words[i] == OP_REPLACE:
                self.replacements.append(tuple(words[i + 1:i + 4]))
                i += 4
            else:
                i += 1

    def apply(self, rom):
        """Returns (patched ROM without checksum correction, undo list)."""
        out, undo = bytearray(rom), []

        def put(address, data):
            undo.append((address, bytes(out[address:address + len(data)])))
            out[address:address + len(data)] = data

        for is_new, start, end in self.patches:
            if is_new and any(b != 0xFF for b in out[start:end]):
                raise ImageError(f"flash {start:08X}-{end - 1:08X} is not blank")
            put(start, self.slice(start, end))
        for address, old, new in self.replacements:
            if u32(out, address) != old:
                raise ImageError(f"{address:08X} holds {u32(out, address):08X}, not {old:08X}")
            put(address, struct.pack(">I", new))
        return bytes(out), undo


def remove(rom, undo):
    out = bytearray(rom)
    for address, data in reversed(undo):
        out[address:address + len(data)] = data
    return bytes(out)


def checksum_blocks(rom):
    for i in range(CHECKSUM_ENTRIES):
        entry = CHECKSUM_TABLE + 12 * i
        start, last = u32(rom, entry), u32(rom, entry + 4)
        if last > start:
            words = struct.unpack_from(f">{(last + 1 - start) // 4}I", rom, start)
            yield entry + 8, sum(words)


def fix_checksums(rom):
    out = bytearray(rom)
    for where, total in list(checksum_blocks(rom)):
        struct.pack_into(">I", out, where, CHECKSUM_TOTAL - total & 0xFFFFFFFF)
    return bytes(out)
