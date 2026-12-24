# Gizlet N64 Runtime (`io.gizlet.runtime-n64`)

Shared Schema 3 (`kind = "runtime"`) Nintendo 64 runtime for Gizlet OS, built from RetroArch 1.22.2 (KMS/EGL/GLES3/ALSA/udev) and open-source [`libretro/mupen64plus-libretro-nx`](https://github.com/libretro/mupen64plus-libretro-nx) (ARM64 Dynarec + GLideN64 GLES3 hardware renderer).

It reuses Gizlet OS `Runtime 1` (`libc6`, `ld-linux-aarch64.so.1`, `libstdc++6`, `libgcc-s1`, Mesa/EGL/GLES3/GBM/DRM, ALSA, PipeWire, `libudev1`, `zlib1g`, `libzstd1`, `libflac14`, `libfreetype6`, `libpng16-16t64`) and contains no ROMs, BIOS files, or copyrighted game assets.

## Packaging an N64 app (`gizlet.toml`)

```toml
platform = "n64"

[[packages]]
target = "aarch64-unknown-linux-gnu"
tier = "lite"
runner = "github.com/gizlet/runtime-n64"
entry = "rom/homebrew.z64"
```

- Supported extensions (auto-detected without `--core`): `.z64`, `.n64`, `.v64`, `.ndd`, `.zip`.
- Optional `--core` aliases: `mupen64plus_next`, `mupen64plus_next_gles3`, `mupen64plus`, `n64`.
- Extra RetroArch arguments may follow `--`, e.g. `args = ["--core", "mupen64plus_next"]`.

## Runner CLI (`bin/launch`)

```sh
bin/launch run --dir=<dir> --entry=<relpath> --save=<save_dir> [-- [--core mupen64plus_next] [retroarch args...]]
bin/launch --version | --help
```

- Runs unprivileged (UID 20001+, `NoNewPrivs=1`, no `/dev/uinput`) in private user, PID, and mount namespaces with read-only `--dir` and isolated writable `--save` (`GIZLET_SAVE_DIR`).
- Binds `/run/pipewire` read-only (when present) and exports `PIPEWIRE_RUNTIME_DIR`, `PIPEWIRE_CONFIG_DIR`, `PIPEWIRE_MODULE_DIR`, `SPA_PLUGIN_DIR`, and `ALSA_CONFIG_PATH` pointing to `Runtime 1`.
- Configures RetroArch (`video_driver = "gl"`, `video_context_driver = "kms"`, `video_shared_context = "true"`) and resolves Gizlet controller/keyboard bindings through `gizlet input resolve --sh`.
- Seeds `/save/retroarch.cfg` and `/save/retroarch-core-options.cfg` (RK3326 / Mali-G31 defaults: `dynamic_recompiler`, `gliden64`, `hle`, `640x480`, `EnableFBEmulation = "False"`) on first launch without overwriting existing user customizations.

## Build, test, and package

Requires Bazel (pinned via `.bazelversion`) on Apple Silicon macOS (`libkrun`) or ARM64 Linux:

```sh
./scripts/dev.sh build    # Build RetroArch 1.22.2, mupen64plus_next_gles3_libretro.so, static bin/launch, runtime.sqfs
./scripts/dev.sh test     # Syntax checks, C runner unit tests, and ARM64 VM smoke tests
./scripts/dev.sh package  # Produce dist/io.gizlet.runtime-n64-*.gzl, NOTICE.md, and -source.tar
./scripts/dev.sh smoke    # Host ARM64 Linux root + non-root (UID 20001) GZL verification
```

## Licensing & Corresponding Source

- RetroArch 1.22.2: GPL-3.0-or-later (built from pinned Debian `forky` snapshot `20261208T000000Z`).
- `mupen64plus-libretro-nx`: GPL-2.0-or-later (pinned commit `8623e490a8773fcb6c10f424cebbdb0ac44e88ea`).
- `bin/launch` and packaging scripts: MIT (`LICENSE`).
- Releases publish `io.gizlet.runtime-n64-<version>-NOTICE.md` and `io.gizlet.runtime-n64-<version>-source.tar`.
