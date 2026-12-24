# Fourteen C Borg drafts together — 2026-12-24

Branch `test/combined-2026-12-24` (`c59bff7a0ab7a7e75af279f86c4e014558fbdbb5`): official C master
`df767401d73577d5164d635fe8203eb5c95d0470` plus PRs
[1](https://github.com/diegoami/neo-angband-tracker/pull/1), [699](https://github.com/diegoami/neo-angband-tracker/pull/699), [700](https://github.com/diegoami/neo-angband-tracker/pull/700), [701](https://github.com/diegoami/neo-angband-tracker/pull/701),
[702](https://github.com/diegoami/neo-angband-tracker/pull/702), [703](https://github.com/diegoami/neo-angband-tracker/pull/703), [705](https://github.com/diegoami/neo-angband-tracker/pull/705) to [712](https://github.com/diegoami/neo-angband-tracker/pull/712).
A test branch, not a proposal.

## Merge and tests

All fourteen merge without conflicts. No compiler warnings, 986/986 unit and 5/5
frontend tests. All 12 fixtures, covering 13 of the PRs, pass. PR 1 has no fixture here.

## Real games

`play.c` starts a new Human, runs the game's own loop without a display, and lets the
Borg play until it dies, 30,000 normal-speed player turns pass, or 60 seconds are up.
Nine classes, seeds 11 to 16, starting at level 1 and at level 20 with 3000 gold.

| 54 games each | Deaths | Mean max depth | Mean level reached |
| --- | --- | --- | --- |
| Start at level 20, base | 5 | 7.9 | 20.4 |
| Start at level 20, combined | 5 | 8.5 | 20.4 |
| Start at level 1, base | 40 | 2.6 | 4.2 |
| Start at level 1, combined | 40 | 2.7 | 4.4 |

No crash and no stall. The differences are too small to call an improvement: games
diverge early, so equal seeds are not matched pairs.

## Lighting (PR 712)

Twelve games per version (Mage, Priest, Paladin, Blackguard; seeds 11 to 13; level 20),
logged with `diag.c`.

| | Base | Combined |
| --- | --- | --- |
| Times the Borg lit its surroundings | 4951 | 3069 |
| Of those, with nothing dark within one grid | 2775 (56%) | 0 |

Light beams rose from 408 to 1638, mostly because two Blackguards found a Rod of
Light. No grid was used more than three times in a row.

## Sanitizer

27 games of the combined version under AddressSanitizer and UndefinedBehaviorSanitizer:
no report. Leak checking was off.

## Limits

Short games at shallow depth, one race. Nothing here exercises deep levels, and the
effect of the other PRs on play was not measured separately.
