"""Build and run the necrosight-692 observer against a CMake Unix Makefiles build.

Build first: cmake (options in README.md), make, make unittest-effects-chain.
"""
import argparse, os, shlex, subprocess, tempfile
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("source", type=Path)
p.add_argument("build", type=Path)
p.add_argument("--expected", choices=("base", "necrosight", "both"), required=True)
a = p.parse_args()
source, build, here = a.source.resolve(), a.build.resolve(), Path(__file__).resolve().parent
link = shlex.split((build / "CMakeFiles/unittest-effects-chain.dir/link.txt").read_text())
# scenario.c includes borg-flow-dark.c, so leave out the separate object.
link = [x for x in link if not x.startswith("-Wl,--dependency-file")
        and not x.endswith("/borg-flow-dark.c.o")]
slot = next(i for i, x in enumerate(link) if x.endswith("/effects/chain.c.o"))
link[slot] = str(here / "scenario.c")
link[2:2] = ["-DALLOW_BORG", "-I", str(source / "src"), "-I", str(source / "src/tests")]
with tempfile.TemporaryDirectory(prefix="necrosight-692-") as d:
    (Path(d) / "borg.txt").write_bytes((source / "src/borg/borg.txt").read_bytes())
    exe = Path(d) / "observer"
    link[link.index("-o") + 1] = str(exe)
    subprocess.run(link, cwd=build, check=True)
    fails = {"base": {"sweep", "gone", "frontier", "faillit"}, "necrosight": {"frontier"}, "both": set()}[a.expected]
    for mode in ("sweep", "gone", "fail", "faillit", "failoff", "torch", "gonetorch", "frontier", "known"):
        r = subprocess.run([exe, "-v"], cwd=build / "game", text=True, errors="replace",
                           env=os.environ | {"LC_ALL": "C.UTF-8", "NS692_PROFILE": d, "NS692_MODE": mode},
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        for line in r.stdout.splitlines():
            if "OUTCOME" in line or "SETUPFAIL" in line:
                print(line[line.index("OUTCOME" if "OUTCOME" in line else "SETUPFAIL"):])
        want = "finished: %d/1 passed" % (mode not in fails)
        if r.returncode < 0 or "OUTCOME" not in r.stdout or want not in r.stdout:
            raise SystemExit("Unexpected result for %s (exit %d)\n%s" % (mode, r.returncode, r.stdout[-1500:]))
