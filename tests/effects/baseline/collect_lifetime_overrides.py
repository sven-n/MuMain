"""Puts the particle lifetime lines a platform's test run printed into that platform's file.

test_particle_lifetime prints "lifetime baseline line: <description>\t<digest>" for each recording whose digest
differs from what it expected. Run on the log of such a run (a CI log as `gh run view <run> --job <job> --log-failed`
saves it, or the test's own output):

    python tests/effects/baseline/collect_lifetime_overrides.py <log> linux
    python tests/effects/baseline/collect_lifetime_overrides.py <log> macos

The lines go into ParticleLifetime.<platform>.txt next to this script, replacing the lines of the same descriptions
and keeping the others.
"""

import pathlib
import sys

PREFIX = "lifetime baseline line: "
HEADER = (
    "# The particle lifetime lines whose digest differs on this platform from\n"
    "# ParticleLifetime.txt (written with MSVC on x64): the last bits of floats differ\n"
    "# between platforms. Filled by collect_lifetime_overrides.py from a test log.\n"
)


def read_lines(path):
    lines = {}
    if path.exists():
        for line in path.read_text(encoding="utf-8").splitlines():
            if line and not line.startswith("#") and "\t" in line:
                lines[line.rsplit("\t", 1)[0]] = line
    return lines


def main():
    if len(sys.argv) != 3 or sys.argv[2] not in ("linux", "macos"):
        sys.exit("usage: collect_lifetime_overrides.py <log> linux|macos")
    log, platform = pathlib.Path(sys.argv[1]), sys.argv[2]
    target = pathlib.Path(__file__).with_name(f"ParticleLifetime.{platform}.txt")
    lines = read_lines(target)
    found = 0
    for text in log.read_text(encoding="utf-8", errors="replace").splitlines():
        at = text.find(PREFIX)
        if at < 0:
            continue
        line = text[at + len(PREFIX):].rstrip()
        if "\t" not in line:
            continue
        lines[line.rsplit("\t", 1)[0]] = line
        found += 1
    with target.open("w", encoding="utf-8", newline="\n") as out:
        out.write(HEADER)
        for description in sorted(lines):
            out.write(lines[description] + "\n")
    print(f"{found} lines from {log}, {len(lines)} lines in {target}")


if __name__ == "__main__":
    main()
