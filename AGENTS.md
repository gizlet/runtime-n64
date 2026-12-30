# runtime-n64

`io.gizlet.runtime-n64`: Shared RetroArch 1.22.2 + Mupen64Plus-Next GLES3 (ARM64 Dynarec + GLideN64) Nintendo 64 runtime for Gizlet OS (`n64`).

## Layout

| Path | Role |
| --- | --- |
| `gizlet.toml` | Schema 3 `kind = "runtime"` manifest (`id = "io.gizlet.runtime-n64"`, `runtime = 1`, `entry = "bin/launch"`, `rootfs = "runtime.sqfs"`, `target = "aarch64-unknown-linux-gnu"`, `tier = "lite"`) |
| `MODULE.bazel` | Pins `@gizlet_os` (`d5a50933b374918d328e13f5604b514b26dc565f`), upstream `libretro/mupen64plus-libretro-nx` (`8623e490a8773fcb6c10f424cebbdb0ac44e88ea`) via `http_file`, and Debian `forky` (`20261208T000000Z`) repos |
| `src/` | Static C11 ARM64 runner (`bin/launch`): CLI (`cli.c`), `gizlet input resolve --sh` mapper (`input_cfg.c`), user/PID/mount namespace container supervisor (`container.c`), unit tests (`test_runner.c`) |
| `config/` | `gizlet.cfg` (forced on every launch: `gl` + `kms` + `video_shared_context = "true"` + `/save` paths), `defaults.cfg` and `core-options.cfg` (seeded once into `/save`), `mupen64plus_next_gles3_libretro.info` |
| `runtime/` | Bazel `krun_action` rules & build scripts for RetroArch 1.22.2, `mupen64plus_next_gles3_libretro.so`, `bin/launch`, `core_probe`, and `runtime.sqfs`, plus pinned Debian/upstream and RGUI font (`rgui_fonts.{bzl,lock.json}`) lockfiles |
| `scripts/` | `dev.sh`, `ci.sh`, `manifest.py`, `pack.py`, `notice.py`, `sources.py` |
| `tests/` | `core_probe.c` (`dlopen` + `retro_get_system_info` + Dynarec/GLideN64/HLE core option verifier), `make_n64_rom.py`, `smoke.sh` (Bazel VM test), `host_smoke.sh` (ARM64 Linux GZL test) |

## Commands

- `./scripts/dev.sh build`: build `//runtime:retroarch`, `//runtime:mupen64plus_next`, `//runtime:launcher`, `//runtime:runtime`
- `./scripts/dev.sh test`: shell syntax check + `bazel test //...` (`//src:runner_unit_test` + `//tests:smoke_test`)
- `./scripts/dev.sh package`: build `dist/io.gizlet.runtime-n64-<ver>-aarch64-unknown-linux-gnu-lite.gzl`, `dist/sources/*-NOTICE.md`, and `dist/sources/*-source.tar`
- `./scripts/dev.sh smoke`: host ARM64 Linux verification (`tests/host_smoke.sh`)

## Invariants

- Schema 3 `kind = "runtime"` package (`runtime = 1`, `entry = "bin/launch"`, `rootfs = "runtime.sqfs"`).
- Reuse Runtime 1 (`libc6`, `ld-linux-aarch64.so.1`, `libstdc++`, `libgcc_s`, Mesa/EGL/GLES/GBM/DRM/LLVM, ALSA, PipeWire, SDL2, udev, zlib, zstd, FLAC, FreeType, libpng16, gconv); `runtime/build_runtime.sh` and `tests/smoke.sh` enforce zero duplicates and zero absolute symlinks in `runtime.sqfs`.
- Build `mupen64plus_next_gles3_libretro.so` with `WITH_DYNAREC=aarch64 FORCE_GLES3=1 HAVE_NEON=0 HAVE_PARALLEL_RSP=0 HAVE_PARALLEL_RDP=0 LLE=0 HAVE_LTCG=0 SYSTEM_ZLIB=1 SYSTEM_LIBPNG=1 SYSTEM_XXHASH=0` linking Runtime 1 `libGLESv2.so.2` and `libEGL.so.1`.
- Run unprivileged (UID 20001+, `NoNewPrivs=1`, no `/dev/uinput`), isolate all writable state in `GIZLET_SAVE_DIR`, seed `retroarch-core-options.cfg` only when absent, bind `/run/pipewire` RO when present, export PipeWire & ALSA env vars, and reap all child processes on SIGTERM.
- Ship pinned `libretro/retroarch-assets` `rgui/font/` bitmap fonts under `/usr/share/libretro/assets/rgui/font/` (`assets_directory = "/usr/share/libretro/assets"`), sync `GIZLET_LANG` to RetroArch `user_language`, and point `video_font_path` at Runtime 1's `GizletSans-Regular.ttf` when present for CJK OSD notifications.
- Never commit copyrighted ROMs, BIOS files, or credentials. Ship `NOTICE.md` and `dist/sources/*-source.tar`.
