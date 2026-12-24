# groupmsg-649: messages about groups are blamed on a player ghost

Native evidence for [issue 649](https://github.com/diegoami/neo-angband-tracker/issues/649). Fix: `0dbbd9b432cf756243245b79c3039a60c1bf0b6d` (`task/groupmsg-649`).

Three monsters die or recover together and the game reports it in one message, which
is passed to `borg_parse()`; the borg then updates its records. On the base no death is
counted, a player ghost is blamed, and monsters that died out of sight stay tracked.
The control with a single death is identical. Output: [before](before.txt), [after](after.txt).

Limits: monsters are placed and removed directly, and the text comes from the message
log. The group form of "disappears" was not tested.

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

Seed 649, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
