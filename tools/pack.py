#!/usr/bin/env python3
"""Pack stub.exe + ProbablyStolenMod.dll into single-file dist/ProbablyStolenMod.exe.
Verifies zero dynamic MinGW runtime imports, sets Medium integrity label, and optionally syncs ModHub.
"""
import hashlib, os, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STUB_PATH = os.path.join(ROOT, "build", "stub.exe")
DLL_PATH = os.path.join(ROOT, "build", "ProbablyStolenMod.dll")
OUT_DIR = os.path.join(ROOT, "dist")
OUT_PATH = os.path.join(OUT_DIR, "ProbablyStolenMod.exe")
MARKER = b"PROBABLYSTOLENMOD_PAYLOAD_v1"
DYNAMIC_MINGW = ("libwinpthread-1.dll", "libgcc_s_seh-1.dll", "libstdc++-6.dll")


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def pe_imports(path: str):
    with open(path, "rb") as fh:
        data = fh.read()
    if len(data) < 0x40 or data[:2] != b"MZ":
        raise RuntimeError(f"Not a PE file: {path}")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if pe + 24 > len(data) or data[pe:pe + 4] != b"PE\0\0":
        raise RuntimeError(f"Bad PE header: {path}")
    _machine, nsections = struct.unpack_from("<HH", data, pe + 4)
    opt_size = struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    dd_off = opt + (112 if magic == 0x20B else 96)
    imp_rva, _ = struct.unpack_from("<II", data, dd_off + 8)
    if not imp_rva:
        return []
    sec_off = opt + opt_size
    sections = []
    for i in range(nsections):
        off = sec_off + i * 40
        vsize, va, raw_size, raw_ptr = struct.unpack_from("<IIII", data, off + 8)
        sections.append((va, max(vsize, raw_size), raw_ptr))

    def rva_to_off(rva: int) -> int:
        for va, size, raw_ptr in sections:
            if va <= rva < va + size:
                return rva - va + raw_ptr
        raise RuntimeError(f"RVA {rva:#x} outside sections in {path}")

    def read_cstr(off: int) -> str:
        end = data.find(b"\0", off)
        return data[off:end].decode("ascii", "replace") if end >= 0 else ""

    names = []
    desc = rva_to_off(imp_rva)
    while desc + 20 <= len(data):
        orig_first, _ts, _fc, name_rva, first_thunk = struct.unpack_from("<IIIII", data, desc)
        if not orig_first and not name_rva and not first_thunk:
            break
        names.append(read_cstr(rva_to_off(name_rva)))
        desc += 20
    return names


def check_static(path: str):
    imps = pe_imports(path)
    bad = [n for n in imps if n.lower() in DYNAMIC_MINGW]
    if bad:
        raise RuntimeError(f"Dynamic MinGW runtime imported by {path}: {', '.join(sorted(set(bad)))}")
    print(f"[static-check] OK  {os.path.basename(path)} ({len(imps)} system DLL imports)")


def ensure_medium_integrity(path: str):
    r = subprocess.run(["icacls", path, "/setintegritylevel", "Medium"],
                       capture_output=True, text=True, timeout=30)
    if r.returncode == 0:
        print(f"[pack] integrity label: Medium ({os.path.basename(path)})")
    else:
        print(f"[pack][warn] icacls failed: {r.stderr.strip() or r.stdout.strip()}", file=sys.stderr)


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    if not os.path.isfile(STUB_PATH):
        raise RuntimeError(f"Missing stub: {STUB_PATH}")
    if not os.path.isfile(DLL_PATH):
        raise RuntimeError(f"Missing DLL: {DLL_PATH}")

    check_static(STUB_PATH)
    check_static(DLL_PATH)

    stub = open(STUB_PATH, "rb").read()
    dll = open(DLL_PATH, "rb").read()
    out = stub + MARKER + struct.pack("<Q", len(dll)) + dll
    with open(OUT_PATH, "wb") as fh:
        fh.write(out)

    ensure_medium_integrity(OUT_PATH)
    check_static(OUT_PATH)
    print(f"[pack] ProbablyStolenMod.dll = {len(dll):,} B  sha256={sha256_file(DLL_PATH)[:16]}")
    print(f"[pack] stub.exe              = {len(stub):,} B")
    print(f"[pack] Output EXE            = {OUT_PATH} ({len(out):,} B)  sha256={sha256_file(OUT_PATH)[:16]}")

    if os.environ.get("MODHUB_SKIP_SYNC") != "1":
        hub_build = os.path.normpath(os.path.join(ROOT, "..", "整合", "tools", "build.py"))
        if os.path.isfile(hub_build):
            print("[pack] Syncing ModHub bundle...")
            r = subprocess.run([sys.executable, hub_build, "--use-existing-dlls", "--auto-snapshot"], check=False)
            if r.returncode != 0:
                print(f"[pack][warn] ModHub sync returned rc={r.returncode}", file=sys.stderr)


if __name__ == "__main__":
    main()
