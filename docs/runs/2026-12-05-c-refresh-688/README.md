# Run record: C refresh triage (#688), 2026-12-05

Owner: native C lane ([checkpoint #207](https://github.com/diegoami/neo-angband-tracker/issues/207), `session:c`).
Task: [#688](https://github.com/diegoami/neo-angband-tracker/issues/688).
Append-only once committed (RULES 10).

## Pins, options, limits

| | |
| --- | --- |
| Before | `574b618c3bfec595f3503a58f8e488b1c4ae3a46` (`c-borg-reference`, unchanged) |
| After | `57ec343debeb743092e1b58de48eaeb1255268b0` (`angband/master`, local `c-original`), 37 commits ahead |
| Build | `cmake -DSUPPORT_BORG=ON -DSUPPORT_TEST_FRONTEND=ON -DCMAKE_BUILD_TYPE=Debug`, isolated task worktrees from the pristine C base, no docs-bearing master, no Neo tree |
| Gates | `LC_ALL=C.UTF-8`, private `HOME`; pin 966/966 unit + 5/5 frontend; master 967/967 + 5/5; master+residual trees (`killpower-662-zero-r2`, `iswarded-198-r2`, `deepdescent-590-r2`) 967/967 + 5/5 each |
| Fixtures | synthetic native observers (`scenario.c` linked into the unit-test lib), real engine and production `borg_notice()` / `borg_update()`; fixed RNG seed per fixture; before = pin, after = master unless stated |
| Limits | Synthetic scenes, not saved games. Retained independent branches were only clean-merge plus compile checked (103 heads, 0 warnings merged on master), not re-run against a fixture. `c-upstream-watch` was **not** run, see below. |

## Verdicts

"Covers" means the official hunk makes ours redundant; evidence is patch-id or blob-id equality
or a fail-before/pass-after fixture with controls. Import (a normal merge of `angband/master`
into `workbench/c-borg`) is prepared locally as `wb-merge-57ec343de` (clean, no conflicts) and
is **not pushed**: the session may push only to its own development branch. The source issues
therefore stay open and carry the temporary `merged-upstream` label (RULES 9) until the import lands.

| Official commit | Our branch / issue | Verdict | Fixture result |
| --- | --- | --- | --- |
| `559d1c5d1` light map | `task/lightmap-644-short` (#684), issue #644 | covers; `borg-cave-light.c` and `borg-light.c` blobs byte-identical | `lightmap-644`: forget fails on pin, passes on master; adjacent control identical |
| | `task/lightmap-644` (#660) | competing implementation, retire | |
| | `parked/lightmap-644-unlight-review` (#685) | textual conflict, stays parked | |
| `d6649b9fc` brand | `task/c-borg-light-mod-once` (#349), issue #238 | covers (duplicate `BI_LIGHT` add removed) | `light-238`: Phial `bi_light` 8 to 4, torch control identical |
| | issue #237 (no branch) | covered (`ELEM_FIRE` to `ELEM_ACID` for `BI_RACID`) | `racid-237` (new): acid and fire fail on pin, pass on master, `none` control identical |
| | `c-borg-brand-need-single` (#240), `swapacid-199` | independent: duplicate brand-need block and the `ELEM_ELEC` swap-acid bug are still in master | merge-clean + compile only |
| `25122558f` haste | `task/speedmodel-648` (#665), issue #648 | covers (+10 haste, +10 terror, -10 slow, stone skin -5 via message-driven temp flags) | `speedmodel-648`: slow, terror, fast_terror, slow_terror fail on pin, pass on master; none and fast controls identical |
| | issue #646 gate 1 | covered: player messages are parsed before monster messages | `haste-646`: `expire_msg` and `overlap` fail on pin, pass on master; `monster_msg` control passes on both |
| | issue #646 gate 2 | **not** covered, and now has a consequence: the periodic sync never clears the temp flag, and `BI_SPEED` is read from it | `haste-646` `missed_end`: master `borg_speed=120` vs `engine_speed=110` (pin read `player->timed`, so it was right) |
| `380ab3038` `borg_flow_kill` | `task/flowkillhall-98` (#98) | covers, patch-id identical | `flowkillhall-98`: leak and hall fail on pin, pass on master; controls identical |
| | `c-borg-exact-unseen-name` | independent (`borg_locate_kill` still uses the `It` prefix match) | |
| `53a2faa39` health bar | `task/killpower-662` (#669), `exp/killpower-bar-a` (#678), issue #662 | covers (net diffs patch-id identical to each other and to the official idea); `-a1` (#680) and `-acap` (#679) are alternatives, retire | `killpower-662`: fails on pin, passes on master; old `zero_alive` control now differs by design (0 hp alive reads as the 10% bar) |
| | `task/killpower-662-zero` (#681) | **partial**: residual kept, rebased as `killpower-662-zero-r2` | `zero-681` (new): `ant_zero` thrust value 0 on master, 6 with residual; `ant_one`, `ant_full` controls byte-identical |
| `f51461807` recall rest | `task/recallpoison-661` (#672), issue #661 | covers, patch-id identical | `recallpoison-661`: lethal_cure, lethal_no_cure, boundary fail on pin, pass on master; `unpoisoned` control identical; `survivable` differs by design (potion instead of rest) |
| `186b37d5d` stairs return / `ran` | `task/stairphase-34` (#573), issue #34 | covers (`borg_caution_phase` replaced by `borg_safe_to_phase`; the old branch would no longer compile) | `stairphase-34`: upstair and antisummon fail on pin, pass on master; three controls identical |
| | `task/deepdescent-590` | **partial** (conflicts): residual rebased as `deepdescent-590-r2`, `borg_teleport_off_level(bool allow_delayed)` on upstream's `ran` block | `deepdescent-590`: `dd-phase` fails on master, passes on r2; control identical |
| | `stairreturn-230`, `c-borg-stair-track-break`, `c-borg-munchkin-stair-grid` | independent (title similarity only) | merge-clean + compile only |
| `894e9741d` reincarnate keyset | `task/rebirthkey-52` (#579), issue #52 | covers (`all_letters_nohjkl`) | `rebirthkey-52`: race8, class8, race7 fail on pin, pass on master; control differs only in the random name |
| `9e4fdff22` repeated commands | none | independent (`borg_failure` becomes `borg.status.failure`; no branch uses it except stairphase-34) | |
| `fd411b295` ring slot | `ringslot-86`, `c-borg-both-ring-slots`, `wearskip-85` | independent (`borg_backup_swap` vs `borg_best_stuff_aux` / `borg_equips_ring`) | |
| older heads | `c-borg-reaction-reset`, `c-borg-safer-swap`, `slay-traits`, `slay-traits-max` | already adopted at the pin; the single textual conflict is a stale base. Retire | |
| `task/iswarded-198` | partial (conflict in the moved messages block) | rebased by hand as `iswarded-198-r2` on upstream's structure, keeps only the `square_in_bounds` guard at both glyph checks | `rune-town` fails on master, passes on r2; `hit-town` already passes on master; three controls identical |

## Residual patches

`patches/upstream-c/` holds three single-commit patches against `57ec343de`:
`killpower-662-zero-r2`, `iswarded-198-r2`, `deepdescent-590-r2`. The local branches are
not pushed.

## Workflow audit (RULES 14)

The range changes `dos.yaml` (key timing and `xvfb-run` instead of `sudo Xvfb`) and `release.yaml`
(Windows packaging step: explicit DLL copy with an `ldd` check). There is no change to an `on:`
trigger, job, secret, tag or release job. `node tools/check-fork-workflows.mjs` passes (11 inherited
jobs restricted to `neostryder/neo-angband`), but it covers only the Neo workflows, not the C ones;
that gap is backlog [#206](https://github.com/diegoami/neo-angband-tracker/issues/206). No tag was created or moved.

## Upstream watch

`node tools/c-upstream-watch.mjs` was **not run**: this session cannot read `angband/angband` through
`gh` (REST returns 403) and attaching it was denied. The 2026-12-04 baseline stays. No Rust repository
or board was read.

## Layout

`fixtures/{haste-646,zero-681,racid-237}/`: new observers and `run-cases.py` with before/after logs and
results. `results/<pkg>/`: results JSON for the other fixtures (pin = `before`, master = `after`).
The older observers live on their `task/*-evidence` branches.
