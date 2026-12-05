# Neo engine source corrections

| Defect | Upstream proposal | Fork source | Consumer boundary |
| --- | --- | --- | --- |
| [setFeat memory, source4](https://github.com/diegoami/neo-angband-tracker/issues/4) | Original [429](https://github.com/neostryder/neo-angband/pull/429), `2553cb496da46692fd64eade5f089acecdc5088e`; upstream explicitly accepted the correction and closed [428](https://github.com/neostryder/neo-angband/issues/428) completed | Existing exact executable hook imported as `9565cab2`, regressions/FORK marker `9e946f74`, normal merge `19ff25ea`, retained in verified `5928146b`; [original integration evidence](runs/2026-11-05-engine-notespot/README.md). Source issue closed after accepted resolution and already-complete fork import/checks. | [Upstream mod67 acceptance](https://github.com/neostryder/neo-angband-mod-borg/pull/67#issuecomment-6676556092) reports core1.23.0-beta.3 and port70/`440d8d9` with915 tests. Port [25](https://github.com/diegoami/neo-angband-borg-mod-tracker/issues/25) retains independent adoption authority; our source resolution changes no consumer dependency, backport or lab. |
| [disturb input-flush, source5](https://github.com/diegoami/neo-angband-tracker/issues/5) | [432](https://github.com/neostryder/neo-angband/pull/432), `e8729a285474325ca25a03534db14f8c10808794`; upstream closed the PR unmerged on 2026-11-07 and ships the correction itself | Exact existing correction/tests/docs imported as `b02adb89`; FORK provenance `94f2d1f6`; [verification and integration receipt](runs/2026-11-06-engine-input-flush/README.md) | Shipped upstream in published beta.4 (`packages/core/src/game/player-path.ts:117`); still absent from the recorded beta.3 release. That package fact changes no consumer dependency, patch removal or lab deployment. |

The preserved [exact proposal patch](../patches/upstream-neo/429-square-note-spot.patch)
contains only the original source diff; tests and the FORK marker live in the
integration commits. The [exact input-flush proposal patch](../patches/upstream-neo/432-disturb-input-flush.patch)
retains its source/tests/docs diff; original author/date are preserved by its
import commit. Other proposals (#433/#442) remain unapplied in **our** source
tree. That is a statement about this fork: upstream now ships both in published
beta.4, which is recorded in the beta.4 audit below and does not retroactively
import them here.

The pristine source reference remains `upstream/master`; `session.json` records
that source base, not a claim that upstream has accepted our carried correction.
The owned default keeps its bootstrap docs and FORK workflow guards. Published
proposal branches and tags are preserved. Source4 is resolved as recorded below;
source5 and its consumer remain independent. Canonical issues own current live
state; this ledger is a source/provenance index, not another status database.


## noteSpot resolution reconciliation — 2026-11-06

[Upstream maintainer acceptance](https://github.com/neostryder/neo-angband/pull/429#issuecomment-6676136585)
confirms trap cleanup followed by noteSpot and closes the proposal because the
public repository replays private history. Its older sentence leaving428open
is superseded by issue428's later CLOSED/completed resolution at02:56:39Z.
Trust that original-scope resolution under RULES9, rather than holding the source
issue for speculative close-door/blind/refusal concerns. An actual recurrence
after adoption requires a new linked report.

The accessible pinned public source is
[0e24e79c:trap.ts214–218](https://github.com/neostryder/neo-angband/blob/0e24e79c47adb9fd14eacdf87ba1f9be269759fa/packages/core/src/game/trap.ts#L214-L218).
It executes the same trap-side-effect then noteSpot hook as our already-integrated
source, apart from our provenance comment. The maintainer cited short commit
394825525, but the public commit endpoint cannot currently resolve it; use the
accessible immutable source above for the code comparison, not an invented full
hash. Its package manifest declares core1.23.0-beta.3; actual npm delivery is
attributed to the linked maintainer/port receipt, not inferred from that manifest.

Copyable checks from this fork:

```sh
git merge-base --is-ancestor 19ff25eac8997e8feb6b5e62eefa7ffe4d134631 5928146b85cc498ca596da16571b6ee28396ef4c
git show 5928146b85cc498ca596da16571b6ee28396ef4c:packages/core/src/game/trap.ts | sed -n '211,225p'
```

The ancestry check exited0, and the hook matches the pinned upstream executable
sequence. The existing integration retains unchanged4fail/3pass-before and
148pass-after focused controls plus normal full14150/12. Actual later
[current-fork post-merge42150196523](https://github.com/diegoami/neo-angband-tracker/actions/runs/42150196523)
passed14154/12 and package/parity/MCP/live checks. No new runtime validation is
claimed or required for this unchanged-code bookkeeping reconciliation.

Mandos's existing beta.2 package/backports and the separately installed lab do
not become beta.3 through this source closure. Preserve each patch-active
removal unit until that consumer proves its replacement. No source update,
package publication, patch removal, consumer state change or lab deployment is
part of this ledger correction. Historical run receipts remain append-only.

## Exact beta.3 integration — 2026-11-06

Owner task [299](https://github.com/diegoami/neo-angband-tracker/issues/299)
imports the exact released97ceec2925e6715ba725624a61866ab93a196a12 by normal
merge while preserving existing fork corrections/docs/workflow containment.
[Source/package audit and consumer handoff](runs/2026-11-06-engine-beta3/README.md)
records registry gitHead/integrities, actual archive hashes and independent
replacement-unit checks. Published beta.3 includes noteSpot429 and class counts0cc75;
it still lacks input-flush432 and seed/birth433. The fork keeps its existing
input-flush correction, but433 remains unapplied in this source profile.

Source4/15 were already closed after accepted source correction/import; source5/6
remain open because432/433 are still unmerged upstream and absent from the released
package. No consumer patch-active or lab state changes automatically. The earlier
resolution receipts remain historical; the new package audit establishes actual
npm delivery instead of relying only on a version string or maintainer statement.

## Published beta.4 package audit — 2026-11-15

Upstream published `1.23.0-beta.4` on 2026-11-15 01:02Z, `gitHead`
`a0f252de23eb672e2ccf12e0377a96088c66e24d`, npm `next` tag. The previously
recorded release was beta.3 at `97ceec2925e6715ba725624a61866ab93a196a12`.

Checked against the published `@rpgm-tools/neo-angband-core@1.23.0-beta.4`
tarball (sha256 `5981a43a98230af09c3cb41b9e4062dd6e4c034f43b06d716a1ba114230a1f8f`,
integrity `sha512-3ZUBdd2d+n/Tna6mW9waHTGOYDkGriFlJhqaxvaoJeMA99FiBFagWxxClwltzxaaWX9LmxYHK89HbAMKvs8uuA==`):

| Correction | beta.3 | beta.4 | Published location |
| --- | --- | --- | --- |
| noteSpot429 | present | present | `packages/core/src/game/trap.ts:217`, in the live `onFeatSet` hook |
| input-flush432 | absent | **present** | `packages/core/src/game/player-path.ts:117`, signalled unconditionally |
| seed/birth433 | absent | **present** | `packages/core/src/session/game.ts:3625`, `save.ts:1734`, `game.ts:4707` |

This changes the **published-package** facts recorded in the beta.3 receipt: that
receipt's "still lacks input-flush432 and seed/birth433" boundary no longer holds
for the released artifact. It changes nothing else. It is not a source-issue
closure, not a consumer adoption, not a patch retirement, not a lab deployment and
not a package publication by this fork. Source5 and source6 keep their own
upstream-resolution state, and each consumer keeps independent adoption authority.

The published package is not our source base. Our source reference stays the
pristine upstream tree, now `d27ed50f9e3b650a43cceda5a0c007d03cc321df`
(54 commits past the previous `765f399`, a clean fast-forward), and our own
corrections for store/home stock order ([635](https://github.com/diegoami/neo-angband-tracker/issues/635))
and class starting-equipment order ([636](https://github.com/diegoami/neo-angband-tracker/issues/636))
remain unmerged upstream as of this audit: upstream master still has
`packages/core/src/store/store.ts:669` `store.stock.push(obj)` and the
input-order `startItems` mapping at `packages/core/src/player/bind.ts:1027`.

## Exact beta.4 source adoption — 2026-11-16

Owner task [641](https://github.com/diegoami/neo-angband-tracker/issues/641)
imports release/npm gitHead `a0f252de23eb672e2ccf12e0377a96088c66e24d`
by normal merge `dc1093b3731f8e452fd10c2299577dddd77768ee` onto owned master
`0c00e7761`. All pre-release runtime commits were already ancestors of that
owned master. The merge therefore changes only 14 release/version/documentation
files; existing fork source corrections for 635/636 and workflow guards remain.
The latest edge.241 is a separate prerelease and is not selected in this adoption.
The pristine source reference pin remains `d27ed50f9`; a release import does not
replace that later source reference with an older release commit.

[Validation receipt](runs/2026-11-16-engine-beta4/README.md) records the build,
53 focused tests, aligned versions and workflow audit. Required hosted full
checks and production smoke determine readiness to merge. This is a fork source
adoption; published registry artifacts remain distinct from our fork builds.

## Disposable source packaging

This living recipe corrects the earlier beta.3 receipt's generic pack block,
which omitted the existing workspace-range pinning helper. Npm pack preserves
`workspace:*` in a manifest unless it is explicitly pinned. Apply the helper
**only in a new disposable archived source tree**, never an active checkout.
The source manifests intentionally keep workspace ranges for development.

The runtime source profile pins the approved code merge
**f576b099b18e0016e0827e43a5770a369f53e279**. Later documentation-only heads do
not replace that code identity in the consumer's exact-source profile. Official
npm beta.3 remains a different artifact at release97ceec2925e6715ba725624a61866ab93a196a12;
source4/15 replacement checks and remaining432/433 boundaries are unchanged.

Run from a Git clone containing the pinned code commit:

```sh
NEO_BETA3_ARCHIVE="$(mktemp -d /tmp/neo-beta3-source.XXXXXX)"
NEO_BETA3_PACKS="$(mktemp -d /tmp/neo-beta3-packs.XXXXXX)"
git archive f576b099b18e0016e0827e43a5770a369f53e279 | tar -x -C "$NEO_BETA3_ARCHIVE"
cd "$NEO_BETA3_ARCHIVE"
flock /tmp/angband-validation.lock sh -eu -c '
  ELECTRON_SKIP_BINARY_DOWNLOAD=1 pnpm install --frozen-lockfile
  pnpm build
  node tools/pin-workspace-ranges.mjs --write
  npm pack ./packages/core ./packages/mod-sdk ./packages/content --ignore-scripts --pack-destination "$1"
' sh "$NEO_BETA3_PACKS"
```

Record the source/archive identity and actual tarball hashes. Check packed
runtime dependency/peer/optional ranges contain no `workspace:` specifier;
Core's SDK range should be the matching published version. The helper deliberately
does not rewrite devDependencies, which consumers do not install. For source
consumer tests, the selected source SDK must also replace transitive SDK resolution
through the consumer's supported overrides; a direct SDK dependency alone is not
proof that Core used it. Keep source artifact output separate from downloaded
official packages and inspect the resulting lock graph.

This builds and packs local artifacts; it publishes nothing and does not install
or deploy a lab. The active code checkout, its manifests, owner saves and source
native-C worktrees remain untouched. The port's existing exact-source workflow
already used this helper. Source299's [interim correction](https://github.com/diegoami/neo-angband-tracker/issues/299#issuecomment-6691845982)
was recorded immediately while the source PR's valid full gate continued.

This follow-up changes only regular Markdown in existing CI-allowlisted paths;
no CI classification rule, runtime code, dependency, test, package version or
historical measurement changes. Original receipt text is preserved behind its
front-door erratum. Runtime full/live provenance belongs to PR300 and its code
merge, rather than a repeated fourteen-thousand-test run for this prose correction.

## Consumer scope supersession — 2026-11-06

The owner subsequently made Mandos a bug-fix consumer and withdrew accepted-birth/
seed433 as a mandatory runtime requirement. It prefers unpatched published beta.3;
actual Mandos command-path tests decide whether any gameplay carry is necessary.
The release audit's missing432/433 facts are not a requirement to apply both.
Source5's event-subscriber contract and source6's optional provenance proposal
remain independent upstream work; removing a consumer dependency does not mark
either source fixed. Historical enhanced profiles and patches remain preserved.

Mandos180 qualifies the published Core/harness profile separately from official
desktop/web host policy. An installed Mandos API2 controller is not in the
release's compiled first-party origin list; package tests alone do not prove
interactive stock-host compatibility. Source review found no supported
configuration-only promotion route. This follow-up does not add an origin,
bypass policy, rewrite the host or deploy the existing lab.

## Source reference refresh — 2026-12-04

Read-only refresh of two upstream references by fetch; nothing was posted upstream
and no workflow, tag, consumer, package or lab state changed. The pin is a
record only and not a claim that upstream accepted any carried correction. The
engine range was then merged into owned master; see the merge receipt below.

| Reference | Previous pin | New pin | Movement |
| --- | --- | --- | --- |
| Neo engine (`neostryder/neo-angband`, `upstream/master`) | `d27ed50f9` | `71993e2873c29eb3babf429d386c097edd93166a` (2026-11-17, "Version 1.23.0-beta.5") | 68 ahead, 0 behind: clean fast-forward |
| Official C (`angband/angband`, `angband/master`, local `c-original`) | `574b618c3` | `57ec343debeb743092e1b58de48eaeb1255268b0` (2026-12-01) | 37 ahead, 0 behind: clean fast-forward |

The engine head is the published `1.23.0-beta.5` (npm `next`, gitHead equal to the
pin). The new engine range touches no `.github` file. Our corrections for
[635](https://github.com/diegoami/neo-angband-tracker/issues/635) and
[636](https://github.com/diegoami/neo-angband-tracker/issues/636) are still not
upstream: `store.ts:681` has `store.stock.push(obj)` and `bind.ts:1034` still maps
`rec.equip` in input order. The `c-borg-reference` branch stays at `574b618c3`
as the pinned C Borg reference; the new pin is the base for new C fix branches.

The C range changes two workflows (`dos.yaml`, `release.yaml`) and 30 files under
`src/borg`; those are review signals for the C lane, not imports. Any later import
must pass the fork workflow guard audit first (`tools/check-fork-workflows.mjs`).

## Engine merge receipt — 2026-12-04

Upstream `71993e2873c29eb3babf429d386c097edd93166a` (1.23.0-beta.5) was merged
into owned master by a normal merge commit `cd3806f6a`; master is
`5bcf3322d`. There were no conflicts, no `.github` change, and all 11 inherited
repository guards pass. Corrections 635 and 636 are intact.

Local gates on the merged tree: `pnpm build`, the full suite (740 test files and
15690 tests pass, 12 existing skips, 3 skipped files), lint, the 14-site
version check (all at 1.23.0-beta.5) and the private scan. Hosted CI on
`5bcf3322d` passed (test, session, scope, Play the game; doc-contracts skipped).

One expectation changed. Upstream's new seeded-stock hash test pins a digest
recorded with `store.stock.push`. Our 635 head insertion changes which stock
`store_maint` deletes by random index, so the seeded stock and RNG stream
differ; the hash is re-pinned in `5bcf3322d` with a FORK note. Flipping the
line back to `push` made the upstream hash pass and our three `pile_insert`
tests fail, and the native C maintenance-checkpoint test still passes as the
control. This is an inherent fork divergence, not a waived assertion.

Upstream offer branches for 635 and 636 were rebuilt from pristine
`upstream/master` (`offer/635-store-stock-prepend`, `offer/636-class-equip-order`)
and stored as `patches/upstream-neo/635-store-stock-head-insert.patch` and `636-class-equip-order.patch`
(base `71993e287`; targeted tests pass, full-suite results are recorded on the checkpoint). They are not posted; the
submission decision stays with the owner. If upstream accepts 635, the hash
re-pin here can be dropped on the next engine merge.

## C refresh triage receipt — 2026-12-05

[#688](https://github.com/diegoami/neo-angband-tracker/issues/688) triaged the ten official Borg
commits in `574b618c3..57ec343de` against our open C proposals; the per-pair verdicts, fixtures
and gates are in `docs/runs/2026-12-05-c-refresh-688/`. A clean merge of `angband/master` into
`workbench/c-borg` is prepared locally (`wb-merge-57ec343de`, not pushed) and `c-borg-reference`
stays at `574b618c3`. Covered source issues carry the temporary `merged-upstream` label until the
import is pushed; three residuals are stored under `patches/upstream-c/` on base `57ec343de`.
`c-upstream-watch` was not run (no `gh` read access to `angband/angband`).

### Import receipt — 2026-12-05

`workbench/c-borg` was fast-forwarded to `a158c548a` (normal merge of `angband/master` `57ec343de`;
`src/`, `tests/` and `CMakeLists.txt` identical to the gated upstream tree, 967/967 unit and 5/5
frontend). Only the upstream `dos.yaml` and `release.yaml` changes came in; no trigger, job, secret or
tag change, and `node tools/check-fork-workflows.mjs` passes. Source issues #644, #661, #662, #98, #52,
#34, #648, #237 and #238 were closed under RULES 9 and the temporary `merged-upstream` label removed.
`c-borg-reference` stays at `574b618c3`. [#646](https://github.com/diegoami/neo-angband-tracker/issues/646)
gate 2 and the three residual patches under `patches/upstream-c/` remain open.

### Residual PRs and retired proposals — 2026-12-05

The three rebased residuals are draft PRs on a new base branch `c-original` (a mirror of
`angband/master` `57ec343de`, refreshed fast-forward only): [#689](https://github.com/diegoami/neo-angband-tracker/pull/689)
(0-hp attacks, replaces #681), [#690](https://github.com/diegoami/neo-angband-tracker/pull/690) (rune
bounds guard, replaces #452) and [#691](https://github.com/diegoami/neo-angband-tracker/pull/691) (Deep
Descent, replaces #604). Covered proposal PRs #660, #684, #349, #665, #669, #678, #679, #680, #672,
#573, #579 and #473 were closed unmerged with `c-proposal/postponed`; every branch and patch is kept.
`c-borg-reference` stays at `574b618c3`; the evidence PRs on master and #685 are untouched.
