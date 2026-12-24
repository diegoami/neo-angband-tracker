/* Synthetic native C fixture for beamrubble-653.  Not part of the fix.
 *
 * A Warrior with a torch and a Wand of Light stands at the west end of a dark,
 * unexplored corridor.  Ten times the production borg_light_beam() is asked to
 * light it.  When it aims the wand, the game's own light beam is fired and the
 * borg looks again.
 *
 *   rubble    passable rubble in the next grid: the beam cannot get past it
 *   open      nothing in the way (control)
 *   wall      an unseen wall two grids away (control: one beam finds it)
 *
 * Interventions: the corridor is placed directly; the beam is fired through
 * project() with the wand's projection type, not through the aim command.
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
    if (streq(mode, "rubble")) square_set_feat(cave, loc(3, 12), FEAT_PASS_RUBBLE);
    if (streq(mode, "wall")) square_set_feat(cave, loc(4, 12), FEAT_GRANITE);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        sqinfo_off(square(cave, loc(x, y))->info, SQUARE_GLOW);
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
    Rand_quick = false; Rand_state_init(653);
    if (!player_make_simple("Human", "Warrior", "BeamRubble653")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    cave = t_build_arena(H, W);
    build_level();
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(2, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 5;
    player_exp_gain(player, player_exp[25 - 2] * player->expfact / 100 + 1);
    character_dungeon = true;
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    known_item(TV_FOOD, "Ration of Food", 8);
    struct object *wand = known_item(TV_WAND, "Light", 1);
    wand->pval = 20; wand->known->pval = 20;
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

static int scenario(void *state)
{
    int used = 0;
    char feats[8] = "";
    /* Only what the torch shows is known. */
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        if (distance(loc(x, y), player->grid) > 1) borg_grids[y][x].feat = FEAT_NONE;
    for (int i = 0; i < 10; i++) {
        borg_flush();
        bool acted = borg_light_beam(false);
        const char *k = drain();
        if (acted && strchr(k, 'a')) {
            used++;
            project(source_player(), 0, loc(W - 2, 12), 20, PROJ_LIGHT_WEAK,
                PROJECT_BEAM | PROJECT_GRID | PROJECT_KILL, 0, 0, NULL);
            update_view(cave, player);
        }
        borg.time.now++;
        borg_update();
    }
    for (int x = 3; x < 8; x++) my_strcat(feats, borg_grids[12][x].feat == FEAT_NONE ? "?" : "k", sizeof(feats));
    int want = streq(mode, "rubble") ? 0 : 1;
    printf("OUTCOME mode=%s charges_used=%d want=%d map_ahead=%s %s\n", mode, used, want, feats, used == want ? "ok" : "WRONG");
    require(used == want);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/beamrubble-653";
struct test tests[] = { { "scenario", scenario }, { NULL, NULL } };
