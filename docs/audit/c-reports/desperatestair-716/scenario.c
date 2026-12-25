/* Synthetic native C fixture for desperatestair.  Not part of the fix.
 *
 * A level 30 Warrior stands in the open, in excessive danger, next to a
 * staircase in an alcove.  The production borg_caution() is asked what to do;
 * a move is carried out by the fixture.  Once the Warrior is on the staircase
 * the monster is out of sight, and borg_caution() is asked again.
 *
 *   danger   does it take the staircase it fled to?
 *   down     the same with a staircase down
 *   later    it is kept from the staircase, and walks over it 20 moves later
 *            in safety: it must not take it then
 *   calm     no monster, and it is put on the staircase (control: it stays)
 *
 * Interventions: the level and the monster are placed directly.  The monster
 * is taken away when the Warrior reaches the alcove, as if out of sight.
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
#include "store.h"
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
#include "borg/borg-fight-defend.h"
#include "borg/borg-item-val.h"
#include "borg/borg-item-wear.h"
#include "borg/borg-store-sell.h"
#include "borg/borg-trait-swap.h"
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
    square_set_feat(cave, loc(18, 11), streq(getenv("FIX_MODE"), "down") ? FEAT_MORE : FEAT_LESS);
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
    Rand_quick = false; Rand_state_init(716);
    if (!player_make_simple("Human", "Warrior", "DesperateStair")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    cave = t_build_arena(H, W);
    build_level();
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(18, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 7;
    player_exp_gain(player, player_exp[30 - 2] * player->expfact / 100 + 1);
    character_dungeon = true;
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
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

static int scenario(void *state)
{
    char k1[64] = "", k2[64];
    bool danger = !streq(mode, "calm");
    bool down = streq(mode, "down");
    struct monster *mon = NULL;
    borg_grids[11][18].feat = down ? FEAT_MORE : FEAT_LESS;
    if (down) { track_more.num = 1; track_more.x[0] = 18; track_more.y[0] = 11; }
    else { track_less.num = 1; track_less.x[0] = 18; track_less.y[0] = 11; }
    borg.stair_less = borg.stair_more = false;
    if (danger) {
        mon = t_add_monster(cave, loc(19, 12), "stone troll");
        mflag_on(mon->mflag, MFLAG_AWARE);
        update_mon(mon, cave, true);
        borg_update(); borg_notice(true);
        borg_grids[11][18].feat = down ? FEAT_MORE : FEAT_LESS;
        if (down) { track_more.num = 1; track_more.x[0] = 18; track_more.y[0] = 11; }
    else { track_less.num = 1; track_less.x[0] = 18; track_less.y[0] = 11; }
        int p = borg_danger(borg.c.y, borg.c.x, 1, true, false);
        borg.avoidance = p - 1;
        borg.stair_less = borg.stair_more = false;
        borg_flush();
        borg_caution();
        my_strcpy(k1, drain(), sizeof(k1));
        if (!strchr(k1, '8')) { printf("SETUPFAIL did not flee to the stairs: danger=%d keys=%s | %s | %s\n", p, k1, message_str(0), message_str(1)); return 1; }
        delete_monster(cave, loc(19, 12));
        for (int i = 1; i < borg_kills_nxt; i++) if (borg_kills[i].r_idx) borg_delete_kill(i);
        memset(borg_fear_region, 0, sizeof(borg_fear_region)); memset(borg_fear_monsters, 0, sizeof(borg_fear_monsters));
    }
    borg.time.now += streq(mode, "later") ? 20 : 1;
    monster_swap(player->grid, loc(18, 11));
    borg.c = player->grid;
    borg.avoidance = player->chp;
    borg.goal.type = 0;
    borg_notice(true);
    borg_flush();
    borg_caution();
    my_strcpy(k2, drain(), sizeof(k2));
    bool took = strchr(k2, down ? '>' : '<') != NULL;
    bool want = danger && !streq(mode, "later");
    printf("OUTCOME mode=%s keys_in_danger=\"%s\" keys_on_stairs=\"%s\" takes_stairs=%d %s\n", mode, k1, k2, took, took == want ? "ok" : "WRONG");
    require(took == want);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/desperatestair-716";
struct test tests[] = { { "scenario", scenario }, { NULL, NULL } };
