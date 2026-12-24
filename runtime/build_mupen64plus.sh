#!/bin/sh
set -eu

out=$1
sysroot=/tmp/forky
. /in/build_sysroot.sh
trap 'teardown_forky_sysroot "$sysroot"' EXIT
setup_forky_sysroot "$sysroot" /in/debs

chroot "$sysroot" /usr/bin/env -i \
    PATH=/usr/sbin:/usr/bin:/sbin:/bin \
    HOME=/tmp \
    LC_ALL=C \
    TZ=UTC \
    SOURCE_DATE_EPOCH="$SOURCE_DATE_EPOCH" \
    /bin/sh -eu -c '
        tarball=$(echo /in/source/*.tar.gz)
        [ -f "$tarball" ] || { echo "missing mupen64plus-libretro-nx tarball in /in/source" >&2; exit 1; }
        mkdir -p /tmp/src
        tar -xzf "$tarball" -C /tmp/src --strip-components=1
        cd /tmp/src

        if [ -d /in/patches ]; then
            for p in /in/patches/*.patch; do
                [ -f "$p" ] || continue
                patch -p1 < "$p"
            done
        fi

        jobs=$(nproc 2>/dev/null || echo 4)
        make -j"$jobs" \
            platform=unix \
            ARCH=aarch64 \
            WITH_DYNAREC=aarch64 \
            FORCE_GLES3=1 \
            HAVE_NEON=0 \
            HAVE_PARALLEL_RSP=0 \
            HAVE_PARALLEL_RDP=0 \
            LLE=0 \
            HAVE_LTCG=0 \
            SYSTEM_ZLIB=1 \
            SYSTEM_LIBPNG=1 \
            SYSTEM_XXHASH=0 \
            SYSTEM_MINIZIP=0 \
            TARGET_NAME=mupen64plus_next_gles3 \
            GIT_VERSION="-8623e49" > /tmp/make.log 2>&1 || {
                tail -80 /tmp/make.log >&2
                exit 1
            }

        core=mupen64plus_next_gles3_libretro.so
        [ -f "$core" ] || { echo "missing built core $core" >&2; exit 1; }
        strip --strip-unneeded "$core"

        readelf -h "$core" | grep -q "Machine:.*AArch64"
        needed=$(readelf -dW "$core" | sed -n "s/.*(NEEDED).*\[\(.*\)\]/\1/p" | tr "\n" " ")
        echo "mupen64plus_next_gles3 DT_NEEDED: $needed"
        for req in libGLESv2.so.2 libEGL.so.1; do
            case "$needed" in
                *"$req"*) ;;
                *) echo "missing required DT_NEEDED $req in $core" >&2; exit 1 ;;
            esac
        done
        for bad in libGL.so libGLX libX11 libwayland libvulkan libSDL2 libSDL3 libpulse; do
            case "$needed" in
                *"$bad"*) echo "unexpected DT_NEEDED $bad in $core" >&2; exit 1 ;;
            esac
        done

        syms=$(nm -D --defined-only "$core")
        for sym in retro_api_version retro_get_system_info retro_init retro_run retro_load_game; do
            printf "%s\n" "$syms" | grep -Eq "[[:space:]]$sym$" || {
                echo "missing exported symbol $sym in $core" >&2
                exit 1
            }
        done

        mkdir -p /tmp/stage/usr/lib/aarch64-linux-gnu/libretro \
                 /tmp/stage/usr/share/doc/mupen64plus-next
        install -m 0755 "$core" /tmp/stage/usr/lib/aarch64-linux-gnu/libretro/"$core"
        install -m 0644 LICENSE /tmp/stage/usr/share/doc/mupen64plus-next/LICENSE
        {
            cat <<EOF
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: mupen64plus-libretro-nx
Source: https://github.com/libretro/mupen64plus-libretro-nx (commit 8623e490a8773fcb6c10f424cebbdb0ac44e88ea)

Files: *
Copyright: Mupen64Plus Team, gonetz (GLideN64), m4xw, libretro contributors
License: GPL-2.0-or-later

Files: mupen64plus-core/subprojects/minizip/*
Copyright: Gilles Vollant, Jean-loup Gailly, Mark Adler
License: Zlib

Files: libretro-common/*
Copyright: The RetroArch team
License: MIT

--- Full upstream LICENSE ---

EOF
            cat LICENSE
        } > /tmp/stage/usr/share/doc/mupen64plus-next/copyright
        chmod 0644 /tmp/stage/usr/share/doc/mupen64plus-next/copyright
    '

mkdir -p "$(dirname "/out/$out")"
tar --sort=name --owner=0 --group=0 --numeric-owner \
    --mtime="@$SOURCE_DATE_EPOCH" -I 'gzip -n' -cf "/out/$out" -C "$sysroot/tmp/stage" usr
