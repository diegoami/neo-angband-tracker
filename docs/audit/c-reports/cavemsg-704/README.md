# cavemsg-704: cave monsters are taken for earthquakes

Native evidence for [issue 704](https://github.com/diegoami/neo-angband-tracker/issues/704). Fix: `8b817de44f85a2cc034f8b0bb90a8bf1c8b81dc3` (`task/cavemsg-704`).

The game makes each of the six "cave" monsters recover from a stun, attack and die,
and prints its own messages. On the base all 18 are read as `QUAKE:Somebody`; with the
fix they are read as pain, hit and death reactions. The wolf and the three earthquake
messages are unchanged. Output: [before](before.txt), [after](after.txt).

Limits: texts come from the message log rather than the screen, the three earthquake
texts are copied from the source, and only the queued reaction is compared.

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

Seed 704, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
