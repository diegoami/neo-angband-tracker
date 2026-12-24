# swapweight-714: swapping the same two items back and forth

Native evidence for [issue 714](https://github.com/diegoami/neo-angband-tracker/issues/714). Fix: `dd64c326317fc9d1745b2b7a1d0b5a6562ba1ae3` (`task/swapweight-714`).

A level 30 Warrior wields a Shovel (+8,+8) and carries an equal one. Weight is added
until one Shovel less would make it a speed point faster. A sleeping dragon is just out
of sight. The production `borg_backup_swap()` is asked up to ten times, and each swap is
carried out. The base swaps ten times, promising danger 0 and getting 216. The fix does
not swap. The lightly loaded control is identical. Output: [before](before.txt), [after](after.txt).

Limits: weight, items and the dragon are set directly, and only the weapon swap is tested.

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

Seed 714, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
