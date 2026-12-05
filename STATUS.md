# STATUS — NOVA → GX9 port

Quick catch-up on where this fork stands. For the deep dive see
[developer/docs/GX9-PORT.md](developer/docs/GX9-PORT.md); for mistakes/pitfalls see
[LESSONS.md](LESSONS.md).

**Last updated:** 2026-12-05

## What this repo is
Fork of [`frxncyyy/nova`](https://github.com/frxncyyy/nova) (origin
`hoangphi01/GX9-nova`, upstream `frxncyyy/nova`). Upstream NOVA is a RAM-resident
firmware add-on for the Lumix **GX80/GX85/GX7 Mark II** (model `MC262`, fw 1.2/1.3).
**Our goal:** port it to the Lumix **GX9** (model `MC282`).

## Current phase: Phase 0 — static firmware analysis (no hardware)

| | |
|---|---|
| **Done** | Forked, cloned, renamed fork to `GX9-nova`. Studied how NOVA was built from the GX80 firmware (install prep + runtime hooks + v1.2→v1.3 port method). Statically analysed `GX9__V15.bin`. Identified how the AES key is obtained and mapped the GX9 specifics from community research. |
| **Blocked on** | The **GX9 AES-5 content key** — needed to decrypt `program`/`postboot*`. Cannot be obtained purely offline; needs a GX9 body over USB service mode, or a published key/dump. |
| **Next step** | (a) Hunt for a community-published GX9 key / RAM dump; else (b) with a GX9 body, read decrypted RAM over `04da:2370` near RAM `0x84750284` (adjust for fw 1.5.1) and lift the 16-byte key; verify with the plaintext-SHA-256 oracle. |

## Key facts established
- **GX9 UPD container == GX80's** → installer packaging/verify/sign machinery reuses; only
  model code, key and patch offsets change.
- **GX9 `program` loads at `0x00080000`** (GX80: `0x20000`) → all GX80 absolute addresses
  are wrong for GX9; must be re-discovered.
- **Cipher is 5-round AES-128-CBC** = exactly NOVA's `installer/gx80inst/aes5.py` → reused as-is.
- **AES key lives inside the decrypted `program`**; on GX9 at image offset `0x8d0284`
  (fw 1.4; ours is 1.5.1, so version-shifted).
- **Service USB protocol `04da:2370` op `0x9b`/`0x9c`** is what NOVA's installer already
  speaks (`installer/project/gx80_policy_probe.py`) → reusable for the key dump.
- Community reference: [`HNGSeries/lumix-g97-reverse`](https://github.com/HNGSeries/lumix-g97-reverse)
  (same SoC generation, documents GX9 offsets). GX9 also has an update-policy
  bypass-signature flag at RAM `0x83f1801a`.

## Rough roadmap
- **Phase 0** (now): static analysis + get the GX9 key → decrypt `program`.
- **Phase 1**: build NOVA's portable-C core against a stubbed GX9 `plat.h` in the PC simulator.
- **Phase 2**: locate GX9 install primitives (pubkey offset / policy flag, loader hook, load addr).
- **Phase 3**: write a GX9 SD loader + minimal "hello" RAM payload.
- **Phase 4**: re-discover hook sites + RAM map, port features incrementally.

## What is NOT in the repo
`GX9__V15.bin` (git-ignored, Panasonic's code, >100 MB) — download it yourself. No decrypted
firmware, no RAM dumps, no GX9 key.
