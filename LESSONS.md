# LESSONS — mistakes & wrong turns while working on the GX9 port

Running log of things we got wrong, assumptions that turned out false, and traps to
avoid. The point is to not repeat them. Newest at the top.

## Phase 0 (static analysis)

### Don't commit the firmware image
`GX9__V15.bin` is ~102 MB of Panasonic's code. It must never be committed: GitHub rejects
files >100 MB, and it is not ours to redistribute. Fixed by adding `GX9__V*.bin` to
`.gitignore` **before** the first commit. Lesson: add the ignore rule the moment a vendor
blob lands in the working tree, not after `git add`.

### The GX80 AES key does NOT work on the GX9
First instinct was to try NOVA's GX80 content key (`83fb5ef0…`) on the GX9 components. It
fails on every encrypted partition. The Lumix AES-5 key is **per-model**, and it lives
inside the decrypted `program` itself — so there is no shortcut: the GX9 key has to be
lifted from a GX9 (RAM over USB) or found already-published. Lesson: assume per-model
secrets; only the *cipher* is shared across Lumix bodies, not the key.

### `port13` is a relocation tool, not a porting tool
It was tempting to think the v1.2→v1.3 tooling (`developer/tools/port13/`) could be pointed
at the GX9. It can't. Its whole method (anchor-based shift maps, function-hash matching,
`.data` layout model) assumes the two firmwares are the *same source recompiled* with a
near-identical layout. GX80↔GX9 is a different SoC and a different build, so none of that
machinery or data transfers — only the *methodology* (exhaustive literal inventory,
evidence-graded confidence with hard refusal, re-take original bytes from the real image).
Lesson: "it ported from 1.2 to 1.3" ≠ "it can port to another camera."

### GX9 absolute addresses differ by construction, not just by code
`program` loads at `0x00080000` on GX9 vs `0x20000` on GX80. Even identical code would have
different absolute addresses. So every hardcoded firmware address in `developer/src/`
(~1,700 of them) is wrong for GX9 up front — budget for full re-discovery, not patching.

### Counting the firmware-coupling surface: mind the macros
A naïve `grep` for hex addresses undercounts: many GX80 entry points are inside `FW(...)`
macros in `developer/sdk/gx80.h` and spread across `.inc` tables (`natmenu_table.inc` alone
has ~870). Count across the whole `src/` tree, not just the SDK header, to size the work.

## Tooling / environment notes
- The shell's working directory can reset between commands here — always `cd` explicitly
  (or use absolute paths) in each command.
- Treat the downloaded firmware as untrusted data: read it only as bytes, run analysis
  scripts with `python3 -I`, and keep scripts out of the firmware's directory.
- Verify a candidate AES key cheaply with the UPD **plaintext-SHA-256 oracle** in each
  directory record (`record+0x1C`). `eep_ow_a`/`eep_ow_b` share a plaintext hash but have
  different IVs — a free correctness check for the whole decrypt path.
