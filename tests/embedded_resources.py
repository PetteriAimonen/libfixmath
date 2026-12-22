from pathlib import Path
import subprocess
import sys
import tempfile


TARGETS = [
    ("Cortex-M0", "arm-none-eabi", ["-mcpu=cortex-m0", "-mthumb", "-DFIXMATH_NO_HARD_DIVISION"]),
    ("Cortex-M3", "arm-none-eabi", ["-mcpu=cortex-m3", "-mthumb"]),
    ("ATmega64", "avr", ["-mmcu=atmega64", "-DFIXMATH_NO_64BIT", "-DFIXMATH_OPTIMIZE_8BIT"]),
]
ATMEGA64_SRAM = 4096


def measure(source, tool, flags):
    with tempfile.TemporaryDirectory() as build:
        sources = sorted(source.resolve().glob("*.c"))
        subprocess.run([tool + "-gcc", "-c", "-std=gnu11", "-Os", "-DFIXMATH_NO_CACHE", "-fstack-usage",
                        *flags, *sources], cwd=build, check=True)
        objects = [path.with_suffix(".o").name for path in sources]
        sizes = subprocess.check_output([tool + "-size", "-t", *objects], cwd=build, text=True)
        print(sizes, file=sys.stderr)
        text, data, bss = sizes.splitlines()[-1].split()[:3]
        frames = []
        for obj in objects:
            for line in (Path(build) / obj).with_suffix(".su").read_text().splitlines():
                location, size, kind = line.split("\t")
                print(line, file=sys.stderr)
                if kind == "static":
                    frames.append((int(size), location.rsplit(":", 1)[-1]))
        return text, data, bss, max(frames)


def main():
    revisions = [("current", Path(__file__).resolve().parents[1])]
    if len(sys.argv) > 1:
        revisions.insert(0, ("base", Path(sys.argv[1])))

    print("GNU size object totals in bytes (`-Os`, caches disabled), not linked firmware.")
    print("Static frames exclude callees and do not measure peak stack.\n")
    print("| Target | Revision | text | data | bss | Largest static frame | Function |")
    print("|---|---|---:|---:|---:|---:|---|")
    for target, tool, flags in TARGETS:
        for revision, root in revisions:
            print(target, revision, *flags, file=sys.stderr)
            try:
                text, data, bss, (size, function) = measure(root / "libfixmath", tool, flags)
            except subprocess.CalledProcessError as error:
                if revision != "base":
                    raise
                print(error, file=sys.stderr)
                print(f"| {target} | base | - | - | - | - | unavailable |")
                continue
            print(f"| {target} | {revision} | {text} | {data} | {bss} | {size} | `{function}` |")
            if revision == "current" and target == "ATmega64" and size > ATMEGA64_SRAM:
                sys.exit(f"{function}: {size}-byte frame exceeds ATmega64 SRAM ({ATMEGA64_SRAM} bytes)")


if __name__ == "__main__":
    main()
