# staledive-655: an old wish to dive is acted on when no longer fit

Native evidence for [issue 655](https://github.com/diegoami/neo-angband-tracker/issues/655). Fix: `4b06fb6bfc377a691d55a3eabb22a1aaf97805a8` (`task/staledive-655`).

A level 25 Warrior on level 1 decides to dive through the production
`borg_leave_level()`, but knows no way down. Its supplies then change and it is
placed on a down staircase. `borg_caution()` decides. The first three cases go down
on the base and stay with the fix; the five controls go down on both.
Output: [before](before.txt), [after](after.txt).

Limits: food and hunger are set directly, the staircase step is staged, and in the
`danger` case the danger limit is set just below the measured danger.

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

Seed 655, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
