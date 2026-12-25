# sellrefused-713: trying forever to sell what the shops refuse

Native evidence for [issue 713](https://github.com/diegoami/neo-angband-tracker/issues/713). Fix: `426c0e67c99897d8ca27f6db77549e3442ce2ba5` (`task/sellrefused-713`).

A level 40 Warrior in town has one spare item and plans a sale with the production
`borg_think_shop_sell_useless()`. The game prices an Amulet of Inertia <-2> at 0. The
base plans to sell it, the fix does not. A Dagger and a Spear are sold on both.
Output: [before](before.txt), [after](after.txt).

The first version (`ce40609cb`) asked for the price whenever an item was examined, and its
fixture lacked an include that newer compilers require. Both were pointed out by an external
review and are changed.

Limits: the plan is tested, not the visit to the shop. The endless loop itself was seen
in a headless game of a test build.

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

Seed 713, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
