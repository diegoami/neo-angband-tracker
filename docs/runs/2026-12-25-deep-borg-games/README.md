# Deeper headless Borg games — 2026-12-25

`deep.c` starts a Dunadan at level 30, 38 or 48 with money, supplies and a recall depth of
15, 35 or 60, and lets the Borg play for 60 seconds. Every 400 commands it checks whether
the Borg stayed within seven grids, and logs what it was doing. `spy.c` replays a seed and
shows keys, prompts and records at the first such loop.

- **Before:** the fourteen drafts of 2026-12-24 (`c59bff7a0`).
- **After:** the same plus [717](https://github.com/diegoami/neo-angband-tracker/pull/717), [718](https://github.com/diegoami/neo-angband-tracker/pull/718), [719](https://github.com/diegoami/neo-angband-tracker/pull/719) and
  [720](https://github.com/diegoami/neo-angband-tracker/pull/720). [722](https://github.com/diegoami/neo-angband-tracker/pull/722) came later and is not in these games. The branch
  `test/combined-2026-12-24` (`5b93b1a52522bf980884d8a5c4aa30fd34863466`) now has all nineteen.

54 games each: nine classes, two seeds per setting.

| Games with a loop of this kind | Before | After |
| --- | --- | --- |
| Selling what the shop refuses ([713](https://github.com/diegoami/neo-angband-tracker/issues/713)) | 1 | 0 |
| Standing still, mostly swapping two items ([714](https://github.com/diegoami/neo-angband-tracker/issues/714)) | 5 | 1, a long fight |
| On a staircase ([716](https://github.com/diegoami/neo-angband-tracker/issues/716)) | 2 | 1, a fight from the stairs |
| Resting without gaining mana ([723](https://github.com/diegoami/neo-angband-tracker/issues/723)) | 6 | 5 |

Deaths were 14 before and 10 after; mean greatest depth was 27.5 and 25.8. Games diverge
early, so these are not matched pairs and neither difference should be read as an effect.
[715](https://github.com/diegoami/neo-angband-tracker/issues/715) was found from the log of a death, not from the loop check.

Eight more games under AddressSanitizer and UndefinedBehaviorSanitizer: no report.

Limits: 60 seconds is a short game, the starting kit is simple, and one race is used.
Few games stayed below depth 30 for long.
