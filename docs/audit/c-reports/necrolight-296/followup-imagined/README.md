# necrolight-296 follow-up: grids the Borg only imagines standing on

The first correction (`ea838de6782149c83300dccdfc06d15c099fbd86`) could crash the game.
`borg_flow_kill_aim()` moves `borg.c` to nearby grids, some of them off the map, to see
what could be cast from there. `square_islit()` then read past the map. The current
correction (`9b45bab90da0da113814f9e59663d8a1df657f43`) uses it only for the grid the
player is on. For an imagined grid it uses the light the Borg knows of.

The receipt in the folder above belongs to the first correction and is unchanged. This
folder repeats its three cases on both corrections and adds the case `imagined`.

| Case | Base `e473720ed` | First correction | Current correction |
| --- | --- | --- | --- |
| Torchless Necromancer on a lit square (game: 33%) | 8%, casts | 33%, no cast | 33%, no cast |
| Own square unlit (control) | 8%, casts | the same | the same |
| Mage on the lit square (control) | 2%, casts | the same | the same |
| Imagines a square known to be lit / another / one off the map | 8% / 8% / 8% | crashes | 33% / 8% / 8% |
| Six headless Necromancer games of 45 seconds | not run | 6 crash | 0 crash |

Output: [base](base.txt), [first](first.txt), [fixed](fixed.txt), [games](games/results.txt)
(named level-depth-seed). Debug builds, no compiler warnings, 965/965 unit and 5/5
frontend tests for the current correction.

## Reproduce

For each commit, with `SOURCE` a checkout and `BUILD` an empty directory:

```sh
export LC_ALL=C.UTF-8
cmake -S SOURCE -B BUILD -DSUPPORT_BORG=ON -DSUPPORT_TEST_FRONTEND=ON -DSUPPORT_GCU_FRONTEND=ON -DCMAKE_BUILD_TYPE=Debug -DPRIVATE_USER_PATH=/tmp/fixture-user
make -C BUILD && make -C BUILD unittest-effects-chain
python3 run-fixture.py SOURCE BUILD --expected base   # or: first, fixed
```

`games/build.py SOURCE BUILD OUTPUT -O1` builds the game driver. It reads `P_PROFILE` (a
folder holding `borg.txt`), `P_SEED`, `P_RACE`, `P_CLASS`, `P_LEV`, `P_DEP`, `P_TURNS` and
`P_SECS`, and runs in `BUILD/game`.

Limits: in the case `imagined` the position is set directly. The games are short, and show
that the crash is gone, not that the Borg plays better.
