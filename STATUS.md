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
| **Done** | Forked, cloned, renamed fork to `GX9-nova`. Studied how NOVA was built from the GX80 firmware. Statically analysed `GX9__V15.bin` (`developer/tools/gx9/`). **Built + ran the NOVA PC simulator** (renders correctly → portable-C half ports unchanged). Found the community GX9 work (flickering-star): GX9 1.4+1.5 fully decoded, key location + fingerprint known. Wrote `sdk/gx9.h` skeleton + re-discovery checklist. |
| **Blocked on** | The **GX9 AES-5 key value**. It is confirmed at RAM `0x84750284` and verified by fingerprint `527bb069…`, but **no one has published the 16 bytes**. Still needs a GX9 body over USB service mode, or someone's dump. |
| **Next step** | (a) Try to obtain the key value (ask flickering-star circles / find a dump); else (b) with a GX9 body, dump RAM over `04da:2370` near `0x84750284` and run `gx9_findkey.py` (fingerprint + oracle). Then decrypt `program` and start `sdk/gx9.h`. |

### Offline work — DONE (everything possible without a GX9 body)
- ☑ **Build + run the PC simulator** — compiles and renders the NOVA home screen on this
  machine → the portable-C half of NOVA ports unchanged.
- ☑ **Hunt the GX9 key** — located the community decode (flickering-star): exact key
  offset + fingerprint known; the key *value* is not published (the remaining blocker).
- ☑ **Phase 0 tooling** — `developer/tools/gx9/` (`gx9_updinfo.py`, `gx9_findkey.py`), tested.
- ☑ **Port scaffolding** — `developer/sdk/gx9.h` skeleton + `developer/docs/GX9-RE-CHECKLIST.md`.

Nothing more can progress offline. Everything below now waits on the GX9 AES key (→ a GX9
body, or a published dump).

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
- Community references: [`HNGSeries/lumix-g97-reverse`](https://github.com/HNGSeries/lumix-g97-reverse)
  (same SoC generation) and [`flickering-star/lumix-firmware-research`](https://github.com/flickering-star/lumix-firmware-research)
  (fully decoded GX9 1.4+1.5; key location/fingerprint, memory maps, USB protocol, policy flag
  `0x83f1801a`). GX9 runs **ThreadX on Cortex-A7**. 1.4 vs 1.5 differ in only 8 components.

## Tools (offline, read-only)
`developer/tools/gx9/gx9_updinfo.py` (UPD inspector) and `gx9_findkey.py` (AES key recovery
from a RAM dump, by fingerprint or oracle). PC simulator builds via the command in
[LESSONS.md](LESSONS.md).

## Rough roadmap
- **Phase 0** (now): static analysis + get the GX9 key → decrypt `program`.
- **Phase 1**: build NOVA's portable-C core against a stubbed GX9 `plat.h` in the PC simulator.
- **Phase 2**: locate GX9 install primitives (pubkey offset / policy flag, loader hook, load addr).
- **Phase 3**: write a GX9 SD loader + minimal "hello" RAM payload.
- **Phase 4**: re-discover hook sites + RAM map, port features incrementally.

## What is NOT in the repo
`GX9__V15.bin` (git-ignored, Panasonic's code, >100 MB) — download it yourself. No decrypted
firmware, no RAM dumps, no GX9 key.
