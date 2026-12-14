| File | What changed |
|---|---|
| `Makefile` | New opt-in flags: `NO_SAVESTATE`, `STATE_BUF_FROM_ROMBUF`, `GPSP_STATE_BUF_ONDEMAND`, `ROM_PREFETCH`, `ROM_PAGE_16K`, plus earlier `FB_ALIAS`, `SMC_SELECTIVE`, `ROM_BLOCKSIZE_KB`, etc. |
| `gpsp_fp.c` | `.sav` load/save diagnostics (`BACKUP:` lines + checksum/readback), `.ss0` borrow path with 8×1024 map scan, `NO_SAVESTATE` guards around `.ss0` save/load, guarded the two `STATE:` error prints |
| `src/gba_memory.c` | `gba_state_borrow_rombuf()` (borrows last 1 MB ROM buffer for 416 KB state), optional prefetch buffer, 16 KB-page experiment (flag-gated and abandoned) |
| `src/gba_memory.h` | Declarations for borrow API + 16 KB page map |
| `src/prof.c` | `PROF_PREFETCH` counter/print and earlier diagnostic counters |
| `src/cpu_threaded.c`, `src/arm/arm_emit.h`, `src/arm/arm_stub.S` | `SMC_SELECTIVE` selective tag invalidation + RAM→RAM exit trampolines (from earlier work) |
| `GITHUB_RELEASE_NOTES.md`, `memory.md` | Release documentation and full work log |
