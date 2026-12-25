/* Synthetic native C fixture for darkvein-652.  Not part of the fix.
 *
 * A level 30 Warrior explores a corridor.  Everything is known except its west
 * end.  Up to 120 times, the fixture makes the borg's mining and exploration
 * calls in the order borg_think_dungeon() makes them, and carries out each
 * movement key.
 *
 *   vein     a magma vein with treasure in the wall, three grids east; the
 *            borg can dig magma but not quartz, so it does not go mining
 *   clean    plain wall there (control)
 *   rubble   the corridor's east end is rubble (control: it is dug)
 *   mine     the same vein, and a Pick good enough for quartz (control: it
 *            is mined)
 *   vault    a quartz wall in front of a permanent one, 80 grids east, no
 *            unknown grids, and the Pick: it should walk there and dig
 *   vaultmagma  the same nearby, of magma, with the Shovel: walking there
 *            is useless, because only a borg that can dig quartz digs vaults
 *
 * Interventions: the level and the borg's map of it are placed directly, and
 * moves are carried out by the fixture, one grid per key.
 */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "game-world.h"
#include "init.h"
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
#include "obj-tval.h"
#include "player-calcs.h"
#include "player-timed.h"
#include "player-util.h"
#include "ui-term.h"
#include "ui-prefs.h"
#include "borg/borg-cave.h"
#include "borg/borg-cave-util.h"
#include "borg/borg-cave-view.h"
#include "borg/borg-caution.h"
#include "borg/borg-danger.h"
#include "borg/borg-flow.h"
#include "borg/borg-flow-dark.h"
#include "borg/borg-flow-kill.h"
#include "borg/borg-flow-misc.h"
#include "borg/borg-flow-stairs.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-io.h"
#include "borg/borg-item.h"
#include "borg/borg-prepared.h"
#include "borg/borg-think-dungeon-util.h"
#include "borg/borg-trait.h"
#include "borg/borg-update.h"
#include "borg/borg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static term screen;
#define H 24
#define W 120
static const char *mode;

