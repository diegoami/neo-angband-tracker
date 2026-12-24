/* Synthetic native C fixture for rubbleview-654.  Not part of the fix.
 *
 *   view, project   40 random fields of passable rubble: for every grid within
 *                   ten of the borg, compare its view, or its path for a
 *                   missile, with the game's
 *   viewfloor, viewwall, projectfloor, projectwall
 *                   the same fields with floor or granite in place of the
 *                   rubble (controls: how well the borg does on terrain it
 *                   understands)
 *   danger          a kobold archer ten grids away in a corridor, passable
 *                   rubble halfway: how dangerous does the borg think it is,
 *                   compared with granite or open floor in the same place?
 *   dangerat        the archer stands on the rubble itself (control: the game
 *                   lets it shoot from there)
 *
 * Interventions: the terrain, the borg's map of it, the archer and telepathy
 * are placed directly.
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
#include "project.h"
#include "player-util.h"
#include "ui-term.h"
#include "ui-prefs.h"
#include "borg/borg-cave.h"
#include "borg/borg-cave-util.h"
#include "borg/borg-cave-view.h"
#include "borg/borg-caution.h"
#include "borg/borg-fight-attack.h"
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

static void build_level(void) { }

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
    Rand_quick = false; Rand_state_init(654);
    if (!player_make_simple("Human", "Warrior", "RubbleView654")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    cave = t_build_arena(H, W);
    build_level();
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(18, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 5;
    player_exp_gain(player, player_exp[25 - 2] * player->expfact / 100 + 1);
    character_dungeon = true;
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    known_item(TV_FOOD, "Ration of Food", 8);
    struct object *sling = known_item(TV_BOW, "Sling", 1);
    inven_wield(sling, wield_slot(sling));
    known_item(TV_SHOT, "Iron Shot", 40);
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

static void put(int y, int x, int feat)
{
    square_set_feat(cave, loc(x, y), feat);
    borg_grids[y][x].feat = feat;
}

static int fields(void)
{
    bool project = prefix(mode, "project");
    int feat = suffix(mode, "floor") ? FEAT_FLOOR : suffix(mode, "wall") ? FEAT_GRANITE : FEAT_PASS_RUBBLE;
    int checked = 0, through = 0, missed = 0;
    for (int f = 0; f < 40; f++) {
        for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++)
            put(y, x, FEAT_FLOOR);
        for (int n = 0; n < 40; n++) {
            int y = 2 + randint0(H - 4), x = 2 + randint0(W - 4);
            if (distance(loc(x, y), player->grid) > 1) put(y, x, feat);
        }
        update_view(cave, player);
        borg.c = player->grid;
        borg_update_view();
        for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) {
            struct loc g = loc(x, y);
            if (distance(g, player->grid) > 10 || distance(g, player->grid) < 2) continue;
            bool game, b;
            if (project) {
                /* only grids a monster could stand on */
                if (!square_ispassable(cave, g)) continue;
                game = projectable(cave, player->grid, g, PROJECT_NONE);
                b = borg_projectable(borg.c.y, borg.c.x, y, x);
            } else {
                game = square_isview(cave, g);
                b = (borg_grids[y][x].info & BORG_VIEW) != 0;
            }
            checked++;
            if (b && !game) through++;
            if (!b && game) missed++;
        }
    }
    printf("OUTCOME mode=%s grids=%d borg_only=%d (%d.%d%%) game_only=%d (%d.%d%%)\n", mode, checked,
        through, through * 100 / checked, through * 1000 / checked % 10,
        missed, missed * 100 / checked, missed * 1000 / checked % 10);
    /* The borg's view is known to differ from the game's on about 5% of
     * grids behind granite.  Rubble must do no worse than that. */
    require(through * 100 < checked * 6);
    ok;
}

/* The borg's idea of the danger with this terrain at x. */
static int archer_danger(int x, int feat, bool *clear)
{
    for (int y = 1; y < H - 1; y++) for (int c = 1; c < W - 1; c++)
        put(y, c, y == 12 ? FEAT_FLOOR : FEAT_GRANITE);
    put(12, x, feat);
    update_view(cave, player);
    borg_update_view();
    borg_danger_wipe = true;
    memset(borg_fear_region, 0, sizeof(borg_fear_region));
    *clear = projectable(cave, loc(28, 12), player->grid, PROJECT_NONE);
    return borg_danger(borg.c.y, borg.c.x, 1, true, false);
}

static int scenario(void *state)
{
    if (!prefix(mode, "danger")) return fields();
    bool clear, c2;
    int x = streq(mode, "dangerat") ? 28 : 23;
    archer_danger(x, FEAT_FLOOR, &clear);
    player->timed[TMD_TELEPATHY] = 500;
    player->upkeep->update |= PU_BONUS | PU_UPDATE_VIEW | PU_MONSTERS;
    update_stuff(player);
    struct monster *mon = t_add_monster(cave, loc(28, 12), "kobold archer");
    mflag_on(mon->mflag, MFLAG_AWARE);
    update_mon(mon, cave, true);
    borg_update();
    borg_notice(true);
    if (!borg_grids[12][28].kill) { printf("SETUPFAIL no record\n"); return 1; }
    int open = archer_danger(x, FEAT_FLOOR, &c2);
    int wall = x == 28 ? -1 : archer_danger(x, FEAT_GRANITE, &c2);
    int rubble = archer_danger(x, FEAT_PASS_RUBBLE, &clear);
    int want = clear ? open : wall;
    printf("OUTCOME mode=%s archer_has_a_shot=%d danger: rubble=%d granite=%d floor=%d %s\n",
        mode, clear, rubble, wall, open, rubble == want ? "ok" : "WRONG");
    require(rubble == want);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/rubbleview-654";
struct test tests[] = { { "rubble", scenario }, { NULL, NULL } };
