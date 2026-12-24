# desperatestair-716: stepping off the stairs it fled to

Native evidence for [issue 716](https://github.com/diegoami/neo-angband-tracker/issues/716). Fix: `3aa15737dd9f5c346841762d60c514f33bbb0134` (`task/desperatestair-716`).

A level 30 Warrior stands next to an up staircase and a stone troll, in excessive danger.
The production `borg_caution()` sends it to the stairs. There, with the troll out of
sight, it is asked again. The base does nothing; the fix takes the stairs. Placed on the
stairs with nothing wrong, both stay. Output: [before](before.txt), [after](after.txt).

Limits: the level is placed directly, and the troll is removed instead of hidden.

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

Seed 716, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
