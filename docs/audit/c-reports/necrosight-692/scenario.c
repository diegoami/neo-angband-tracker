/* Synthetic native C fixture for necrosight-692 and darkfrontier-693.
 * Not part of either fix.
 *
 * A character stands in a dark dead-end corridor at depth 5.
 *   sweep     Necromancer without a light at seven levels, raised in place:
 *             every corridor grid out to distance 9 is compared between the
 *             game's view and the borg's light map
 *   gone      level 20 Necromancer: a monster three grids away leaves, and the
 *             borg updates again.  Does it still believe the monster is there?
 *   fail      level 1 Necromancer in the dark: is the borg's failure rate for
 *             Nether Bolt the game's?
 *   faillit   the same on a permanently lit grid
 *   failoff   as fail, while the borg imagines standing off the map
 *   torch     Warrior with a Wooden Torch: same comparison as sweep (control)
 *   gonetorch Warrior, monster at distance 1 leaves (control)
 *   frontier  Warrior with a torch, only the grid at distance 2 is unknown
 *   known     the same corridor with no unknown grid (control)
 */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "game-world.h"
#include "init.h"
#include "message.h"
#include "mon-make.h"
#include "mon-util.h"
#include "monster.h"
#include "object.h"
#include "obj-gear.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-util.h"
#include "player.h"
#include "player-birth.h"
#include "player-calcs.h"
#include "player-util.h"
#include "ui-term.h"
#include "ui-prefs.h"
#include "player-calcs.h"
#include "borg/borg-caution.h"
#include "borg/borg-cave.h"
#include "borg/borg-magic.h"
#include "player-spell.h"
#include "borg/borg-cave-light.h"
#include "borg/borg-cave-util.h"
#include "borg/borg-cave-view.h"
#include "borg/borg-danger.h"
#include "borg/borg-flow.h"
#include "borg/borg-flow-kill.h"
#include "borg/borg-flow-dark.c"
#include "borg/borg-flow-stairs.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-io.h"
#include "borg/borg-item.h"
#include "borg/borg-trait.h"
#include "borg/borg-update.h"
#include "borg/borg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static term screen;
#define H 24
#define W 40

/* The corridor: floor on row 12 from x=1 to x=12 (dead end), rock
 * elsewhere.  The borg walks in from the west. */
#define CORR_Y 12
#define CORR_X0 1
#define CORR_X1 20

static struct object *known_item(int tval, const char *name, int number)
{
    struct object *obj       = object_new();
    struct object_kind *kind = lookup_kind(tval, lookup_sval(tval, name));
    if (!kind) { fprintf(stderr, "MISSING KIND %s\n", name); quit("fixture item kind missing"); }
    object_prep(obj, kind, 50, MAXIMISE);
    obj->number = number;
    obj->known = object_new();
    object_set_base_known(player, obj);
    object_flavor_aware(player, obj);
    inven_carry(player, obj, false, false);
    object_touch(player, obj);
    player_know_object(player, obj);
    return obj;
}

static const char *mode;
static bool necro(void) { return streq(mode, "sweep") || streq(mode, "gone") || prefix(mode, "fail"); }

int setup_tests(void **state)
{
    const char *profile = getenv("NS692_PROFILE");
    mode = getenv("NS692_MODE");
    if (!profile || !mode) return 1;
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    if (!init_angband()) { printf("SETUPFAIL init\n"); return 1; }
    create_needed_dirs();
    Rand_quick = false; Rand_state_init(692);
    if (!player_make_simple("Human", necro() ? "Necromancer" : "Warrior", "Sight688")) { printf("SETUPFAIL birth\n"); return 1; }
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    /* A dark arena, sculpted into a dead-end corridor.  No grid is given
     * SQUARE_GLOW, so the torch is the only light. */
    cave = t_build_arena(H, W);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            if (y != CORR_Y || x < CORR_X0 || x > CORR_X1)
                square_set_feat(cave, loc(x, y), FEAT_GRANITE);
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(5, CORR_Y));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 5;
    if (!streq(mode, "sweep") && !prefix(mode, "fail"))
        player_exp_gain(player, player_exp[18] * player->expfact / 100);
    character_dungeon = true;
    if (!necro()) {
        struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
        torch->timeout = 4000;
        inven_wield(torch, wield_slot(torch));
    }
    known_item(TV_FOOD, "Ration of Food", 5);
    player->upkeep->update |= PU_BONUS | PU_HP | PU_TORCH | PU_INVEN | PU_UPDATE_VIEW | PU_MONSTERS;
    update_stuff(player);
    player->chp = player->mhp;
    borg_init();
    if (borg_init_failure || borg_cfg[BORG_CHEAT_DEATH] || OPT(player, cheat_live)) { printf("SETUPFAIL borg\n"); return 1; }
    borg.c = player->grid;
    borg.status.active = true;
    borg.ready_morgoth = 0;
    borg.time.level = borg.time.town = borg.time.now;
    borg_equipment(); borg_inventory(); borg_notice(true);
    borg_alloc_detection();
    borg.avoidance = player->chp;
    /* The borg arrives on the level: the first production update takes
     * the new-level reset (old_depth 0 vs depth 5), which initialises the
     * old-panel and old-location state every later update depends on. */
    borg_update();
    if (borg.status.old_depth != borg.trait[BI_CDEPTH]) { printf("SETUPFAIL arrival old_depth=%d depth=%d\n", borg.status.old_depth, borg.trait[BI_CDEPTH]); return 1; }
    /* The borg's known map: the corridor it walked while it was lit.
     * The light map itself is left entirely to the production code. */
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        borg_grids[y][x].feat = square(cave, loc(x, y))->feat;
        borg_grids[y][x].info |= BORG_OKAY;
    }
    track_less.num = track_more.num = 0;
    borg_notice(true);
    borg_update_entrypoint(true);
    return 0;
}

