import shlex,subprocess,sys
from pathlib import Path
src,build,out=map(lambda p:Path(p).resolve(),sys.argv[1:4]);here=Path(__file__).resolve().parent
l=shlex.split((build/"CMakeFiles/unittest-effects-chain.dir/link.txt").read_text())
l=[x for x in l if not x.startswith("-Wl,--dependency-file")]
i=next(i for i,x in enumerate(l) if x.endswith("/effects/chain.c.o"));l[i]=str(here/"play.c")
l[2:2]=["-w","-DALLOW_BORG","-I",str(src/"src"),"-I",str(src/"src/tests")]+sys.argv[4:]
l[l.index("-o")+1]=str(out);sys.exit(subprocess.run(l,cwd=build).returncode)
