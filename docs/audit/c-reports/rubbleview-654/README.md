# rubbleview-654: passable rubble is treated as transparent

Native evidence for [issue 654](https://github.com/diegoami/neo-angband-tracker/issues/654). Fix: `6be91b13c15e6cc741f9ee9570d74d3315aa980b` (`task/rubbleview-654`).

Forty random fields of passable rubble are compared, grid by grid out to distance ten,
with the game's own view and projection. The same fields with floor and with granite
show how well the Borg does on terrain it understands. A second scene places a kobold
archer behind the rubble, then on it. Output: [before](before.txt), [after](after.txt).

Limits: terrain, archer and telepathy are placed directly. The pass limit for the view
is 6%, because the Borg's view differs from the game's on 5.3% of grids with granite.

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

Seed 654, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
