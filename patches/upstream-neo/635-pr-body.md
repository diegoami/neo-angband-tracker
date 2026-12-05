**Title:** Insert new store and home stock at the head, as C `pile_insert` does

**Compare/open:** https://github.com/neostryder/neo-angband/compare/master...diegoami:neo-angband-tracker:offer/635-store-stock-prepend?expand=1
(base `71993e287`, 3 commits, `git format-patch` copy in `635-store-stock-head-insert.patch`)

## What this changes

`storeCarry` and `homeCarry` appended a new stock entry with `push`. C inserts it at the head of the pile, so the TypeScript store and home listed new stock in the opposite order, and `store_maint`'s random-index deletions then removed different items and advanced the RNG differently. This inserts at the head, and re-pins the seeded stock hash that was recorded with the old order.

## Where the original says so

- `reference/src/store.c:977` (`store_carry`) and `reference/src/store.c:891` (`home_carry`) call `pile_insert`
- `reference/src/obj-pile.c:167` `pile_insert` links the new object in front of `*pile`

A merged stack keeps its position (the merge branch returns before the insert), which a test covers.

## How it proves itself

- [x] Tests that fail without this change: with `store.ts`/`transact.ts` restored to current `master`, 5 tests fail (home prepend and merged-stack position, `pile_insert` order, the discounted-stock merge, and the seeded-stock hash). With the change they pass.
- [x] A new fixture of RNG checkpoints taken from the native compiled game (seed 303, first two general-store maintenance passes, `angband/angband` `e473720ed`) is the oracle for the order, so the expected values do not come from the TypeScript.
- [x] `pnpm build`, lint and the full `vitest run` are green on this branch alone: 739 files / 15681 tests pass, 12 skips as on `master`.
- The seeded-stock hash in `store.test.ts` changes on purpose, because it pinned the old order.

## Is this core, or a mod?

Core: it is a parity fix toward the 4.2.6 behaviour, not an improvement.

Prepared with AI assistance (Claude Code); see AI_USAGE_POLICY.md. Tracked on our side as diegoami/neo-angband-tracker#635.
