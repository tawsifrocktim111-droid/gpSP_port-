# gpSP

Port of [gpSP](https://github.com/notaz/gpsp) (GBA emulator) for [fpdoom](https://github.com/ilyakurdyukov/fpdoom) on Spreadtrum/Unisoc SC6530/SC6531 feature phones.

## How this was ported

- **Core**: started from gpSP source (`gpsp-master`) and kept the emulator core in `src/`.
- **Platform layer**: added fpdoom frontend (`gpsp_fp.c`) for ROM loading, main loop, framebuffer, keypad polling, save/load, and command-line args.
- **Display**: implemented fpdoom screen update/scalers in `scr_update.c` (native 240x160 and scaled modes).
- **Input**: mapped fpdoom keypad events to GBA buttons in `keytrn.c`.
- **Build integration**: integrated with fpdoom build system (`buildinc.make` / `build_sc6531.make`) via `Makefile`; outputs fpdoom-compatible two-stage binaries in `fpbin/`.
- **Memory/ROM handling**: added ROM buffer paging/allocation logic in `src/gba_memory.c` for low-RAM devices.
- **Dynarec**: enabled ARM dynarec build path (`HAVE_DYNAREC`, `cpu_threaded.c`, `arm/arm_stub.S`) with configurable translation cache sizes.
- **Embedded constraints**: disabled sound (`-DFP_NO_SOUND`), added heap reserve/cache tuning, and savestate buffer options for 8MB-class devices.

## Build

### Prerequisites

- fpdoom source tree (this folder should be inside `fpdoom-main/`, e.g. `fpdoom-main/gpSP/`).
- ARM toolchain: `arm-none-eabi-gcc`, `arm-none-eabi-g++`, `arm-none-eabi-objcopy`.
- `make`, and fpdoom host tools/build dependencies.

### SD card build (`LIBC_SDIO=3`)

```bash
make -j4 \
  CHIP=2 \
  TOOLCHAIN=arm-none-eabi \
  LIBC_SDIO=3 \
  TWO_STAGE=1 \
  LTO=1 \
  HAVE_DYNAREC=1 \
  ROM_BRANCH_HASH_BITS=14 \
  GPSP_HEAP_RESERVE=131072 \
  ROM_TRANSLATION_CACHE_SIZE=0x50000 \
  RAM_TRANSLATION_CACHE_SIZE=0x28000 \
  ROM_BUFFER_SIZE=2 \
  GPSP_STATE_BUF_ONDEMAND=1 \
  NAME=gpsp \
  OBJDIR=obj_gpsp
```

Output: `gpsp.bin`

### USB / libc_server build (`LIBC_SDIO=0`)

```bash
make -j4 \
  CHIP=2 \
  TOOLCHAIN=arm-none-eabi \
  LIBC_SDIO=0 \
  TWO_STAGE=1 \
  LTO=1 \
  HAVE_DYNAREC=1 \
  ROM_BRANCH_HASH_BITS=14 \
  GPSP_HEAP_RESERVE=131072 \
  ROM_TRANSLATION_CACHE_SIZE=0x50000 \
  RAM_TRANSLATION_CACHE_SIZE=0x28000 \
  ROM_BUFFER_SIZE=2 \
  GPSP_STATE_BUF_ONDEMAND=1 \
  NAME=gpsp_usb \
  OBJDIR=obj_gpsp_usb
```

Output: `gpsp_usb.bin`

Copy the SD build to `fpbin/` on the SD card and add it to fpdoom `config.txt`, for example:

```text
|gpSP| fpbin/gpsp.bin $@
```

## Build configuration

| Variable | Default | What it does | When to change |
|---|---:|---|---|
| `CHIP` | `0` (fpdoom auto-detect) | Selects SC653x target in fpdoom build system. | Set explicitly for reproducible builds (`1`=SC6531E, `2`=SC6531DA, `3`=SC6530 in fpdoom SC6531 make). |
| `TOOLCHAIN` | system default | ARM toolchain prefix. | Set `arm-none-eabi` if not in PATH/default. |
| `LIBC_SDIO` | fpdoom default | `3` = SD/FAT build, `0` = USB/libc_server build. | Use `3` for SD card, `0` for USB testing. |
| `TWO_STAGE` | fpdoom default | fpdoom two-stage boot mode. | Keep `1` for normal fpdoom binaries. |
| `LTO` | fpdoom default | Link-time optimization. | Keep `1` for smaller/faster builds. |
| `HAVE_DYNAREC` | `0` | Enables ARM dynarec. | Use `1` for performance; `0` for interpreter/debug fallback. |
| `NAME` | auto | Output binary name. | Set a clean name like `gpsp` / `gpsp_usb`. |
| `OBJDIR` | auto | Object/build directory. | Use a unique OBJDIR per config; delete it when changing cache sizes/macros. |
| `ROM_BUFFER_SIZE` | `3` | Max 1MB ROM buffer blocks requested. | Lower if OOM; higher gives fewer ROM swaps but needs more heap. |
| `ROM_TRANSLATION_CACHE_SIZE` | `0x40000` (256KB) | ROM JIT translation cache size. | Increase to reduce ROM JIT flushes; decrease if malloc/heap fails. |
| `RAM_TRANSLATION_CACHE_SIZE` | `0x20000` (128KB) | RAM JIT translation cache size. | Increase to reduce RAM JIT flushes; decrease if tight on heap. |
| `ROM_BRANCH_HASH_BITS` | `16` | ROM branch hash size (2^bits entries). | Lower (e.g. `14`) saves RAM; may affect lookup behavior. |
| `GPSP_HEAP_RESERVE` | unset | Bytes reserved from ROM buffer heap calculation. | Increase if late mallocs fail; decrease carefully if ROM buffers are capped too low. |
| `GPSP_STATE_BUF_ONDEMAND` | off | `1` alloc/free savestate buffer on save/load. | Use `1` to free ~416KB for ROM/JIT buffers; save/load may fail if heap fragmented. |
| `GPSP_PROFILE` | off | `1` enables profiling counters/logs. | Use only for diagnostics; disable for normal play builds. |

## Optimizing performance (RAM/ROM values)

Use `GPSP_PROFILE=1` only in a diagnostic build to read `drcRF/drcRA/drcB/swap` counters, then build a normal no-prof build for play.

| Symptom | What to change | Effect |
|---|---|---|
| High `swap` / `swapKB` / stutter when entering new areas | Increase `ROM_BUFFER_SIZE` if heap allows | More ROM kept in RAM, fewer SD reads |
| High `drcRF` (ROM JIT full flushes) | Increase `ROM_TRANSLATION_CACHE_SIZE` | Fewer ROM translation cache flushes/retranslations |
| High `drcRA` (RAM JIT full flushes) | Increase `RAM_TRANSLATION_CACHE_SIZE` | Fewer RAM translation cache flushes/retranslations |
| `!!! malloc(...) failed` / framebuffer malloc fails | Decrease JIT cache sizes, `ROM_BUFFER_SIZE`, or use `GPSP_STATE_BUF_ONDEMAND=1` | Frees heap/BSS for allocations |
| ROM buffers capped to 1 block | Lower caches or enable `GPSP_STATE_BUF_ONDEMAND=1`, or adjust `GPSP_HEAP_RESERVE` | Leaves room for 2x1MB ROM buffers |
| Save/load fails in ondemand mode | Disable `GPSP_STATE_BUF_ONDEMAND` | Uses persistent savestate buffer (safer, but uses more RAM) |

Example performance-oriented SD build:

```bash
make -j4 CHIP=2 TOOLCHAIN=arm-none-eabi LIBC_SDIO=3 TWO_STAGE=1 LTO=1 \
  HAVE_DYNAREC=1 ROM_BRANCH_HASH_BITS=14 GPSP_HEAP_RESERVE=131072 \
  ROM_TRANSLATION_CACHE_SIZE=0x50000 RAM_TRANSLATION_CACHE_SIZE=0x28000 \
  ROM_BUFFER_SIZE=2 GPSP_STATE_BUF_ONDEMAND=1 \
  NAME=gpsp OBJDIR=obj_gpsp
```

## Chip compatibility

This port is built using fpdoom's SC6531 build system and should be compatible with fpdoom-supported SC6530/SC6531-family targets when there is enough RAM and working fpdoom LCD/keypad/storage support.

| `CHIP` | fpdoom target | Notes |
|---:|---|---|
| `0` | Auto-detect | Convenient, but explicit chip is better for reproducible builds. |
| `1` | SC6531E | Set if your device matches this fpdoom target. |
| `2` | SC6531DA | Used for tested builds in this workspace. |
| `3` | SC6530 | Buildable through fpdoom target; runtime depends on device RAM/peripherals. |

Check your device in the main fpdoom device list and use the matching chip/boot setup.

## Issues

- Low-RAM devices can fail with `malloc(...) failed` if ROM/JIT caches and ROM buffers are too large.
- With `GPSP_STATE_BUF_ONDEMAND=1`, save state can fail if heap is fragmented; the game `.sav` backup is still written by the save action.
- FAT32/SD behavior depends on fpdoom drivers and card quality.
- Performance depends on ROM, scene complexity, JIT cache flushes, and ROM buffer swaps.
