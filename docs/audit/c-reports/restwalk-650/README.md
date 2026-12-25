# restwalk-650: pacing between resting places

Native evidence for [issue 650](https://github.com/diegoami/neo-angband-tracker/issues/650). Fix: `eb60318e4a6c9cfdff8cda557f0ecd671f3c9042` (`task/restwalk-650`).

A level 20 Priest with 1 of 33 mana stands in a long corridor with danger 21, above the
limit of 14 for resting. On the base it paces between x=25 and x=32 for all 60 steps.
With the fix it does not set off. When the east end is calm it goes there and rests on
both; the fix stops one step earlier.

Two cases were added after an external review. A Priest with full mana but few hit points
paces on the base (57 moves) and on the first version of the fix (`69f761ab3`), and stays with
the current one. A Priest with a recharging Rod of Recall walks to a place calm enough to
rest for that on the base and with the current fix; the first version did not go.
 Output: [before](before.txt), [after](after.txt).

Limits: fear values are set directly, within the limits `borg_check_rest()` accepts, and
do not fade. Only the resting calls of a turn are made.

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

Seed 650, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
