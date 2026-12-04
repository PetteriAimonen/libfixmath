import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import time
import unittest


MAKEFILE = Path(__file__).resolve().parents[1] / "libfixmath" / "Makefile"
CC = os.environ.get("CC", "gcc")


class MakeTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="libfixmath-make-")
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.src = self.root / "src"
        self.src.mkdir()
        files = {
            "value.h": "#define PROBE_VALUE 1\n",
            "probe.h": '#ifndef PROBE_FLAG\n#error Missing compiler flag\n#endif\n#include "value.h"\n',
            "probe_c.c": '#include "probe.h"\nint probe_c(void) { return PROBE_VALUE; }\n',
            "probe_cpp.cpp": '#include "probe.h"\nextern "C" int probe_cpp(void) { return PROBE_VALUE; }\n',
            "probe_asm.S": '#include "probe.h"\n.data\n.globl probe_asm\nprobe_asm:\n.long PROBE_VALUE\n'
                           '#ifdef __ELF__\n.section .note.GNU-stack,"",@progbits\n#endif\n',
        }
        self.timestamp = int(time.time()) - 10
        for name, contents in files.items():
            path = self.src / name
            path.write_text(contents, encoding="utf-8")
            os.utime(path, (self.timestamp, self.timestamp))
        (self.root / "main.c").write_text(
            '#include <stdio.h>\nint probe_c(void);\nint probe_cpp(void);\nextern int probe_asm;\n'
            'int main(void) { printf("%d %d %d\\n", probe_c(), probe_cpp(), probe_asm); return 0; }\n',
            encoding="utf-8",
        )
        self.outputs = [self.src / ("probe_" + kind + suffix)
                        for kind in ("c", "cpp", "asm") for suffix in (".o", ".d")]
        self.outputs.append(self.root / "libfixmath.a")
        self.make()
        # Leave room for a newer header without sleeps or future timestamps.
        for path in self.outputs:
            if path.exists():
                os.utime(path, (self.timestamp + 2, self.timestamp + 2))

    def run_command(self, command):
        result = subprocess.run(command, cwd=self.root, text=True, capture_output=True)
        self.assertEqual(result.returncode, 0,
                         "Command failed: " + " ".join(command) + "\n" + result.stdout + result.stderr)
        return result.stdout.strip()

    def make(self, *targets):
        return self.run_command(shlex.split(os.environ.get("MAKE", "make")) + [
            "-f", MAKEFILE.as_posix(), "-j2", "SRC=src", "CC=" + CC,
            "CPP=" + os.environ.get("CXX", CC), "AS=" + CC, "AR=" + os.environ.get("AR", "ar"),
            "CC_FLAGS=-O0 -DPROBE_FLAG -c", "CPP_FLAGS=-O0 -DPROBE_FLAG -c",
            "AS_FLAGS=-O0 -DPROBE_FLAG -c",
        ] + list(targets))

    def probe(self):
        executable = self.root / "probe.exe"
        self.run_command(shlex.split(CC) + ["main.c", "libfixmath.a", "-o", str(executable)])
        return self.run_command([str(executable)])

    def test_header_change(self):
        self.assertEqual(self.probe(), "1 1 1")
        header = self.src / "value.h"
        header.write_text("#define PROBE_VALUE 2\n", encoding="utf-8")
        os.utime(header, (self.timestamp + 4, self.timestamp + 4))
        self.make()
        self.assertEqual(self.probe(), "2 2 2", "Header changes must rebuild C, C++ and assembly objects")

    def test_unchanged_build(self):
        before = {path: path.stat().st_mtime_ns for path in self.outputs if path.exists()}
        self.make()
        after = {path: path.stat().st_mtime_ns for path in self.outputs if path.exists()}
        self.assertEqual(before, after, "An unchanged build must not rewrite its outputs")

    def test_clean(self):
        for path in self.outputs:
            self.assertTrue(path.is_file(), "Missing build output: " + str(path))
        self.make("clean")
        for path in self.outputs:
            self.assertFalse(path.exists(), "Clean left a build output: " + str(path))
        self.make()
        self.assertEqual(self.probe(), "1 1 1")


if __name__ == "__main__":
    unittest.main()
