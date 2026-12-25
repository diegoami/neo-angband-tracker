# darkvein-652: exploration stalls next to a vein it will not dig

Native evidence for [issue 652](https://github.com/diegoami/neo-angband-tracker/issues/652). Fix: `309a3fee279cee4455ed9a814c562d99465629ec` (`task/darkvein-652`).

A level 30 Warrior explores a corridor whose west end is unknown. With a Shovel it
can dig magma but not quartz, so the mining code stays out. On the base it walks to
a magma vein with treasure and then does nothing for the remaining 118 of 120 calls.
With the fix it explores the end in 12 moves. The three controls (no vein, rubble,
and a Pick that can mine) are identical. Output: [before](before.txt), [after](after.txt).

Two vault cases were added after an external review. With a Pick, the Warrior walks 81 grids to
a quartz wall in front of a permanent one and digs it, as on the base; the first version of the
fix (`fe6aa0fc0`) stood still. With a Shovel, a magma wall there stalls the base and not the fix.

Limits: the level and the Borg's map are placed directly, the fixture carries out the
moves, and only the mining and exploration calls of a turn are made.

Gates on both trees, Debug: no compiler warnings, 986/986 unit, 5/5 frontend.

## Reproduce

Base is official C master `df767401d73577d5164d635fe8203eb5c95d0470`. For each
commit, with `SOURCE` a checkout and `BUILD` an empty directory:

```sh
export LC_ALL=C.UTF-8
cmake -S SOURCE -B BUILD -DSUPPORT_BORG=ON -DSUPPORT_TEST_FRONTEND=ON -DSUPPORT_GCU_FRONTEND=ON -DCMAKE_BUILD_TYPE=Debug -DPRIVATE_USER_PATH=/tmp/fixture-user
make -C BUILD && make -C BUILD unittest-effects-chain
python3 run-fixture.py SOURCE BUILD --expected before   # or: after
```

Seed 652, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
