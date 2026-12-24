# youpain-647: the player's recovery is read as monster pain

Native evidence for [issue 647](https://github.com/diegoami/neo-angband-tracker/issues/647). Fix: `7d98237f030a507709bd4c1b84eec45714788910` (`task/youpain-647`).

The game ends a timed effect on the player or on a wolf and prints its own message,
which is passed to `borg_parse()`. On the base the two player recoveries queue
`PAIN:You`; with the fix they queue nothing. The three controls are identical.
Output: [before](before.txt), [after](after.txt).

Limits: texts come from the message log rather than the screen.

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

Seed 647, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
