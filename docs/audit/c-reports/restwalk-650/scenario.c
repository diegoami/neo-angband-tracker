/* Synthetic native C fixture for restwalk-650.  Not part of the fix.
 *
 * A level 20 Priest with full hit points and almost no mana stands in a long
 * corridor.  Up to 60 times, the resting calls of borg_think_dungeon() are made
 * in their order: go on to the resting place, rest, or look for one.  Moves are
 * carried out by the fixture.
 *
 *   uneasy   a little danger everywhere: too much for borg_recover() to rest
 *            for mana, too little for borg_check_rest() to rule a place out
 *   refuge   the same, except for the east end, which is safe (control: it
 *            goes there and rests)
 *   safe     no danger (control: it rests at once)
 *
 * Interventions: the corridor, the mana and the borg's fear are set directly,
 * and the fear does not fade while the test runs.
 *
 *   hurt     mana is full but hit points are low; the whole corridor is calm
 *            enough to rest for mana, but not for hit points
 *   rod      a Rod of Recall is recharging; the east end is calm enough to
 *            rest for that, though not for mana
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
#include "message.h"
#include "mon-msg.h"
#include "mon-timed.h"
#include "effects.h"
#include "project.h"
#include "source.h"
#include "player-util.h"
#include "ui-term.h"
#include "ui-prefs.h"
#include "borg/borg-cave.h"
#include "borg/borg-cave-util.h"
#include "borg/borg-cave-view.h"
#include "borg/borg-caution.h"
#include "borg/borg-fight-attack.h"
#include "borg/borg-item-val.h"
#include "borg/borg-light.h"
#include "borg/borg-recover.h"
#include "borg/borg-messages.h"
#include "borg/borg-projection.h"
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
#define W 40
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

static void build_level(void)
{
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        if (y != 12 || x < 2 || x > 36)
            square_set_feat(cave, loc(x, y), FEAT_GRANITE);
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
    Rand_quick = false; Rand_state_init(650);
    if (!player_make_simple("Human", "Priest", "RestWalk650")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    cave = t_build_arena(H, W);
    build_level();
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(18, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 5;
    player_exp_gain(player, player_exp[20 - 2] * player->expfact / 100 + 1);
    character_dungeon = true;
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    known_item(TV_FOOD, "Ration of Food", 8);
    if (streq(mode, "rod")) known_item(TV_ROD, "Recall", 1)->timeout = 50;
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

/* A place that is calm enough for one kind of rest only. */
static void set_limits(void)
{
    /* mana is full, so the calmer limit for mana does not help */
    if (streq(mode, "hurt")) {
        player->csp = player->msp; player->chp = player->mhp / 4;
    }
    borg_find_all_items(); borg_notice(true);
    int hp = borg.avoidance = borg.trait[BI_CURHP];
    memset(borg_fear_region, 0, sizeof(borg_fear_region));
    memset(borg_fear_monsters, 0, sizeof(borg_fear_monsters));
    for (int x = 0; x < W; x++)
        borg_fear_monsters[12][x] = streq(mode, "hurt") ? 2 : x > 30 ? hp / 10 : hp / 4 + 1;
    if (streq(mode, "rod")) borg_fear_region[1][3] = hp / 20;
}

static int scenario(void *state)
{
    int moves = 0, idle = 0, rests = 0;
    char path[400] = "";
    player->csp = 1;
    borg_notice(true);
    int hp = borg.trait[BI_CURHP];
    borg.avoidance = hp;
    memset(borg_fear_region, 0, sizeof(borg_fear_region));
    memset(borg_fear_monsters, 0, sizeof(borg_fear_monsters));
    if (!streq(mode, "safe"))
        for (int x = 0; x < W; x++) {
            if (streq(mode, "refuge") && x > 30) continue;
            borg_fear_monsters[12][x] = hp / 10;
        }
    if (!streq(mode, "safe"))
        for (int r = 0; r < 3; r++)
            if (!streq(mode, "refuge")) borg_fear_region[1][r] = hp / 20;
    if (streq(mode, "refuge")) { borg_fear_region[1][0] = borg_fear_region[1][1] = hp / 20; }
    if (streq(mode, "hurt") || streq(mode, "rod")) { set_limits(); hp = borg.avoidance; }
    int p = borg_danger(borg.c.y, borg.c.x, 1, true, false);
    printf("SETUP mode=%s hp=%d/%d mana=%d/%d danger=%d limit_to_rest=%d may_rest_here=%d\n", mode,
        hp, borg.trait[BI_MAXHP], borg.trait[BI_CURSP], borg.trait[BI_MAXSP], p,
        borg.avoidance / 10, borg_check_rest(borg.c.y, borg.c.x));
    borg.goal.type = 0;
    for (int i = 0; i < 60; i++) {
        borg_flush();
        bool acted = borg_flow_old(GOAL_RECOVER) || borg_recover() || borg_flow_recover(50);
        const char *k = drain();
        if (!acted) { idle++; continue; }
        if (strchr(k, 'R')) { rests++; break; }
        int dir = 0;
        for (const char *c = k; *c; c++) if (*c >= '1' && *c <= '9') dir = *c - '0';
        if (!dir) { idle++; continue; } /* some other action */
        monster_swap(player->grid, loc_sum(player->grid, ddgrid[dir]));
        update_view(cave, player);
        borg.c = player->grid;
        moves++;
        my_strcat(path, format("%d ", player->grid.x), sizeof(path));
    }
    bool good = streq(mode, "uneasy") || streq(mode, "hurt") ? moves == 0 : rests == 1;
    printf("OUTCOME mode=%s moves=%d rested=%d left_to_other_goals=%d path=%s%s\n", mode, moves, rests, idle, path, good ? "ok" : "WRONG");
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

const char *suite_name = "native-c/restwalk-650";
struct test tests[] = { { "scenario", scenario }, { NULL, NULL } };
