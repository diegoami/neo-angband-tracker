# litroom-658: lighting a room that is already lit

Native evidence for [issue 658](https://github.com/diegoami/neo-angband-tracker/issues/658). Fix: `9f1a7b955491aab68ccb6b95d397c384156f1048` (`task/litroom-658`).

A Warrior with a torch and Scrolls of Light is asked ten times, ten turns apart, whether
to light the area; the game's light effect is run for each scroll. The base reads ten
scrolls in a lit room and ten in a dark one. The fix reads none and one. The dark
corridor is identical. Output: [before](before.txt), [after](after.txt).

Limits: the room is placed directly and the Borg does not move.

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

Seed 658, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
