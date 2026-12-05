#!/usr/bin/env python3
"""Recover the per-model AES-5 content key for a Panasonic UPD image (read-only, offline).

The Lumix firmware cipher is 5-round AES-128-CBC (encMode=2). The 16-byte key is
NOT in the package file; it lives inside the decrypted `program`, so it must be
lifted from a RAM dump of a running camera (service USB 04da:2370) or supplied
directly. This tool, given a RAM/program dump, finds the key by either:

  1. --fingerprint <sha256hex>  : scan for a 16-byte window whose SHA-256 matches
     (the GX9 key fingerprint is published even though the key value is not:
      527bb069f7940900d77f3878a71e9c8bc9a4ac39145a505a4b6fda83c331ac9b).
  2. oracle (default): for each candidate 16-byte window, try to decrypt one
     encrypted component of the UPD and compare SHA-256(plaintext) to the hash
     stored in that component's directory record (record+0x1C).

Known GX9 location (fw 1.4): key at program-image offset 0x8d0284 / RAM 0x84750284.
Verify a found key over the WHOLE image with: gx9_decrypt-style check (oracle on
all components); the eep_ow_a / eep_ow_b pair share a plaintext hash — a free cross-check.

Usage:
    python3 -I gx9_findkey.py GX9__V15.bin ramdump.bin [--fingerprint HEX]
                              [--target program] [--step 4]

Requires the project's AES-5 codec (installer/gx80inst/aes5.py); the path is added
automatically when run from inside the repo.
"""
import sys, os, struct, hashlib, argparse

def _load_aes5():
    here = os.path.dirname(os.path.abspath(__file__))
    cand = os.path.normpath(os.path.join(here, "..", "..", "..", "installer", "gx80inst"))
    sys.path.insert(0, cand)
    try:
        import aes5
        return aes5
    except ImportError:
        sys.exit(f"could not import aes5 from {cand} (need installer/gx80inst/aes5.py)")

def records(data):
    count = struct.unpack_from("<I", data, 0x2E8)[0]
    out = []
    for i in range(count):
        at = 0x2EC + i * 0x5C
        name, rel, size, dest, flags, sha, iv, _ = struct.unpack_from("<12s4I32s16s16s", data, at)
        out.append({"name": name.split(b"\0")[0].decode("ascii", "replace"),
                    "off": rel + 512, "size": size, "flags": flags,
                    "sha": sha, "iv": iv})
    return out

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("image"); ap.add_argument("ramdump")
    ap.add_argument("--fingerprint", help="SHA-256 (hex) of the 16-byte key")
    ap.add_argument("--target", default="dram_sleep", help="component to test the oracle against")
    ap.add_argument("--step", type=int, default=4)
    a = ap.parse_args()

    data = open(a.image, "rb").read()
    ram = open(a.ramdump, "rb").read()
    aes5 = _load_aes5()
    recs = records(data)

    if a.fingerprint:
        want = a.fingerprint.lower()
        print(f"scanning {len(ram)} bytes for a 16-byte key with SHA-256 {want[:16]}... (step {a.step})")
        for off in range(0, len(ram) - 16, a.step):
            if hashlib.sha256(ram[off:off+16]).hexdigest() == want:
                print(f"MATCH key @ram+0x{off:x} = {ram[off:off+16].hex()}")
                return
        print("no fingerprint match"); return

    tgt = next((r for r in recs if r["name"] == a.target and r["flags"] == 3 and r["size"]), None)
    if not tgt:
        sys.exit(f"no encrypted component named {a.target!r}")
    ct = data[tgt["off"]:tgt["off"]+tgt["size"]]
    exp = tgt["sha"].hex()
    print(f"oracle = SHA-256(plaintext) of '{a.target}' ; scanning {len(ram)} bytes (step {a.step})...")
    for off in range(0, len(ram) - 16, a.step):
        key = ram[off:off+16]
        pt = aes5.cbc(ct, key, tgt["iv"], encrypt=False)
        if hashlib.sha256(pt).hexdigest() == exp:
            print(f"MATCH key @ram+0x{off:x} = {key.hex()}  (decrypts '{a.target}')")
            return
    print("no key found (try a different --target, smaller --step, or check the dump covers the key)")

if __name__ == "__main__":
    main()
