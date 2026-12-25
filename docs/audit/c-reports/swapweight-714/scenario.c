/* Synthetic native C fixture for swapweight.  Not part of the fix.
 *
 * A level 30 Warrior wields a Shovel (+8,+8) and carries another one.  A sleeping baby
 * multi-hued dragon is nine grids away, just out of sight.  Weight is added until the
 * Warrior is one speed point slower than it would be without one Shovel.  Up
 * to ten times the production borg_backup_swap() is asked for a swap, and the
 * swap it asks for is carried out.
 *
 *   loaded   that weight
 *   stack    the same with two Shovels in the pack
 *   light    no extra weight (control)
 *
 * What is measured: the danger it promises itself and the danger it gets.
 *
 * Interventions: the pack, the dragon and the weight are set directly.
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
#include "obj-desc.h"
#include "obj-gear.h"
#include "ui-menu.h"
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

static void build_level(void) { square_set_feat(cave, loc(26, 12), FEAT_GRANITE); }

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
    Rand_quick = false; Rand_state_init(714);
    if (!player_make_simple("Human", "Warrior", "SwapWeight")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    cave = t_build_arena(H, W);
    build_level();
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(18, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 13;
    player_exp_gain(player, player_exp[30 - 2] * player->expfact / 100 + 1);
    character_dungeon = true;
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    known_item(TV_FOOD, "Ration of Food", 8);
    struct object *s1 = known_item(TV_DIGGING, "Shovel", 1);
    inven_wield(s1, wield_slot(s1));
    struct object *s2 = known_item(TV_DIGGING, "Shovel", streq(mode, "stack") ? 2 : 1);
    s1->to_h = s2->to_h = s1->known->to_h = s2->known->to_h = 8;
    s1->to_d = s2->to_d = s1->known->to_d = s2->known->to_d = 8;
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
    borg_find_all_items(); borg_notice(true);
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

static void refresh(void)
{
    player->upkeep->update |= PU_BONUS | PU_INVEN;
    update_stuff(player);
    borg_find_all_items(); borg_notice(true);
}
static int scenario(void *state)
{
    int swaps = 0, kept = 0, promised = -1, got = -1, first = -1;
    struct monster *mon = t_add_monster(cave, loc(27, 12), "baby multi-hued dragon");
    mflag_on(mon->mflag, MFLAG_AWARE);
    mon->mspeed = 110; /* not the small random variation */
    player->timed[TMD_TELEPATHY] = 500;
    refresh();
    update_mon(mon, cave, true);
    borg_update();
    if (!borg_grids[12][27].kill) { printf("SETUPFAIL no record\n"); return 1; }
    if (!streq(mode, "light")) {
        /* the weight at which one Shovel less is one speed point more */
        struct object *shot = known_item(TV_SHOT, "Iron Shot", 1);
        int w = borg_item_weight(&borg_items[INVEN_WIELD]);
        for (int n = 1; n < 4000; n++) {
            shot->weight = n; refresh();
            int over = borg.trait[BI_WEIGHT] - borg.trait[BI_CARRY] / 2, step = borg.trait[BI_CARRY] / 10;
            if (over >= step && (over - w) / step < over / step) break;
        }
    }
    borg.avoidance = player->chp;
    int speed = borg.trait[BI_SPEED];
    if (!weapon_swap) { printf("SETUPFAIL no swap weapon\n"); return 1; }
    for (int i = 0; i < 10; i++) {
        borg.time.now++;
        borg.avoidance = 30000;
        int p = borg_danger(borg.c.y, borg.c.x, 1, true, false);
        if (first < 0) first = p;
        borg_flush();
        if (!borg_backup_swap(p)) break;
        for (int m = 0; m < 6 && m < messages_num(); m++) if (prefix(message_str(m), "# Swapping")) { sscanf(message_str(m), "# Swapping backup.  (%d", &promised); break; }
        const char *k = drain();
        int idx = -1;
        for (int j = 0; j < z_info->pack_size; j++) if (k[0] == 'w' && k[1] == all_letters_nohjkl[j]) idx = j;
        inven_wield(player->upkeep->inven[idx], wield_slot(player->upkeep->inven[idx]));
        refresh();
        got = borg_danger(borg.c.y, borg.c.x, 1, true, false);
        swaps++;
        if (got == promised) kept++;
    }
    printf("OUTCOME mode=%s speed=%d danger=%d swaps=%d promised=%d got=%d %s\n", mode, speed, first, swaps, promised, got, swaps == kept ? "ok" : "WRONG");
    require(swaps == kept);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/swapweight-714";
struct test tests[] = { { "scenario", scenario }, { NULL, NULL } };
