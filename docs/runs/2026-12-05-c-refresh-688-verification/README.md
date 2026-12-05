# Native C refresh #688 verification

Pristine C pins are `574b618c3bfec595f3503a58f8e488b1c4ae3a46` and `57ec343debeb743092e1b58de48eaeb1255268b0`. The latter is the second parent of the published workbench merge `a158c548a3313fe451cc99f8ab81a0b364d96b72`. Git reports an empty diff from official to the merge for `src/`, `tests/`, `lib/`, `CMakeLists.txt`, and the two changed workflows. Both workflow changes were audited. DOS changes key timing and Xvfb setup. Windows release copies and checks the expected DLLs. The triggers, job set, permissions, secrets and tag/release conditions have the same hunks on either side. The fork workflow checker passed for the 11 Neo jobs it covers. C workflow review was manual. See [#206](https://github.com/diegoami/neo-angband-tracker/issues/206).

The [original triage record](https://github.com/diegoami/neo-angband-tracker/blob/e703968b5/docs/runs/2026-12-05-c-refresh-688/README.md) contains the nine closure fixtures, the three initial residuals and the reasoning for the overlaps. The repeated mechanical screen has 32 overlapping published `task/c-borg-*` or `pr/c-borg-*` heads and 31 clean merges. See [screen](merge-screen.tsv) and [proposal hunk ranges](proposal-hunks.txt). An independent verdict describes a different behavior at source level, with prior compile evidence where available.

The knockout conflict in `borg-messages.c` has an empty behavioral residual. The upstream [correction at the previous pin](https://github.com/angband/angband/commit/9d062a64d0f540b880976e7dd0bcd8a31583e0a7) already made both setters use `borg.dont_react` and removed the separate flag from the readers. The new parser still sets the field for both messages before returning and `generate_keypress()` clears it after flushing. Keep the upstream structure.

## Parked light-map alternative

[PR #685](https://github.com/diegoami/neo-angband-tracker/pull/685) partially overlaps. Official `559d1c5d1` supplies the ordinary radius and `borg_check_light_only()` thresholds. Official `d6649b9fc` removes the duplicate `OBJ_MOD_LIGHT` addition. The residual source is commit `f732b4986eabe83403d4f6ec8a23648fab9883c5` on official master. It keeps only level-scaled unlight with the original equipment strength and the near exploration frontier check, for [#692](https://github.com/diegoami/neo-angband-tracker/issues/692) and [#693](https://github.com/diegoami/neo-angband-tracker/issues/693).

| Native scenario | Official | Residual |
| --- | --- | --- |
| Human Necromancer, level 20, no light item, dark floor at distances 4 and 5 | Engine sees 1/0, Borg marks 0/0 | Engine sees 1/0, Borg marks 1/0 |
| Torch control, distances 1 and 2 | Engine and Borg both 1/0 | Byte-identical |
| Torch, sole unknown cardinal grid at distance 2, production method 2 | No target or step | One target, step queued |
| All-known control | No target or step | Byte-identical |

The observer initializes the real engine and runs the production map and flow methods in a dark corridor at depth 5. RNG seed 688, stock Borg profile from each source tree, native C Debug with Borg and test frontend enabled. This is a grid and decision-level fixture. The engine is the oracle for sight, and the residual itself uses observed equipment and Borg view. No saved game or live exploration route was measured. The original `lightmap-644` observer was rerun with seed 644. The pin forgets the ant and official and residual keep it. The adjacent control is byte-identical across all three.

Native `alltests` passed on the pin (966/966 unit, 5/5 frontend), official master (967/967, 5/5), and the residual (967/967, 5/5). CMake options were `-DSUPPORT_BORG=ON -DSUPPORT_TEST_FRONTEND=ON -DSUPPORT_GCU_FRONTEND=ON -DCMAKE_BUILD_TYPE=Debug` with `LC_ALL=C.UTF-8` and a private `PRIVATE_USER_PATH`. Use the default Unix Makefiles generator and run `flock /tmp/angband-validation.lock cmake --build BUILD --target alltests` for the two fixture trees. Then run `flock /tmp/angband-validation.lock python3 run-fixture.py SOURCE BUILD --expected official` or `--expected residual` for the corresponding tree.

## Official watch

`node tools/c-upstream-watch.mjs` completed after a successful `gh` read of `angband/angband`. The runner selected only two explicitly referenced official C threads and the 100 most recently updated official Borg PRs. The [watch baseline](c-upstream-watch.json) records official head `57ec343de`. The catalogue comparison pin was `e473720ed` and the watch reported 129 changed paths against it. The command generated a fresh baseline because the previous session's local cache was unavailable. No Rust repositories or boards were polled. To compare with this snapshot in a future shell, copy it to a writable path and use that path as `MANDOS_C_WATCH_CACHE`.
