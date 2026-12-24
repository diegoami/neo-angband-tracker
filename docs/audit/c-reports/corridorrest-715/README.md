# corridorrest-715: resting next to an attacking monster

Native evidence for [issue 715](https://github.com/diegoami/neo-angband-tracker/issues/715). Fix: `7debb5cc04151672e63d841b11b0514ef3dee9b7` (`task/corridorrest-715`).

A level 38 Warrior with 40 of 455 hit points stands in an anti-summon corridor, and the
production `borg_defend()` chooses. With an awake cave troll next to it the base rests;
the fix does not. With the troll four grids away, or asleep, both rest.
Output: [before](before.txt), [after](after.txt).

Limits: the corridor status and the troll are set directly.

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

Seed 715, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
