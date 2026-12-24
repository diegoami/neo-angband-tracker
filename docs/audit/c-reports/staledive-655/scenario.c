/* Synthetic native C fixture for staledive-655.  Not part of the fix.
 *
 * A level 25 Warrior on level 1 is fit to dive and decides to, through the
 * production borg_leave_level(), but knows no way down.  Its supplies then
 * change, and it steps on a down staircase while exploring.  An up staircase
 * is known.  Does borg_caution() take the borg down?
 *
 *   lowfood     one ration left
 *   hungry      hungry
 *   unprepared  two rations: less food than the borg wants for any level
 *   fit         nothing changed (control)
 *   noup        one ration left, but no up staircase is known (control)
 *   flee        two rations, fleeing the level (control)
 *   scary       one ration left, a scary monster is about (control)
 *   danger      two rations, in danger on the staircase (control)
 *
 * Interventions: the arena, the food count and the hunger timer are set
 * directly, and the borg is placed on the staircase.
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
    square_set_feat(cave, loc(10, 10), FEAT_LESS);
    square_set_feat(cave, loc(20, 12), FEAT_MORE);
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
    Rand_quick = false; Rand_state_init(655);
    if (!player_make_simple("Human", "Warrior", "StaleDive655")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    cave = t_build_arena(H, W);
    build_level();
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(18, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 1;
    player_exp_gain(player, player_exp[25 - 2] * player->expfact / 100 + 1);
    character_dungeon = true;
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    known_item(TV_FOOD, "Ration of Food", 8);
    known_item(TV_POTION, "Cure Light Wounds", 8);
    known_item(TV_SCROLL, "Phase Door", 8);
    known_item(TV_SCROLL, "Word of Recall", 4);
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

static int scenario_dive(void *state)
{
    borg_grids[10][10].feat = FEAT_LESS;
    borg_grids[12][20].feat = FEAT_FLOOR;
    if (!streq(mode, "noup")) {
        track_less.num = 1; track_less.x[0] = 10; track_less.y[0] = 10;
    }
    borg.time.level = borg.time.town = borg.time.now;
    const char *why = borg_prepared(6);
    if (why) { printf("SETUPFAIL not prepared: %s\n", why); return 1; }

    /* Think 1: decides to dive, but no way down is known. */
    borg.stair_more = borg.stair_less = false;
    bool left = borg_leave_level(false);
    bool flag = borg.stair_more;
    const char *first = string_make(drain());
    if (left || !flag) { printf("SETUPFAIL think1 left=%d flag=%d\n", left, flag); return 1; }

    /* Things change. */
    int rations = streq(mode, "fit") || streq(mode, "hungry") ? 8
        : streq(mode, "unprepared") || streq(mode, "flee") || streq(mode, "danger") ? 2 : 1;
    for (struct object *o = player->gear; o; o = o->next)
        if (tval_is_food(o)) { o->number = rations; o->known->number = rations; }
    if (streq(mode, "hungry"))
        player_set_timed(player, TMD_FOOD, PY_FOOD_HUNGRY - 1, false, false);
    player->upkeep->update |= PU_BONUS | PU_INVEN;
    update_stuff(player);

    /* The borg steps on the staircase. */
    monster_swap(player->grid, loc(20, 12));
    borg.c = player->grid;
    borg_grids[12][20].feat = FEAT_MORE;
    borg_inventory(); borg_notice(true);
    borg.goal.fleeing = streq(mode, "flee");
    borg.mon.scary = streq(mode, "scary") ? 1 : 0;
    borg.avoidance = player->chp;
    if (streq(mode, "danger")) {
        struct monster *mon = t_add_monster(cave, loc(21, 12), "cave troll");
        mflag_on(mon->mflag, MFLAG_AWARE);
        update_mon(mon, cave, true);
        borg_update();
        borg_grids[12][20].feat = FEAT_MORE;
        borg.stair_more = true;
        /* Just enough danger to count, not enough to call for an escape. */
        borg.avoidance = borg_danger(borg.c.y, borg.c.x, 1, true, false) - 1;
    }
    borg_flush();

    /* Think 2. */
    int food = borg.trait[BI_FOOD], hungry = borg.trait[BI_ISHUNGRY];
    const char *unfit = borg_prepared(2);
    if (unfit) unfit = string_make(unfit);
    borg_flush();
    bool acted = borg_caution();
    const char *k = drain();
    bool down = strchr(k, '>') != NULL;
    bool want = streq(mode, "fit") || streq(mode, "noup") || streq(mode, "flee")
        || streq(mode, "scary") || streq(mode, "danger");
    printf("OUTCOME mode=%s food=%d hungry=%d not_ready=\"%s\" think1_keys=\"%s\" acted=%d keys=\"%s\" went_down=%d want=%d %s\n",
        mode, food, hungry, unfit ? unfit : "", first, acted, k, down, want,
        down == want ? "ok" : "WRONG");
    require(down == want);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/staledive-655";
struct test tests[] = { { "stale_dive", scenario_dive }, { NULL, NULL } };
