#!/usr/bin/env python3
"""Package the Dreamcast port without CD-R padding.

All tracks, cars and race sounds are retained. Originals are read only;
a temporary staging tree is removed after mkdcdisc finishes.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT_DIRS = ("BALTAZAR", "LEVELS", "GENERAL", "FONTS", "CARS", "GHOSTS")
ROOT_EXTS = {".PIC", ".COL", ".DAT", ".LFT", ".TAB"}
# The compact menu selects TEST2.PFM; intro clips are loaded one at a time.
EXCLUDED = {
    "BALTAZAR/DATA/TEST.PFM": "unused large background; TEST2.PFM is selected",
    "INSTALL.PIC": "PC installer picture",
    "INSTALL.TAB": "PC installer color table",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--mkdcdisc", required=True)
    parser.add_argument("--test-input", type=Path, help="optional scripted test disc only")
    args = parser.parse_args()
    data, elf, output = args.data.resolve(), args.elf.resolve(), args.output.resolve()
    if output.suffix.lower() != ".cdi" or data in output.parents:
        parser.error("output must be a .cdi outside the original data tree")
    if not elf.is_file():
        parser.error(f"ELF not found: {elf}")
    for name in ROOT_DIRS:
        if not (data / name).is_dir():
            parser.error(f"missing game directory: {data / name}")
    candidates = []
    for name in ROOT_DIRS:
        candidates.extend(p for p in (data / name).rglob("*") if p.is_file())
    candidates.extend(p for p in data.iterdir()
                      if p.is_file() and p.suffix.upper() in ROOT_EXTS)
    output.parent.mkdir(parents=True, exist_ok=True)
    retained, removed, hashes = [], [], {}
    with tempfile.TemporaryDirectory(prefix="ignition-compact-", dir=output.parent) as tmp:
        stage = Path(tmp)
        for name in ROOT_DIRS:
            (stage / name).mkdir()
        for source in sorted(candidates):
            relative = source.relative_to(data)
            key = relative.as_posix().upper()
            reason = EXCLUDED.get(key)
            if reason:
                removed.append({"path": relative.as_posix(), "bytes": source.stat().st_size,
                                "reason": reason})
                continue
            target = stage / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, target)
            digest = hashlib.sha256(target.read_bytes()).hexdigest()
            retained.append({"path": relative.as_posix(), "bytes": target.stat().st_size,
                             "sha256": digest})
            hashes.setdefault(digest, []).append(retained[-1])
        if args.test_input:
            shutil.copyfile(args.test_input, stage / "DC_TEST.TXT")
        subprocess.run([args.mkdcdisc, "-e", str(elf), "-D", str(stage),
                        "-n", "Ignition compact audio", "-F", "cdi", "-N",
                        "--duplicates-once", "--allow-overwrite", "-o", str(output)],
                       check=True)
    duplicates = [[entry["path"] for entry in entries] for entries in hashes.values()
                  if len(entries) > 1]
    manifest = {
        "elf": str(elf), "elf_sha256": hashlib.sha256(elf.read_bytes()).hexdigest(),
        "data": str(data), "output": str(output), "output_bytes": output.stat().st_size,
        "automated_test": bool(args.test_input), "files": retained, "excluded": removed,
        "duplicate_groups": duplicates,
        "duplicate_payload_bytes": sum(entries[0]["bytes"] * (len(entries)-1)
                                       for entries in hashes.values()),
    }
    output.with_suffix(".manifest.json").write_text(json.dumps(manifest, indent=2)+"\n")
    print(f"Compact CDI: {output} ({output.stat().st_size} bytes)")
    print(f"Retained {len(retained)} files; excluded {sum(x['bytes'] for x in removed)} bytes; "
          f"deduplicated {manifest['duplicate_payload_bytes']} payload bytes")


if __name__ == "__main__":
    main()
