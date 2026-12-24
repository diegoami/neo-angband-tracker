# necrosight-692 and darkfrontier-693

Native evidence for [issue 692](https://github.com/diegoami/neo-angband-tracker/issues/692) and [issue 693](https://github.com/diegoami/neo-angband-tracker/issues/693).

| Tree | Commit |
| --- | --- |
| Base, official C master | `df767401d73577d5164d635fe8203eb5c95d0470` |
| Necromancer sight fix (`task/necrosight-692`) | `95cddc5ad01f8699a3f94fa35dd0d25f78da99a8` |
| Both fixes (`task/darkfrontier-693`, on top of the first) | `77a7a4cb95cf76e71e67928c25d1ef961d932040` |

## Result

A character stands in a dark dead-end corridor at depth 5.

| Case | Base | Necromancer fix | Both |
| --- | --- | --- | --- |
| Necromancer, no light, levels 1 to 50: light map against the game's view, distances 1 to 9 | wrong at all 7 levels | equal at all 7 | equal at all 7 |
| Level 20 Necromancer, an orc 3 grids away has left | still believed there, danger 24 | forgotten, danger 0 | as before |
| Warrior with a torch, light map (control) | equal | identical | identical |
| Warrior, an orc 1 grid away has left (control) | forgotten | identical | identical |
| Warrior with a torch, only distance 2 unknown | not explored | not explored | explored |
| Same corridor, nothing unknown (control) | no step | identical | identical |

Output: [base](base.txt), [Necromancer fix](necrosight.txt), [both](both.txt).
Gates on all three trees, Debug: no compiler warnings, 986/986 unit, 5/5 frontend.

## Reproduce

For each tree, with `SOURCE` a checkout and `BUILD` an empty directory:

```sh
export LC_ALL=C.UTF-8
cmake -S SOURCE -B BUILD -DSUPPORT_BORG=ON -DSUPPORT_TEST_FRONTEND=ON -DSUPPORT_GCU_FRONTEND=ON -DCMAKE_BUILD_TYPE=Debug -DPRIVATE_USER_PATH=/tmp/necrosight-user
make -C BUILD && make -C BUILD unittest-effects-chain
python3 run-fixture.py SOURCE BUILD --expected base   # or: necrosight, both
```

Seed 692, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.

## Interventions and limits

- `borg-flow-dark.c` is compiled into the observer to call its static method 2.
- The corridor, the character's level and the orc are placed directly. The orc is
  deleted without a message and the clock is advanced one step by hand.
- These are map, belief and single-decision results. No full game was played.
- Dim light of strength 1 on a Necromancer is covered by the formula, not by a case.
- `borg_light_beam()` still uses the plain light value; see
  [issue 697](https://github.com/diegoami/neo-angband-tracker/issues/697).
