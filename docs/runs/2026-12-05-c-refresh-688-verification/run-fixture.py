"""Run the residual observer using an existing CMake Unix Makefiles build."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("source", type=Path)
parser.add_argument("build", type=Path)
parser.add_argument("--expected", choices=("official", "residual"), required=True)
args = parser.parse_args()
source = args.source.resolve()
build = args.build.resolve()
here = Path(__file__).resolve().parent
game = build / "game"
link = shlex.split((build / "CMakeFiles/unittest-effects-chain.dir/link.txt").read_text())
link = [arg for arg in link if not arg.startswith("-Wl,--dependency-file") and
        not arg.endswith("/borg-flow-dark.c.o")]
link[2:2] = ["-DALLOW_BORG", "-I", str(source / "src"), "-I", str(source / "src/tests")]
observer_slot = next(i for i, arg in enumerate(link) if arg.endswith("/effects/chain.c.o"))
link[observer_slot] = str(here / "scenario.c")

with tempfile.TemporaryDirectory(prefix="c-refresh-688-") as directory:
    profile = Path(directory)
    (profile / "borg.txt").write_bytes((source / "src/borg/borg.txt").read_bytes())
    binary = profile / "observer"
    link[link.index("-o") + 1] = str(binary)
    subprocess.run(link, cwd=build, check=True)
    for mode in ("unlight", "torch", "frontier", "known"):
        env = os.environ | {"LC_ALL": "C.UTF-8", "LM644_MODE": mode, "LM644_PROFILE": directory}
        run = subprocess.run([binary, "-v"], cwd=game, env=env, text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=True)
        print(run.stdout, end="")
        expected = 0 if args.expected == "official" and mode in ("unlight", "frontier") else 1
        if f"finished: {expected}/1 passed" not in run.stdout or "OUTCOME " not in run.stdout:
            raise SystemExit(f"Unexpected result for {mode}")
