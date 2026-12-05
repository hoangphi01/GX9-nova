# GX9 port tools

Read-only, offline helpers for the GX9 port. Run them with `python3 -I` and pass the
firmware path as an argument (never run an interpreter from inside the firmware's folder).
The firmware image itself (`GX9__V*.bin`) is git-ignored and never committed.

| Tool | What it does |
|---|---|
| `gx9_updinfo.py` | Parse any Panasonic UPD image and list its components (offset, size, load dest, encryption flag, IV, plaintext hash). Model-agnostic (GX80 MC262, GX9 MC282, …). |
| `gx9_findkey.py` | Recover the per-model AES-5 key from a RAM/program dump, by SHA-256 fingerprint (`--fingerprint`) or by the UPD plaintext-hash oracle. The key is not in the package file — a dump is required. |

Examples:

```sh
python3 -I developer/tools/gx9/gx9_updinfo.py GX9__V15.bin

# once you have a RAM dump that covers the key region (GX9 fw1.4: RAM ~0x84750284):
python3 -I developer/tools/gx9/gx9_findkey.py GX9__V15.bin ramdump.bin \
    --fingerprint 527bb069f7940900d77f3878a71e9c8bc9a4ac39145a505a4b6fda83c331ac9b
```

`gx9_findkey.py` imports the project's AES-5 codec from `installer/gx80inst/aes5.py`
(it is key-agnostic and identical to the GX9 cipher). See
[../../docs/GX9-PORT.md](../../docs/GX9-PORT.md) for the full background.