static struct object *known_item(int tval, const char *name, int number)
{
    struct object *obj = object_new();
    struct object_kind *kind = lookup_kind(tval, lookup_sval(tval, name));
    if (!kind) quit("fixture item kind missing");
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

/* The keys the borg has queued, as text. */
static const char *drain(void)
{
    static char buf[64];
    int n = 0;
    keycode_t k;
    while ((k = borg_inkey(true)) != 0)
        if (n < 60) buf[n++] = (k > 31 && k < 127) ? (char)k : '~';
    buf[n] = 0;
    return buf;
}

#define VX 19
static void build_level(void)
{
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        if (y != 12 || x < 2 || x > (streq(mode, "vault") ? 99 : 22))
            square_set_feat(cave, loc(x, y), FEAT_GRANITE);
    if (streq(mode, "vein") || streq(mode, "mine"))
        square_set_feat(cave, loc(VX, 11), FEAT_MAGMA_K);
    /* a permanent wall, and in front of it one that can be dug */
    if (streq(mode, "vault") || streq(mode, "vaultmagma")) {
        int x = streq(mode, "vault") ? 99 : VX;
        square_set_feat(cave, loc(x, 10), FEAT_PERM);
        square_set_feat(cave, loc(x, 11), streq(mode, "vault") ? FEAT_QUARTZ : FEAT_MAGMA);
    }
    if (streq(mode, "rubble"))
        square_set_feat(cave, loc(VX, 12), FEAT_RUBBLE);
}

int setup_tests(void **state)
{
    const char *profile = getenv("FIX_PROFILE");
    mode = getenv("FIX_MODE");
    if (!profile || !mode) return 1;
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    if (!init_angband()) return 1;
    create_needed_dirs();
    Rand_quick = false; Rand_state_init(652);
    if (!player_make_simple("Human", "Warrior", "DarkVein652")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    cave = t_build_arena(H, W);
    build_level();
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(16, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 5;
    player_exp_gain(player, player_exp[30 - 2] * player->expfact / 100 + 1);
    character_dungeon = true;
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    struct object *tool = known_item(TV_DIGGING, streq(mode, "mine") || streq(mode, "vault") ? "Pick" : "Shovel", 1);
    inven_wield(tool, wield_slot(tool));
    known_item(TV_FOOD, "Ration of Food", 8);
    player->upkeep->update |= PU_BONUS | PU_HP | PU_TORCH | PU_INVEN | PU_UPDATE_VIEW | PU_MONSTERS;
    update_stuff(player);
    player->chp = player->mhp;
    player_set_timed(player, TMD_FOOD, PY_FOOD_FULL - 1, false, false);
    borg_init();
    if (borg_init_failure) return 1;
    borg.c = player->grid;
    borg.status.active = true;
    borg.ready_morgoth = 0;
    borg.time.level = borg.time.town = borg.time.now;
    borg_equipment(); borg_inventory(); borg_notice(true);
    borg_alloc_detection();
    borg.avoidance = player->chp;
    borg_update();
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        borg_grids[y][x].feat = square(cave, loc(x, y))->feat;
        borg_grids[y][x].info |= BORG_OKAY;
    }
    track_less.num = track_more.num = 0;
    borg_notice(true);
    borg_update_entrypoint(true);
    borg_flush();
    return 0;
}

static int scenario_explore(void *state)
{
    int moves = 0, refused = 0, dug = 0, calls;
    char path[600] = "";

    /* The west end has not been seen. */
    borg.status.vault = prefix(mode, "vault");
    if (!streq(mode, "vault")) for (int y = 11; y <= 13; y++) for (int x = 1; x <= 3; x++)
        borg_grids[y][x].feat = FEAT_NONE;
    printf("SETUP mode=%s dig=%d can_dig_magma=%d can_dig_quartz=%d\n", mode,
        borg.trait[BI_DIG], borg_can_dig(false, FEAT_MAGMA_K),
        borg_can_dig(true, FEAT_QUARTZ_K));

    if (streq(mode, "mine") || streq(mode, "vein")) {
        track_vein.num = 1; track_vein.x[0] = VX; track_vein.y[0] = 11;
    }
    for (calls = 1; calls <= 120; calls++) {
        borg_flush();
        bool acted = borg_flow_old(GOAL_TAKE) || borg_flow_vein(true, 5)
            || borg_flow_vein(false, 10) || borg_flow_old(GOAL_DARK)
            || borg_flow_old(GOAL_VAULT)
            || (borg.status.vault && borg_flow_vault(35))
            || borg_flow_vein(false, 250) || borg_flow_dark(true)
            || borg_flow_dark(false);
        const char *k = drain();
        if (!acted) { refused++; continue; }
        if (strchr(k, 'T') || strchr(k, '+')) { dug++; break; }
        int dir = 0;
        for (const char *c = k; *c; c++) if (*c >= '1' && *c <= '9') dir = *c - '0';
        if (!dir) { printf("NOTE unexpected keys \"%s\"\n", k); break; }
        struct loc to = loc_sum(player->grid, ddgrid[dir]);
        if (!square_ispassable(cave, to)) { dug++; break; }
        monster_swap(player->grid, to);
        update_view(cave, player);
        borg.c = player->grid;
        borg_grids[to.y][to.x].feat = square(cave, to)->feat;
        moves++;
        my_strcat(path, format("%d ", to.x), sizeof(path));
        if (to.x <= 4) break;
    }
    bool reached = player->grid.x <= 4;
    bool want_dig = streq(mode, "rubble") || streq(mode, "mine") || streq(mode, "vault");
    bool good = want_dig ? dug == 1 : reached;
    printf("OUTCOME mode=%s moves=%d calls_doing_nothing=%d dug=%d final_x=%d reached_unknown=%d path=%s%s\n",
        mode, moves, refused, dug, player->grid.x, reached, path, good ? "ok" : "WRONG");
    require(good);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/darkvein-652";
struct test tests[] = { { "explore", scenario_explore }, { NULL, NULL } };
