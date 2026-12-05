/* GX9 firmware entry points — SKELETON for the port. Panasonic Lumix DC-GX9 (model MC282).
 *
 * THIS FILE IS NOT USABLE YET. It mirrors the shape of sdk/gx80.h so the GX9 port has a
 * target to fill in, but every firmware address below is a PLACEHOLDER marked TODO_GX9.
 * Nothing here is verified; do not build or run against these values.
 *
 * What IS known (from static analysis of GX9__V15.bin and community research,
 * see developer/docs/GX9-PORT.md and GX9-RE-CHECKLIST.md):
 *   - SoC runtime: ThreadX SMP on Cortex-A7 (string "ThreadX SMP/Cortex-A7/RVDS ... G5.6.1.5.1").
 *     Same ThreadX-like family as the GX80, so the kernel API SHAPE should match; addresses differ.
 *   - `program` component loads at UPD dest 0x00080000; the running ARM program image sits at
 *     service/RAM 0x83e80000 .. 0x847f0000 (0x970000 = 9,895,936 bytes).
 *   - postboot service starts: pb1 0x847f0000, pb2 0x84c30000, pb3 0x85370000, pb4 0x85390000,
 *     pb5 0x853b0000 ; loader3 at service 0x80000000.
 *   - AES-5 content key: image offset 0x8d0284 (RAM 0x84750284); value NOT public,
 *     SHA-256 fingerprint 527bb069f7940900d77f3878a71e9c8bc9a4ac39145a505a4b6fda83c331ac9b.
 *   - Service USB: 04da:2370, ops 0x9b (read16) / 0x9c (write16) / 0x38 (word) / 0x5c (block).
 *     Sanity probe: read16 @0x80208000 -> 0xfe2b.
 *   - Update-policy flag at RAM 0x83f1801a (0 = require signature, 1 = bypass ECDSA).
 *
 * Firmware analysed: 1.5.1 (header version 0x0151). Note 1.4 vs 1.5 differ in 8 components
 * (loader3, program, postboot1/2/5, eep_fix, osdover, usbcharge) — addresses are per-version.
 */
#pragma once
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;

#define TODO_GX9 0  /* every address below must be re-discovered from the decrypted GX9 program */

/* ---- file system (fill from the decrypted `program`) ---- */
/* FW(int,  fs_open,  TODO_GX9, ...);  */
/* FW(int,  fs_read,  TODO_GX9, ...);  */
/* FW(int,  fs_write, TODO_GX9, ...);  */
/* FW(int,  fs_close, TODO_GX9, ...);  */

/* ---- OS / timing / indicator ---- */
/* FW(void, os_sleep_ms,   TODO_GX9, u32 ms); */
/* FW(void, indicator_set, TODO_GX9, int id, int state); */

/* ---- kernel (ThreadX-like; shape like GX80, addresses TODO) ---- */
/* FW(int,  acre_tsk, TODO_GX9, const T_CTSK *pk); */
/* FW(int,  dly_tsk,  TODO_GX9, u32 ticks); */
/* FW(u32,  sys_ticks,TODO_GX9, void); */
/* FW(int,  get_pri,  TODO_GX9, int tskid, int *pri); */
/* FW(int,  chg_pri,  TODO_GX9, int tskid, int pri); */

/* ---- caches / IRQ (ARM-mode routines) ---- */
/* dcache_clean, icache_invalidate_all, irq_lock, irq_restore : TODO_GX9 */

/* ---- known layout constants (verified facts above; keep in sync with GX9-PORT.md) ---- */
#define GX9_PROGRAM_DEST      0x00080000u   /* UPD load destination of `program` */
#define GX9_PROGRAM_RAM       0x83e80000u   /* running program image base (service address) */
#define GX9_PROGRAM_SIZE      0x00970000u   /* 9,895,936 bytes */
#define GX9_AESKEY_IMG_OFF    0x008d0284u   /* AES-5 key offset inside the program image (fw 1.4) */
#define GX9_AESKEY_RAM        0x84750284u   /* ... same key at this service/RAM address */
#define GX9_POLICY_FLAG_RAM   0x83f1801au   /* 0 = signed required, 1 = bypass ECDSA */
#define GX9_USB_VID           0x04dau
#define GX9_USB_PID           0x2370u
