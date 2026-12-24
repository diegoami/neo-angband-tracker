# beamrubble-653: lighting the same corridor again and again

Native evidence for [issue 653](https://github.com/diegoami/neo-angband-tracker/issues/653). Fix: `960a61bea010579b38cd2e028fc90c3a72a24f89` (`task/beamrubble-653`).

A Warrior with a torch and a Wand of Light stands at the end of a dark, unexplored
corridor. `borg_light_beam()` is asked ten times, and the game's beam is fired each time
the wand is aimed. With passable rubble in the next grid the base uses ten charges and
learns nothing. The two controls use one charge on both. Output: [before](before.txt), [after](after.txt).

Limits: the corridor is placed directly and the beam is fired with `project()`.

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

Seed 653, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
