# ownfoe-721: hunting a remembered monster on the borg's own grid

Native evidence for [issue 721](https://github.com/diegoami/neo-angband-tracker/issues/721). Fix: `a42206c72410bec07aad23e9e35ee9299037e176` (`task/ownfoe-721`).

A level 30 Warrior notices a sleeping poltergeist next to it, which then goes away unseen.
The Warrior steps onto that grid. After five updates the base still remembers the
poltergeist there; the fix forgets it. On the next grid it is remembered by both, and a
visible wolf is forgotten by both. Output: [before](before.txt), [after](after.txt).

Limits: the monster is placed and removed directly.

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

Seed 721, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.
