# necrosight-692 and darkfrontier-693

Native evidence for [issue 692](https://github.com/diegoami/neo-angband-tracker/issues/692) and [issue 693](https://github.com/diegoami/neo-angband-tracker/issues/693).

| Tree | Commit |
| --- | --- |
| Base, official C master | `df767401d73577d5164d635fe8203eb5c95d0470` |
| Necromancer sight fix (`task/necrosight-692`) | `f1a2c5bd8cb43def9265ce453c072039a7ce25c2` |
| Both fixes (`task/darkfrontier-693`, on top of the first) | `b8b3865849f7d7b5152805f3623808c16b913672` |

## Result

A character stands in a dark dead-end corridor at depth 5.

| Case | Base | Necromancer fix | Both |
| --- | --- | --- | --- |
| Necromancer, no light, levels 1 to 50: light map against the game's view, distances 1 to 9 | wrong at all 7 levels | equal at all 7 | equal at all 7 |
| Level 20 Necromancer, an orc 3 grids away has left | still believed there, danger 24 | forgotten, danger 0 | as before |
| Level 1 Necromancer in the dark, failure rate of Nether Bolt (game: 16%) | 16% | 16% | 16% |
| The same on a lit grid (game: 41%) | 16% | 41% | 41% |
| In the dark, while the Borg imagines standing off the map (game: 16%) | 16% | 16% | 16% |
| Warrior with a torch, light map (control) | equal | identical | identical |
| Warrior, an orc 1 grid away has left (control) | forgotten | identical | identical |
| Warrior with a torch, only distance 2 unknown | not explored | not explored | explored |
| Same corridor, nothing unknown (control) | no step | identical | identical |

Output: [base](base.txt), [Necromancer fix](necrosight.txt), [both](both.txt).
Gates on all three trees, Debug: no compiler warnings, 986/986 unit, 5/5 frontend.

The first version of the Necromancer fix (`95cddc5ad`) gave 41% in the dark. An external
review found this, and the case was added. The second version (`e88d74881`) read past the
map when the Borg imagined standing outside it, which crashed 6 of 22 headless games, all of
Necromancers. The current version ran 27 such games, 6 of them under AddressSanitizer and
UndefinedBehaviorSanitizer, without a crash or report.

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
