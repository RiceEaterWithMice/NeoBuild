#!/usr/bin/env python3
"""Create a clean source archive from the files tracked by Git."""

from __future__ import annotations

import hashlib
import pathlib
import subprocess
import sys
import zipfile


def main() -> int:
    if len(sys.argv) != 2:
        print("Usage: package_source.py <output-zip>", file=sys.stderr)
        return 2

    root = pathlib.Path(__file__).resolve().parents[2]
    output = pathlib.Path(sys.argv[1]).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)

    result = subprocess.run(
        ["git", "ls-files", "-z"],
        cwd=root,
        check=True,
        stdout=subprocess.PIPE,
    )
    tracked_paths = [
        pathlib.Path(part.decode("utf-8"))
        for part in result.stdout.split(b"\0")
        if part
    ]

    # The repository also stores an older full-project archive. The current
    # tracked files are the source of truth, so avoid nesting that archive.
    excluded_paths = {
        "MyEngineUpdated.zip",
        "build-digest.md",
        "build-windows.log",
    }
    tracked_paths = [
        path for path in tracked_paths
        if path.as_posix() not in excluded_paths
    ]

    with zipfile.ZipFile(
        output,
        mode="w",
        compression=zipfile.ZIP_DEFLATED,
        compresslevel=6,
    ) as archive:
        for relative_path in sorted(tracked_paths, key=lambda value: value.as_posix().lower()):
            source = root / relative_path
            if source.is_file():
                archive.write(source, relative_path.as_posix())

        package_info = (
            "NeoBuild source package\n"
            "Contents are the Git-tracked source files for this revision.\n"
            "The older MyEngineUpdated.zip snapshot is intentionally omitted.\n"
        )
        archive.writestr("PACKAGE_INFO.txt", package_info)

    digest = hashlib.sha256(output.read_bytes()).hexdigest()
    output.with_suffix(output.suffix + ".sha256").write_text(
        f"{digest}  {output.name}\n",
        encoding="ascii",
    )
    print(f"Created {output} ({output.stat().st_size} bytes)")
    print(f"SHA256 {digest}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
