"""Check a local FocusLoot build. No network, game launch or configuration access."""
import argparse
from collections import Counter
from pathlib import Path
import re
import struct
import sys

HERE = Path(__file__).resolve().parents[1] / "src"
ROOT = HERE.parent

PLAYER_PED_ID = 0x6471F11FF69D8A77
HUD_NATIVES = {PLAYER_PED_ID, 0x6C660BB25792A0F9, 0x3374F13934AF2850, 0xF9F0FE6C20641BA6}
ADDON_EXPORTS = {"kerosene_addon_" + name for name in ("info", "init", "shutdown", "manifest")}
VICE_IMPORTS = set("""
    scriptRegister scriptUnregister scriptWait nativeInit nativeCall nativeExists
    keyboardHandlerRegister keyboardHandlerUnregister getGameVersion logLine
    getGameBase memRead getGameImage unloadHandlerRegister hookInstall hookRemove
    showNotification nativePush64 drawLine drawText
""".split())


def require(ok, message):
    if not ok:
        raise ValueError(message)


class PE:
    """Read file-backed PE32+ sections only. Never load a DLL or execute its code."""
    def __init__(self, path):
        self.name = path.name
        self.data = data = path.read_bytes()
        pe, = struct.unpack_from("<I", data, 60)
        magic, machine, count, self.timestamp = struct.unpack_from("<4sHHI", data, pe)
        size, flags, opt = struct.unpack_from("<HHH", data, pe + 20)
        require(data[:2] == b"MZ" and magic == b"PE\0\0" and machine == 0x8664
                and opt == 0x20B and size >= 112 + 14*8, f"{self.name}: expected x64 PE32+")
        self.dll = bool(flags & 0x2000)
        self.image_size, = struct.unpack_from("<I", data, pe + 24 + 56)
        self.directories = pe + 24 + 112
        self.sections = [struct.unpack_from("<IIII12xI", data, pe + 24 + size + 40*i + 8)
                         for i in range(count)]

    def directory(self, index):
        return struct.unpack_from("<II", self.data, self.directories + 8*index)

    def offset(self, rva, length=1, code=False):
        for _, start, size, raw, flags in self.sections:
            if start <= rva and rva + length <= start + size:
                pos = raw + rva - start
                require(pos + length <= len(self.data) and (not code or flags & 0x20000000),
                        f"{self.name}: truncated or non-code RVA {rva:#x}")
                return pos
        raise ValueError(f"{self.name}: unmapped RVA {rva:#x}")

    def read(self, fmt, rva):
        return struct.unpack_from(fmt, self.data, self.offset(rva, struct.calcsize(fmt)))

    def code(self, rva, length):
        pos = self.offset(rva, length, code=True)
        return self.data[pos:pos+length]

    def string(self, rva):
        pos = self.offset(rva)
        end = self.data.index(b"\0", pos, pos+512)
        return self.data[pos:end].decode("ascii")

    def imports(self):
        require(self.directory(13) == (0, 0), f"{self.name}: unexpected delayed imports")
        start, size = self.directory(1)
        result = {}
        for pos in range(start, start + size - 19, 20):
            desc = self.read("<5I", pos)
            if not any(desc):
                return result
            names = result.setdefault(self.string(desc[3]).lower(), set())
            thunk = desc[0] or desc[4]
            while True:
                value, = self.read("<Q", thunk)
                if not value:
                    break
                require(value < 2**32, f"{self.name}: unexpected ordinal import")
                names.add(self.string(value + 2))
                thunk += 8
        raise ValueError(f"{self.name}: missing or incomplete import table")

    def exports(self):
        base, _ = self.directory(0)
        count, _, names = self.read("<III", base + 24)
        return {self.string(self.read("<I", names + 4*i)[0]) for i in range(count)}


def constants():
    build = (HERE / "Build.h").read_text("utf-8-sig")
    highlight = (HERE / "Highlight.h").read_text("utf-8-sig")

    def extract(pattern, text=build):
        match = re.search(pattern, text, re.S)
        require(match, f"header format changed near {pattern}")
        return match[1]

    timestamp = int(extract(r"\bbuildId\s*=\s*(\w+)"), 0)
    submit = int(extract(r"\bsubmitRva\s*=\s*(\w+)"), 0)
    prefix = bytes(int(v, 0) for v in re.findall(r"0x\w+", extract(r"expected\[\]\s*=\s*\{(.*?)\}")))
    table = extract(r"checks\[\]\s*=\s*\{(.*?)\};")
    checks = [tuple(int(n, 0) for n in entry.split(","))
              for entry in re.findall(r"\{([^{}]+)\}", table)]
    require(len(prefix) == 16 and len(checks) >= 24 and len(checks) == table.count("{")
            and len({r for r, _, _ in checks}) == len(checks) and checks[0][0] == submit,
            "incomplete or duplicate Build.h checks")
    require((0x4DC3790, 36, 0xB8882DA0) in checks, "missing position layout check")
    require(checks[-3:] == [(0x2672220, 168, 0x721F8DB4), (0x55B0830, 38, 0x2DBE2BA7),
                            (0x51D0BC0, 445, 0x1938ADFF)], "missing wall query checks")
    switch = extract(r"\bsourceOf\(.*?switch\s*\(.*?\)\s*\{(.*?)default:", highlight)
    sites = {}
    for labels, kind in re.findall(r"((?:\s*case\s+0x\w+:\s*)+)return Source::(\w+);", switch):
        for label in re.findall(r"0x\w+", labels):
            sites[int(label, 0)] = kind
    require(len(sites) == switch.count("case") and
            Counter(sites.values()) == dict(Focus=3, Registered=2, End=3, Clear=2),
            "missing, duplicate or unrecognised sourceOf cases")
    return timestamp, submit, prefix, checks, sites


