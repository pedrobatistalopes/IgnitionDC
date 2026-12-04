#!/usr/bin/env bash
set -e

if [[ $# -ne 1 || ! -e "$1" ]]; then
    printf 'Usage: %s <Ignition.cue | extracted-disc-directory>\n' "$0" >&2
    exit 2
fi

input=$(realpath -- "$1")
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

if ! command -v kos-cc >/dev/null; then
    kos_base=${KOS_BASE:-/opt/toolchains/dc/kos}
    if [[ ! -f "$kos_base/environ.sh" ]]; then
        printf 'Set KOS_BASE or source the KallistiOS environ.sh before building.\n' >&2
        exit 1
    fi
    source "$kos_base/environ.sh"
fi

mkdcdisc_path=${MKDCDISC:-mkdcdisc}
if ! mkdcdisc_path=$(command -v "$mkdcdisc_path"); then
    printf 'Install mkdcdisc or set MKDCDISC to its path.\n' >&2
    exit 1
fi

mkdir -p build-dreamcast
if [[ -d "$input" ]]; then
    # GNU Make expects the boot image prerequisite to be a single word.
    disc_link=$(mktemp -d build-dreamcast/input.XXXXXXXX)
    ln -s -- "$input" "$disc_link/disc"
    trap 'unlink "$disc_link/disc"; rmdir "$disc_link"' EXIT
    disc_data="$disc_link/disc"
else
    disc_data=$(mktemp -d build-dreamcast/disc.XXXXXXXX)
    make HOST=linux cd_extract
    ./cd_extract "$input" "$disc_data"
fi

if [[ ! -f "$disc_data/LEVELS/CANADA/CANADA.PIC" ]]; then
    printf 'The extracted directory is missing LEVELS/CANADA/CANADA.PIC.\n' >&2
    exit 1
fi

# The boot image must match the current input even when its files are older.
make -j"${JOBS:-4}" dreamcast-320x240-fps DC_REBUILD_BOOT=1 \
    DC_DATA="$disc_data" MKDCDISC="$mkdcdisc_path"
