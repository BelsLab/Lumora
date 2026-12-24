"""Verify a trusted, freshly installed Lumora release on its native platform.

Usage: python Tools/check_release_catalog.py Simulations path/to/Lumora
No third-party packages. This is a release gate, not a scanner for untrusted DLLs.
"""

import argparse
import os
from pathlib import Path
import re
import subprocess
import sys


ID = re.compile(r"[A-Z][A-Za-z0-9]*")
ROW = re.compile(r"([A-Z][A-Za-z0-9]*) (6|7|8|9|10|11|12)")


def compare(expected, actual, kind):
    missing = sorted(expected - actual)
    extra = sorted(actual - expected)
    if missing or extra:
        raise ValueError(f"{kind}: missing={missing}, unexpected={extra}")


def expected_ids(source):
    paths = sorted(source.glob("*.cpp"))
    if not paths:
        raise ValueError(f"no lesson sources under {source}")
    ids = set()
    folded = set()
    for path in paths:
        name = path.stem
        if not ID.fullmatch(name) or name == "General" or name.casefold() in folded:
            raise ValueError(f"invalid or case-colliding source ID: {name}")
        ids.add(name)
        folded.add(name.casefold())
    return ids


def check_files(expected, modules, extension):
    # The official Modules/ directory should contain just the built modules.
    # Reject leftovers (including folders, symlinks or the wrong platform)
    # before the host attempts to load anything.
    names = set()
    for path in modules.iterdir():
        if path.is_symlink() or not path.is_file():
            raise ValueError(f"not a regular module file: {path}")
        names.add(path.name)
    compare({name + extension for name in expected}, names, "packaged filenames")


def check_output(expected, output):
    ids = set()
    for n, line in enumerate(output.splitlines(), start=1):
        match = ROW.fullmatch(line)
        if not match:
            raise ValueError(f"--catalog line {n}: expected '<ID> <grade 6..12>', got {line!r}")
        name = match.group(1)
        if name in ids:
            raise ValueError(f"--catalog line {n}: duplicate ID {name}")
        ids.add(name)
    compare(expected, ids, "loaded catalog IDs")


def verify(source, install):
    expected = expected_ids(source)
    install = install.resolve()
    windows = os.name == "nt"
    check_files(expected, install / "Modules", ".dll" if windows else ".so")
    env = os.environ.copy()
    if windows:
        # Don't accidentally satisfy a missing runtime dependency from the
        # build tools in PATH. Keep Python itself outside the restricted child.
        system = Path(env["SystemRoot"])
        env["PATH"] = os.pathsep.join(map(str, (system / "System32", system)))
    exe = install / ("Lumora.exe" if windows else "Lumora")
    result = subprocess.run(
        [str(exe), "--catalog"], cwd=install, env=env, capture_output=True, timeout=120
    )
    if result.returncode:
        raise ValueError(
            f"installed --catalog exited {result.returncode}: "
            + result.stderr.decode("utf-8", errors="replace").strip()
        )
    check_output(expected, result.stdout.decode("ascii"))
    return len(expected)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="directory containing the lesson .cpp files")
    parser.add_argument("install", type=Path, help="directory containing Lumora and Modules")
    args = parser.parse_args()
    try:
        count = verify(args.source, args.install)
    except (ValueError, OSError, subprocess.TimeoutExpired) as err:
        print(f"release catalog verification failed: {err}", file=sys.stderr)
        return 1
    print(f"Verified exact filenames and {count} loaded catalog IDs in {args.install}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
