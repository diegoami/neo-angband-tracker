"""Build and run the necrolight-296 follow-up observer against a CMake Unix Makefiles build.

Build first: cmake (options in README.md), make, make unittest-effects-chain.
"""
import argparse, os, shlex, subprocess, tempfile
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("source", type=Path)
p.add_argument("build", type=Path)
p.add_argument("--expected", choices=("base", "first", "fixed"), required=True)
a = p.parse_args()
source, build, here = a.source.resolve(), a.build.resolve(), Path(__file__).resolve().parent
link = shlex.split((build / "CMakeFiles/unittest-effects-chain.dir/link.txt").read_text())
link = [x for x in link if not x.startswith("-Wl,--dependency-file")
        ]
slot = next(i for i, x in enumerate(link) if x.endswith("/effects/chain.c.o"))
link[slot] = str(here / "scenario.c")
link[2:2] = ["-DALLOW_BORG", "-I", str(source / "src"), "-I", str(source / "src/tests")]
with tempfile.TemporaryDirectory(prefix="necrolight-296-") as d:
    (Path(d) / "borg.txt").write_bytes((source / "src/borg/borg.txt").read_bytes())
    exe = Path(d) / "observer"
    link[link.index("-o") + 1] = str(exe)
    subprocess.run(link, cwd=build, check=True)
    fails = {"base": ("lit", "imagined"), "first": ("imagined",), "fixed": ()}[a.expected]
    for mode in ("lit", "dark", "mage", "imagined"):
        r = subprocess.run([exe, "-v"], cwd=build / "game", text=True, errors="replace",
                           env=os.environ | {"LC_ALL": "C.UTF-8", "N296_PROFILE": d, "N296_MODE": mode},
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        for line in r.stdout.splitlines():
            if "OUTCOME" in line or "SETUPFAIL" in line or "Assertion" in line:
                print(mode + ": " + line[line.index("Assertion" if "Assertion" in line else "OUTCOME" if "OUTCOME" in line else "SETUPFAIL"):])
        passed = r.returncode == 0 and "finished: 1/1 passed" in r.stdout
        crashed = r.returncode < 0
        print("%s: %s" % (mode, "passed" if passed else "CRASHED" if crashed else "failed"))
        if passed == (mode in fails) or crashed != (a.expected == "first" and mode == "imagined"):
            raise SystemExit("Unexpected result for %s (exit %d)\n%s" % (mode, r.returncode, r.stdout[-1500:]))
