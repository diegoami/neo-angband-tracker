# darkvein-652: exploration stalls next to a vein it will not dig

Native evidence for [issue 652](https://github.com/diegoami/neo-angband-tracker/issues/652). Fix: `fe6aa0fc01f089f39ec8d4be084799e84f4a9fb6` (`task/darkvein-652`).

A level 30 Warrior explores a corridor whose west end is unknown. With a Shovel it
can dig magma but not quartz, so the mining code stays out. On the base it walks to
a magma vein with treasure and then does nothing for the remaining 58 of 60 calls.
With the fix it explores the end in 12 moves. The three controls (no vein, rubble,
and a Pick that can mine) are identical. Output: [before](before.txt), [after](after.txt).

Limits: the level and the Borg's map are placed directly, the fixture carries out the
moves, and only the mining and exploration calls of a turn are made. Vault walls were
not tested.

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
