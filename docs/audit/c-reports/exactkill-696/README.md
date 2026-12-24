# exactkill-696: a hit that exactly kills is scored as one that does not

Native evidence for [issue 696](https://github.com/diegoami/neo-angband-tracker/issues/696).
Base: official C master `df767401d73577d5164d635fe8203eb5c95d0470`.
Fix: `b8b983bbf93ea5ad76d296a7d10e1e9a111a8f3f` (`task/exactkill-696`).

A level 31 Warrior stands next to a cave troll. The troll's hit points are set
from the damage the Borg expects to deal, so that the hit kills with one point to
spare, kills exactly, or leaves the troll alive at 0 hp. Five attack-scoring
functions are run in simulation against an awake and a sleeping troll.

## Result

| Case | Base | Fix |
| --- | --- | --- |
| Damage = hp + 2, kills (10 controls) | full bonus | identical |
| Damage = hp + 1, kills exactly (10 cases) | 9 wrong | all correct |
| Damage = hp, does not kill (10 controls) | reduced or refused | identical |

The nine wrong cases match the nine changed tests one to one. The tenth exact
case, leap against an awake troll, is the one official `eaf5912fd` already
converted. Example, thrust: awake 18 instead of 101, asleep 0 instead of 79.

Full output: [before](before.txt), [after](after.txt).
Gates on both trees, Debug: no compiler warnings, 986/986 unit, 5/5 frontend.

## Reproduce

For each of the two commits, with `SOURCE` a checkout and `BUILD` an empty directory:

```sh
export LC_ALL=C.UTF-8
cmake -S SOURCE -B BUILD -DSUPPORT_BORG=ON -DSUPPORT_TEST_FRONTEND=ON -DSUPPORT_GCU_FRONTEND=ON -DCMAKE_BUILD_TYPE=Debug -DPRIVATE_USER_PATH=/tmp/exactkill-user
make -C BUILD && make -C BUILD unittest-effects-chain
python3 run-fixture.py SOURCE BUILD --expected before   # or: after
```

Seed 696, the stock `borg.txt` of each tree, gcc 13.3.0, cmake 3.28.3.

## Interventions and limits

- The source file is compiled into the observer to reach its static functions.
- The "can I cast this" check always answers yes, so one Warrior can score all
  five attacks. Whirlwind, leap, maim and vampire strike were not cast.
- The troll's hit points are set directly, and it is at full health, so the
  Borg's estimate is exact. The Borg has 12 hp, which makes the troll dangerous.
- This measures scores, not choices between attacks or outcomes in play. How often
  a hit lands exactly on this boundary is not measured.
- The refusal tests do not apply in munchkin mode, and the reduced bonus applies
  only above maximum character level 15.