def verify_game(pe, timestamp, submit, prefix, checks, sites):
    require(pe.timestamp == timestamp and pe.image_size >= 0xAB56E38 + 8,
            f"{pe.name}: wrong game build or image size")
    require(pe.code(submit, len(prefix)) == prefix, f"{pe.name}: unexpected submit prologue")
    for rva, length, expected in checks:
        require(0 < length <= 1152, f"invalid fingerprint length at {rva:#x}")
        value = 2166136261
        for byte in pe.code(rva, length):
            value = ((value ^ byte) * 16777619) & 0xffffffff
        require(value == expected,
                f"{pe.name}: fingerprint {rva:#x} is {value:#x}, expected {expected:#x}")

    # sourceOf uses return addresses, immediately following a five-byte CALL.
    for site, kind in sites.items():
        opcode, displacement = struct.unpack("<Bi", pe.code(site - 5, 5))
        require(opcode == 0xE8, f"{pe.name}: no relative call before {site:#x}")
        target = site + displacement
        if site == 0x280715C:
            # The clear wrapper checks for null, zeroes the mask, then tail-jumps.
            head = bytes.fromhex("4885d27411c5f857c0c4c17c1100c5f877e9")
            stub = pe.code(target, len(head) + 5)
            require(kind == "Clear" and target == 0x28071B0 and stub.startswith(head)
                    and stub[-1] == 0xC3, f"{pe.name}: unexpected clear wrapper")
            target += len(head) + 4 + struct.unpack_from("<i", stub, len(head))[0]
        require(target == submit, f"{pe.name}: {kind} return {site:#x} points to {target:#x}")
    require(0x280715C in sites, "missing clear wrapper site")
    print(f"PASS {pe.name}: build {timestamp}, {len(checks)} fingerprints, "
          f"{len(sites)-1} direct calls and 1 clear tail jump")


def verify_plugin(plugin, loader, checks, sdk_path):
    require(plugin.dll and loader.dll, "expected a DLL for both ASI and ViceHook")
    imports = plugin.imports()
    require(set(imports) == {"vicehook.dll", "kernel32.dll", "msvcrt.dll"},
            f"unexpected ASI dependencies: {sorted(imports)}")
    used = imports["vicehook.dll"]
    require(used == VICE_IMPORTS, f"ViceHook import mismatch: {sorted(used ^ VICE_IMPORTS)}")
    available = loader.exports()
    optional = {"layerBegin", "layerEnd", "layerDraw", "layerFree", "inputClaim", "inputRelease"}
    require(all(name.encode() + b"\0" in plugin.data for name in optional),
            "missing optional ViceHook export names")
    print(f"INFO {loader.name}: {len(optional & available)}/{len(optional)} optional exports available")
    missing = used - available
    require(not missing, f"missing installed ViceHook exports: {sorted(missing)}")
    require(plugin.exports() == ADDON_EXPORTS, f"unexpected addon exports: {plugin.exports()}")
    manifest = struct.pack("<4I65s97s33sx", 0x314D414B, 212, 1, 1, b"local.focusloot",
                           "FocusLoot · 专注拾取".encode(), b"3.1.3-test")
    require(manifest in plugin.data, "missing or stale Kerosene addon manifest")
    # Older builds could resolve world and HUD functions by name at runtime.
    for name in ("worldGetAll", "mapMarkerAdd", "mapMarkerRemove", "getTextWidth",
                 "drawRect", "drawSprite"):
        require(name.encode() not in plugin.data, f"old interface {name} found in {plugin.name}")
    table = b"".join(struct.pack("<III", *row) for row in checks)
    require(table in plugin.data, f"{plugin.name}: stale or missing Build.h fingerprints")
    # Examine all alignments, including unaligned x64 immediate operands.
    sdk = sdk_path.read_text("utf-8")
    known = {int(key, 16) for key in re.findall(r"\(0x([a-fA-F0-9]+)ull", sdk)}
    require(len(known) >= 6000 and {PLAYER_PED_ID, 0xF9ACE1E1A64A83B4,
            0x3374F13934AF2850, 0xB6C9BC961EBC05DD} <= known, "incomplete ViceHook SDK")
    data = memoryview(plugin.data)
    hits = {key for i in range(8)
            for key, in struct.iter_unpack("<Q", data[i:i+(len(data)-i)//8*8]) if key in known}
    require(hits == HUD_NATIVES, f"native ID mismatch: {sorted(map(hex, hits ^ HUD_NATIVES))}")
    print(f"PASS {plugin.name}: 3 dependencies, {len(used)} installed ViceHook exports, "
          f"exact 4 of {len(known)} native IDs, addon ABI 1.1, no legacy scans or map markers")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--plugin", type=Path, default=ROOT / "build/FocusLoot.asi")
    parser.add_argument("--sdk", type=Path, default=ROOT / "SDK", help="ViceHook SDK folder")
    parser.add_argument("--loader", type=Path, required=True, help="Local ViceHook.dll")
    parser.add_argument("--image", action="append", type=Path, default=[],
                        help="Optional game or cached PE to verify (repeatable)")
    args = parser.parse_args()
    spec = constants()
    verify_plugin(PE(args.plugin), PE(args.loader), spec[3], args.sdk / "inc/natives.h")
    for path in args.image:
        verify_game(PE(path), *spec)


if __name__ == "__main__":
    try:
        main()
    except (OSError, KeyError, ValueError, struct.error) as error:
        sys.exit(f"FAIL {error}")