static int scenario_light(void *state)
{
    borg_update_view();
    borg_update_light();

    if (streq(mode, "frontier") || streq(mode, "known")) {
        struct loc target = loc(borg.c.x + 2, borg.c.y);
        borg_grid *grid = &borg_grids[target.y][target.x];
        require(grid->info & BORG_VIEW);
        require(!square_isseen(cave, target));
        if (streq(mode, "frontier"))
            grid->feat = FEAT_NONE;
        bool took_step = borg_flow_dark_2(-1);
        printf("OUTCOME mode=%s step=%d targets=%d\n",
            mode, took_step, borg_temp_n);
        require(took_step == streq(mode, "frontier"));
        ok;
    }

    if (prefix(mode, "fail")) {
        if (streq(mode, "faillit")) sqinfo_on(square(cave, player->grid)->info, SQUARE_GLOW);
        player->upkeep->update |= PU_UPDATE_VIEW;
        update_stuff(player);
        borg_notice(true);
        /* borg_flow_kill_aim() imagines standing elsewhere, even off the map */
        if (streq(mode, "failoff")) borg.c = loc(5, H + 20);
        int game = spell_chance(0), est = borg_spell_fail_rate(NETHER_BOLT);
        borg.c = player->grid;
        printf("OUTCOME mode=%s level=%d grid_lit=%d game_fail=%d borg_fail=%d %s\n", mode, player->lev,
            square_islit(cave, player->grid), game, est, game == est ? "ok" : "WRONG");
        require(square_islit(cave, player->grid) == streq(mode, "faillit"));
        require(game == est);
        ok;
    }

    if (streq(mode, "gone") || streq(mode, "gonetorch")) {
        struct loc g = loc(borg.c.x + (necro() ? 3 : 1), borg.c.y);
        struct monster *mon = t_add_monster(cave, g, "cave orc");
        mflag_on(mon->mflag, MFLAG_AWARE);
        update_mon(mon, cave, true);
        borg_update();
        int k = borg_grids[g.y][g.x].kill;
        if (!monster_is_visible(mon) || k <= 0) { printf("SETUPFAIL visible=%d record=%d\n", monster_is_visible(mon), k); return 1; }
        int danger = borg_danger(borg.c.y, borg.c.x, 1, true, false);
        delete_monster(cave, g);
        /* One game turn at normal speed, then the borg looks again. */
        turn += 10;
        borg.time.now++;
        borg_update();
        bool seen = square_isseen(cave, g);
        bool still = borg_kills[k].r_idx != 0;
        borg_danger_wipe = true;
        printf("OUTCOME mode=%s level=%d game_sees_grid=%d monster_there=0 borg_believes_monster=%d danger_before=%d danger_after=%d\n",
            mode, player->lev, seen, still, danger,
            borg_danger(borg.c.y, borg.c.x, 1, true, false));
        require(seen);
        require(!still);
        ok;
    }

    static const int levels[] = { 1, 5, 6, 12, 20, 30, 50 };
    int wrong = 0;
    for (int l = 0; l < (necro() ? 7 : 1); l++) {
        if (necro() && levels[l] > player->lev) {
            player_exp_gain(player, player_exp[levels[l] - 2] * player->expfact / 100 + 1 - player->exp);
            handle_stuff(player);
            update_view(cave, player);
            borg_notice(true);
            borg_update();
        }
        char game[10], map[10];
        for (int d = 1; d <= 9; d++) {
            struct loc g = loc(borg.c.x + d, borg.c.y);
            game[d - 1] = square_isseen(cave, g) ? '1' : '0';
            map[d - 1] = (borg_grids[g.y][g.x].info & BORG_LIGHT) ? '1' : '0';
        }
        game[9] = map[9] = 0;
        printf("OUTCOME mode=%s level=%d strength=%d game=%s borg=%s %s\n",
            mode, player->lev, player->state.cur_light, game, map,
            streq(game, map) ? "ok" : "WRONG");
        if (!streq(game, map)) wrong++;
    }
    require(wrong == 0);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL; return 0;
}

const char *suite_name = "native-c/necrosight-692";
struct test tests[] = {
    {"light_map_record", scenario_light},
    {NULL, NULL}};
