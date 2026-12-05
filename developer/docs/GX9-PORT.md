# NOVA → Panasonic GX9 (DC-GX9 / DMC-GX9, model code `MC282`) — port notes

Working notes for porting NOVA from the GX80/GX85/GX7 Mark II to the **GX9**.
Status: **Phase 0 (static firmware analysis), in progress.** No hardware touched,
no GX9 code written yet. See the study in the plan file for the full background on
how NOVA was built from the GX80 firmware and why most of it must be re-discovered
for a different model.

Source image analysed: `GX9__V15.bin` (Panasonic update package, **not committed** —
git-ignored via `GX9__V*.bin`; it is Panasonic's code and >100 MB).

## Phase 0 findings (static, from the stock update package)

### The UPD container is identical to the GX80's
The GX9 package uses the **same `UPD\0` container** the GX80 installer already parses
(`installer/gx80inst/rebuild.py:records`). Every structural check passes on `GX9__V15.bin`:

| Field | GX9 value |
|---|---|
| magic @0x00 | `UPD\0` |
| model code @0x0c | `MC282` (GX80 = `MC262`) |
| header len / fmt rev @0x04 | 512 / 512 |
| header-version @0x1c | `0x0151` (firmware **1.5.1**) |
| body len @0x3c | `len(file) − 512` ✓ |
| outer CRC32 @0x40 | `0xaf368de2` over `data[512:]` ✓ |
| repeated header @0x2a0 | matches `data[:0x40]` ✓ |
| inner vendor marker @0x200 | `panasonic\0\0\0` ✓ |
| component count @0x2e8 | **36** |
| directory | 36 × `0x5c`-byte records from `0x2ec`, struct `<12s4I32s16s16s` |

**Consequence:** the installer's packaging/verify/sign machinery transfers to GX9 —
UPD directory parse, outer CRC32, component SHA-256 in `record+0x1C`, CBC IV in
`record+0x3C`, ECDSA P-256 signing — only the **model code, content key, and the
patch offsets** change. `flags==3` = AES-5-CBC encrypted, `flags==2` = plaintext
(same convention as GX80).

### Component map (36 components)
NOVA targets the **RTOS core** (`program` + `postboot*`), exactly as on the GX80.
GX9 additionally carries a **second, Linux subsystem** (`zimage`/`rootfs*`/`apu_*`)
that NOVA does not need to touch.

| Component | dest addr | size | enc |
|---|---|---|---|
| loader1/2/3 | `0x0000`/`0x1000`/`0x9000` | 4K/32K/40K | yes |
| **program** | **`0x00080000`** | 9,895,936 | yes |
| postboot1 | `0x00c40000` | 4,456,448 | yes |
| postboot2 | `0x01080000` | 7,602,176 | yes |
| postboot3/4 | `0x017c0000`/`0x017e0000` | 128K each | yes |
| postboot5 | `0x01800000` | 1,835,008 | yes |
| osdover | `0x01e00000` | 8,781,824 | yes |
| osddata | `0x02660000` | 9,699,328 | yes |
| (Linux) zboot/dtb/zimage | `0x031e0000`… | 2K/4K/2.5M | yes |
| (Linux) rootfs1/2 | `0x03480000`/`0x03880000` | 4M/12M | yes |
| (Linux) apu_boot/apu_inst | `0x04480000`/`0x044c0000` | 256K/11K | yes |
| focus_selec | `0x04500000` | 33,554,432 | yes |
| eep_*/wifi/nfc/history/… | various | — | mix (many plaintext) |

**Key difference from GX80:** `program` loads at **`0x00080000`**, not `0x20000`.
So the linked-address base is `0x80000` and the file→linked mapping is
`linked = file_offset_within_program + 0x80000`. Every GX80 absolute address is
therefore wrong for GX9 by construction, independent of code differences.

### Blocker #1 — the AES-5 content key is different
The GX80 content key (`83fb5ef0c369cfa8961284c73fc82090`,
`installer/gx80inst/rebuild.py:19`) does **not** decrypt any GX9 `flags==3` component:
decrypting with it and comparing `SHA-256(plaintext)` to the directory hash fails for
every component, and the plaintext heads are not valid ARM/Thumb. **GX9 uses its own
AES-5 key**, which must be recovered before any GX9 component can be read.

Useful lever for verifying a candidate key: `eep_ow_a` and `eep_ow_b` share the same
directory plaintext hash (`8c58aa21b619f18c…`) but different IVs — so the correct key
must decrypt both to the *same* plaintext. That is a cheap oracle for a key search.

The AES-5 codec itself (5-round AES-128-CBC, `installer/gx80inst/aes5.py`) is key-
agnostic and reused as-is.

### How the GX80 key was obtained — and how to get the GX9 one
NOVA did **not** break the key. The 5-round AES-128-CBC scheme (`encMode=2`) is the
long-known Panasonic Lumix firmware cipher; NOVA's `aes5.py`/`rebuild.py` are ports of
community research tools (`panasonic_aes5.c`, `tz30_control_verify.py`; see the
`research doc` / `GX80_MOD_STATUS.md` references in `rebuild.py:19`, `package.py:18`).
The cipher is standard; **the per-model 16-byte key is the only secret, and it lives
inside the decrypted `program` itself** — a chicken-and-egg that is broken on hardware,
not offline:

1. The camera decrypts `program` into RAM at boot.
2. Over the **service USB dispatcher `04da:2370`** (opcodes `0x9b` read-16 / `0x9c`
   write-16 — the *same* dispatcher NOVA's installer already speaks in
   `installer/project/gx80_policy_probe.py`), read the decrypted RAM and lift the key
   from its fixed offset in the program image.
3. Verify the candidate key with the **plaintext-SHA-256 oracle** already present in the
   UPD directory (`record+0x1C`) — exactly the `eep_ow_a`/`eep_ow_b` check noted above —
   then decrypt every component offline.

**This is directly reusable for GX9 and much is already mapped by the community**
(`HNGSeries/lumix-g97-reverse`, whose author also contributed to NOVA). Concrete GX9
facts from that write-up (GX9 firmware **1.4**; ours is **1.5.1**, so version-shifted):
- GX9 AES key at **program-image offset `0x8d0284`** (runtime RAM `0x84750284`); runtime
  copy also at `0x05ed1c28`. Cipher confirmed as the 5-round variant "per GX9 docs" —
  i.e. exactly NOVA's `aes5.py`.
- GX9 program image in RAM `0x83e80000 … 0x847f0000` (`0x970000` = 9.4 MB, matches our
  `program` size `9,895,936`).
- `0x9b @0x80208000 → fe2b` on GX9; RAM holds decrypted ARM Thumb-2.
- GX9 **update-policy flag `0x83f1801a`** (0 = require signature, 1 = bypass ECDSA) — a
  possible alternate install path (write RAM to bypass signing instead of patching the
  pubkey).
- Someone ("flickering-star") reportedly dumped GX9 at ~1900 reads/session and **GX9
  plaintext came from RAM** — so a GX9 key/plaintext may already exist in the community;
  worth locating before doing our own hardware dump.

**Bottom line:** getting the GX9 key needs a GX9 body + USB service mode (or a published
GX9 key/dump). It cannot be done purely offline from `GX9__V15.bin` alone. But the
method, the USB protocol, the cipher, and even the approximate key offset are all known.

### Update — GX9 is already fully decrypted by the community (key value not published)
[`flickering-star/lumix-firmware-research`](https://github.com/flickering-star/lumix-firmware-research)
(unmaintained archive) reports **both GX9 1.4 and 1.5 decoded completely** — all 35 nonempty
components match their UPD plaintext hashes — using five-round AES-128-CBC, i.e. exactly NOVA's
`aes5.py`. Concrete facts from `docs/gx9-firmware-decryption.md` and the `evidence/*.json`:
- **Key confirmed at image offset `0x8d0284` / RAM `0x84750284`**; its **value is NOT published**
  (only the SHA-256 fingerprint `527bb069f7940900…`, and the RAM dump that holds it is withheld).
  So the blocker stands, but the location and a verifier are now exact.
- Runtime is **ThreadX SMP on Cortex-A7** ("…RVDS Version G5.6.1.5.1") — same family as the GX80,
  so the kernel-API *shape* should carry over even though addresses don't.
- Program image RAM `0x83e80000..0x847f0000`; postboot service starts pb1 `0x847f0000`,
  pb2 `0x84c30000`, pb3 `0x85370000`, pb4 `0x85390000`, pb5 `0x853b0000`; loader3 `0x80000000`.
- **1.4 vs 1.5 differ in only 8 components** (`loader3`, `program`, `postboot1/2/5`, `eep_fix`,
  `osdover`, `usbcharge`); the other 27 are byte-identical. Our image is **1.5.1**.
- GX9 **update-policy flag `0x83f1801a`** (0 = require signature, 1 = bypass ECDSA) — a possible
  alternate install route. P-256 signatures verify against the pubkey in the 1.4 program.
- Panasonic's 1.4 download 404s but is mirrored (TousLesDrivers); `GX9__V14.bin` SHA-256
  `e26e4b42…`, our `GX9__V15.bin` SHA-256 `c08354c9…`.
- A GX9-specific offline decoder exists in that repo (`tools/gx9_update_decode.py`) but needs the
  (unpublished) `--main-ram` dump that contains the key.

These facts are mirrored into `developer/sdk/gx9.h` as known constants, and the full re-discovery
list is in [GX9-RE-CHECKLIST.md](GX9-RE-CHECKLIST.md).

## Open items / next steps
1. **Recover the GX9 AES-5 content key** (Phase 0 blocker). In order of effort:
   (a) search the community for a published GX9 key or plaintext dump (flickering-star /
   g97-reverse circles); (b) with a GX9 body, read decrypted RAM over `04da:2370` near
   RAM `0x84750284` (adjusted for fw 1.5.1) and lift the 16 bytes; (c) verify any
   candidate with the `eep_ow_a`/`eep_ow_b` oracle (or g97's `lumix_decrypt.py --find-key`).
2. Once decryptable: carve `program` + `postboot1/2` to plaintext, load into a
   disassembler, and start the GX9 equivalent of `developer/sdk/gx80.h` — the first
   kernel entry points (file API, task create, cache ops, IRQ lock).
3. Locate the install primitives (UPD pubkey-verifier offset, a loader hook site, a
   free-RAM load address for the NOVA payload) — Phase 2, needs care / hardware.

## Tooling
Read-only, offline helpers live in [`developer/tools/gx9/`](../tools/gx9/):
- `gx9_updinfo.py` — parse any UPD image and list components (used for the Phase 0 analysis above).
- `gx9_findkey.py` — recover the AES-5 key from a RAM/program dump by fingerprint or UPD oracle.

The NOVA **PC simulator** also builds and runs on this machine (proves the portable-C half ports
unchanged); see [LESSONS.md](../../LESSONS.md) for the one-off fix the stale build script needed.
