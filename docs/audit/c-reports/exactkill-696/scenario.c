/* Synthetic native C fixture for exactkill-696.  Not part of the fix.
 *
 * A level 31 Human Warrior stands next to one cave troll at depth 20.  The
 * troll is at full health, so the borg's health-bar estimate is exact, and
 * its hit points are chosen from the damage the borg expects to deal:
 *
 *   kill2  damage = hp + 2   kills (control)
 *   exact  damage = hp + 1   kills: the game removes a monster below 0 hp
 *   short  damage = hp       leaves it alive at 0 hp (control)
 *
 * Each case runs one production scoring function in simulation, against an
 * awake and a sleeping troll.  "bonus" is the score above the damage itself.
 *
 * Interventions: the source file is compiled into this program so that its
 * static functions can be called; the "can I cast this" check answers yes, so
 * one Warrior can score all five attacks; the hit points are set directly; the
 * damage range for the leap is opened with target_closest.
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
#include "player-calcs.h"
#include "player-util.h"
#include "ui-term.h"
#include "ui-prefs.h"
#include "borg/borg-magic.h"
#include "borg/borg-cave.h"
#include "borg/borg-flow-stairs.h"
#include "borg/borg-init.h"
#include "borg/borg-item.h"
#include "borg/borg-projection.h"
#include "borg/borg-io.h"
#define borg_spell_okay_fail(spell, fail) (true)
#include "borg/borg-fight-attack.c"
#undef borg_spell_okay_fail
#include <stdio.h>
#include <stdlib.h>

static term screen;
#define H 24
#define W 40
#define PX 20
#define PY 12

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

int setup_tests(void **state)
{
    const char *profile = getenv("EK696_PROFILE");
    if (!profile) return 1;
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    if (!init_angband()) return 1;
    create_needed_dirs();
    Rand_quick = false; Rand_state_init(696);
    if (!player_make_simple("Human", "Warrior", "ExactKill696")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    cave = t_build_arena(H, W);
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(PX, PY));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 20;
    player_exp_gain(player, player_exp[29] * player->expfact / 100);
    character_dungeon = true;
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    struct object *sword = known_item(TV_SWORD, "Broad Sword", 1);
    inven_wield(sword, wield_slot(sword));
    known_item(TV_FOOD, "Ration of Food", 5);
    player->upkeep->update |= PU_BONUS | PU_HP | PU_TORCH | PU_INVEN | PU_UPDATE_VIEW | PU_MONSTERS;
    update_stuff(player);
    player->chp = 12;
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
    printf("SETUP seed=696 clevel=%d maxclevel=%d hp=%d avoidance=%d munchkin=%d\n",
        player->lev, borg.trait[BI_MAXCLEVEL], player->chp, borg.avoidance, borg.munchkin_mode);
    return 0;
}

static struct monster *mon;

/* Give the troll this many hit points, full health, and let the production
 * update refresh the borg's record of it. */
static borg_kill *track(int hp, bool asleep)
{
    mon->maxhp = mon->hp = hp;
    mon->m_timed[MON_TMD_SLEEP] = asleep ? 500 : 0;
    borg_update();
    borg_notice(true);
    borg.avoidance = player->chp;
    return &borg_kills[borg_grids[PY][PX + 1].kill];
}

static const struct { const char *name; int (*score)(void); } attacks[] = {
    { "thrust", borg_attack_aux_thrust },
    { "whirlwind", borg_attack_aux_whirlwind_attack },
    { "leap", borg_attack_aux_leap_into_battle },
    { "maim", borg_attack_aux_maim_foe },
    { "vampire", borg_attack_aux_vampire_strike },
};

static int blows(int a)
{
    int lev = borg.trait[BI_CLEVEL];
    if (a == 1) return (lev + 10) / 15;
    if (a == 2) return ((((lev + 5) / 15) + 2) / 4) + 1;
    if (a == 3) return lev / 15;
    return 1;
}

static int scenario_exact(void *state)
{
    static const struct { const char *name; int over; } edge[] = {
        { "kill2", 2 }, { "exact", 1 }, { "short", 0 } };
    int bad = 0;

    mon = t_add_monster(cave, loc(PX + 1, PY), "cave troll");
    if (!mon) { printf("SETUPFAIL monster\n"); return 1; }
    mflag_on(mon->mflag, MFLAG_AWARE);
    update_mon(mon, cave, true);
    borg_update();
    int k = borg_grids[PY][PX + 1].kill;
    if (k <= 0) { printf("SETUPFAIL no record\n"); return 1; }

    for (int asleep = 0; asleep < 2; asleep++)
        for (int a = 0; a < (int)N_ELEMENTS(attacks); a++) {
            track(1000, asleep);
            int dam = (a == 4) ? borg.trait[BI_CLEVEL] * 2
                : borg_thrust_damage_one(k) * blows(a);
            for (int e = 0; e < 3; e++) {
                int hp = dam - edge[e].over;
                borg_kill *kill = track(hp, asleep);
                if (kill->cur_hp != hp || kill->power != hp + 1
                    || kill->awake == (bool)asleep) {
                    printf("SETUPFAIL record cur_hp=%d power=%d awake=%d want hp=%d\n",
                        kill->cur_hp, kill->power, kill->awake, hp);
                    return 1;
                }
                borg_temp_n = 1;
                borg_temp_x[0] = PX + 1;
                borg_temp_y[0] = PY;
                target_closest = 12;
                borg_simulate = true;
                int full = borg_danger_one_kill(borg.c.y, borg.c.x, 2, k, true, true);
                int score = attacks[a].score();
                bool kills = dam > hp;
                /* A killing hit earns the whole danger bonus.  One that
                 * falls short earns a tenth, or is refused if it would wake
                 * a dangerous sleeper. */
                int want = kills ? dam + full : asleep ? 0 : dam + full / 10;
                printf("OUTCOME attack=%s state=%s case=%s damage=%d hp=%d danger=%d score=%d want=%d %s\n",
                    attacks[a].name, asleep ? "asleep" : "awake", edge[e].name,
                    dam, hp, full, score, want, score == want ? "ok" : "WRONG");
                if (score != want) bad++;
            }
        }
    printf("SUMMARY wrong=%d of %d\n", bad, 2 * 3 * (int)N_ELEMENTS(attacks));
    require(bad == 0);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/exactkill-696";
struct test tests[] = { { "exact_kill_scores", scenario_exact }, { NULL, NULL } };
