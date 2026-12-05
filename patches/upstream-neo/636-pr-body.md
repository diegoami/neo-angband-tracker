**Title:** Walk class starting equipment in C's parser order (prepended list)

**Compare/open:** https://github.com/neostryder/neo-angband/compare/master...diegoami:neo-angband-tracker:offer/636-class-equip-order?expand=1
(base `71993e287`, 2 commits, `git format-patch` copy in `636-class-equip-order.patch`)

## What this changes

`bindClass` mapped `rec.equip` in file order. C's `parse_class_equip` prepends each entry to `c->start_items`, so `player_outfit` visits the starting kit in reverse file order. Because each entry rolls its quantity from the RNG, the TypeScript character gave the random counts to different kinds than C does. This reverses the bound list to match, and keeps two existing fixtures explicit about order.

## Where the original says so

- `reference/src/init.c:3615-3616` in `parse_class_equip`: `si->next = c->start_items; c->start_items = si;`

## How it proves itself

- [x] Tests that fail without this change: with `bind.ts` restored to current `master`, 3 tests fail (the native prepended-order bind, the `test_equip0` bind, and the seed-303 quantities and gold). With the change they pass.
- [x] A new fixture of RNG state and quantities from the native compiled game (seed 303, `angband/angband` `e473720ed`) is the oracle, so the expected values do not come from the TypeScript.
- [x] `pnpm build`, lint and the full `vitest run` are green on this branch alone: 739 files / 15680 tests pass, 12 skips as on `master`.

## Is this core, or a mod?

Core: it is a parity fix toward the 4.2.6 behaviour, not an improvement.

Prepared with AI assistance (Claude Code); see AI_USAGE_POLICY.md. Tracked on our side as diegoami/neo-angband-tracker#636.
