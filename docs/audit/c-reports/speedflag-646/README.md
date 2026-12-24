# speedflag-646: the Borg keeps the wrong speed after a missed message

Native evidence for [issue 646](https://github.com/diegoami/neo-angband-tracker/issues/646), gate 2. Fix: `a475aa586cd572f86707f9e759c162ba227cda39` (`task/speedflag-646`).

A speed effect starts, the Borg notices it, and it ends without its message being seen.
The Borg's speed is then compared with the game's. All five effects are wrong on the
base and right with the fix; the two controls are identical.
Output: [before](before.txt), [after](after.txt).

Limits: timers are set and cleared by the fixture.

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

Seed 646, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
