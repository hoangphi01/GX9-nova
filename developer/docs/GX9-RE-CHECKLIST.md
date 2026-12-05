# GX9 re-discovery checklist

Everything that is GX80/firmware-specific in NOVA and must be re-found for the GX9, grouped
so it can be ticked off. The portable-C half of NOVA (renderer, menu engine, LUT/colour math,
film DB, i18n) needs none of this — it builds and runs unchanged (verified: the PC simulator
compiles and renders on this machine). See [GX9-PORT.md](GX9-PORT.md) for context and the
known GX9 facts, and `developer/sdk/gx9.h` for the target header skeleton.

Legend: ☐ todo · ◐ partially known (value in `sdk/gx9.h` / GX9-PORT.md) · ☑ done

## 0. Prerequisite — decrypt the GX9 `program`
- ☐ Obtain the GX9 AES-5 key (RAM dump near `0x84750284`, or a published key). Verify with
  fingerprint `527bb069…` and the `eep_ow_a`/`eep_ow_b` oracle. Blocks everything below.
- ☐ Decrypt `program` + `postboot1/2/5` to plaintext; load into a disassembler (ARMv7/Thumb-2).

## 1. Kernel / loader API  (→ `sdk/gx9.h`, ~16 entries)
- ☐ file system: `fs_open/read/write/close`
- ☐ OS: `os_sleep_ms`, `indicator_set` (status LED)
- ☐ kernel: `acre_tsk`, `dly_tsk`, `sys_ticks`, `get_pri`, `chg_pri`
- ☐ caches: `dcache_clean`, `icache_invalidate_all` (+ inner-shareable variants for 4 cores)
- ☐ IRQ: `irq_lock`, `irq_restore`
- ☐ loader status struct address; TCB array base + stride + magic (GX80: `0x01d004b4`/`0x144`/`'THRD'`)

## 2. Loader contract (payload boot)
- ◐ program load/run addresses known (`GX9_PROGRAM_*`); ☐ free-RAM region for the NOVA payload
  (GX80 used `0x800000`, tail below the SD monitor), ☐ GXLD-equivalent header + entry convention,
  ☐ FAR/NOLOAD region bounds.

## 3. Hook sites + trampoline ABI  (GX80 had ~20; `tramp.S`, `fw.c`, ENGINEERING-NOTES)
- ☐ key scan (always-on hook) + original bytes
- ☐ present/compositor (HUD) · ☐ image-engine push (Live LUT / tone / WB)
- ☐ touch · ☐ UI message loop · ☐ Fn executor · ☐ lens drive
- ☐ video: 29:59 limit, open-gate, 4K24p, Synchro Scan, Auto-ISO
- ☐ grain builders · ☐ Cinelike style labels/icons · ☐ theme typeface/layout · ☐ webcam encoder cb
- For each: the exact address, the original bytes (for the refuse-check), and the register ABI.

## 4. RAM map  (→ GX9 equivalent of `gx80_state.h`, ~60 addresses)
- ☐ settings working-copy base · ☐ key/event structs · ☐ OSD front/back buffers + stride
- ☐ live-view memory-mode flag · ☐ memory-pool descriptors · ☐ per-feature capability words

## 5. Native menu model  (→ GX9 `natmenu_table.inc`, the single largest artifact; GX80 ~870 addrs)
- ☐ page-table addresses · ☐ L1/L2 commit handlers · ☐ string/value getters
- ☐ all menu item + command ids · ☐ Photo Style rows/families + refresh words

## 6. Install primitives  (installer side; UPD container already matches — see GX9-PORT.md)
- ◐ AES-5 key (see §0) · ◐ update-policy bypass flag `0x83f1801a`
- ☐ UPD pubkey-verifier offset in `program` (GX80: file `0x63b8d2`) · ☐ loader hook site
  (GX80: `~0x1a7ee0`) · ☐ a GX9 SD loader blob (no published source — likely written fresh)
- ☐ service USB opcodes confirmed on GX9 (`0x9b/0x9c/0x38/0x5c`); ☐ region/battery words

## 7. Version fingerprint + safety
- ☐ GX9 `fwid.h` equivalent: distinguishing words per firmware (1.4 vs 1.5) for inert-on-wrong-fw
- ☐ warm-restart unhook catalogue (original bytes per patch site), mirroring `unhook_tab.inc`

---
**Order of attack:** §0 → disassemble → §1 (sdk/gx9.h) → §2 + a minimal RAM-only "hello"
payload → §3/§4 incrementally (key scan → display → LUT → menu → video) → §5 → §6 install.
Each firmware write guarded by an original-byte check and the warm-restart journal, exactly as
on the GX80.
