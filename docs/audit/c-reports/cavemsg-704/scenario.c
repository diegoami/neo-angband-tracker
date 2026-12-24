/* Synthetic native C fixture for the "The cave ..." messages.  Not part of the
 * fix.
 *
 * One monster stands next to a level 25 Warrior.  The game makes it recover
 * from a stun, attack, and die, and prints its own messages.  Each text is
 * passed to the production borg_parse().  Which reaction does the borg queue?
 *
 *   spider, lizard, orc, bear, ogre, troll   the six "cave" monsters
 *   wolf     another monster (control)
 *   quake    the game's three earthquake messages (control)
 *
 * Interventions: the texts are taken from the game's message log, not read off
 * the screen; the three earthquake texts are copied from the game's source.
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
#include "mon-attack.h"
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
    Rand_quick = false; Rand_state_init(704);
    if (!player_make_simple("Human", "Warrior", "CaveMsg")) return 1;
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

/* The newest message about this monster. */
static const char *said(const char *start)
{
    for (int i = 0; i < 40; i++)
        if (prefix(message_str(i), start)) return message_str(i);
    return "";
}

/* What the borg makes of it. */
static const char *reaction(const char *text)
{
    static char react[256];
    char copy[256];
    my_strcpy(copy, text, sizeof(copy));
    borg_parse(NULL);
    borg_msg_num = 0;
    borg_parse(copy);
    borg_parse(NULL);
    react[0] = 0;
    for (int i = 0; i < borg_msg_num; i++)
        my_strcat(react, format("[%s]", borg_msg_buf + borg_msg_pos[i]), sizeof(react));
    return react;
}

static int wrong = 0;
static void check(const char *what, const char *text, const char *want)
{
    const char *r = reaction(text);
    bool good = text[0] && prefix(r + 1, want);
    printf("OUTCOME mode=%s %s: game_said=\"%s\" reaction=%s %s\n", mode, what,
        text, r[0] ? r : "none", good ? "ok" : "WRONG");
    if (!good) wrong++;
}

static int scenario(void *state)
{
    if (streq(mode, "quake")) {
        check("ceiling", "The cave ceiling collapses on you!", "QUAKE:");
        check("floor", "The cave floor twists in an unnatural way!", "QUAKE:");
        check("quake", "The cave quakes!", "QUAKE:");
        require(wrong == 0);
        ok;
    }
    char name[40], start[60];
    my_strcpy(name, streq(mode, "wolf") ? "wolf" : format("cave %s", mode), sizeof(name));
    strnfmt(start, sizeof(start), "The %s ", name);
    struct monster *mon = t_add_monster(cave, loc(19, 12), name);
    mflag_on(mon->mflag, MFLAG_AWARE);
    update_mon(mon, cave, true);
    borg_update();

    mon_inc_timed(mon, MON_TMD_STUN, 5, MON_TMD_FLG_NOFAIL | MON_TMD_FLG_NOMESSAGE);
    mon_clear_timed(mon, MON_TMD_STUN, MON_TMD_FLG_NOTIFY);
    show_monster_messages();
    check("recovers", said(start), "PAIN:");

    char hit[256] = "";
    for (int i = 0; i < 200 && !hit[0]; i++) {
        player->chp = player->mhp;
        make_attack_normal(mon, player);
        const char *t = said(start);
        if (!strstr(t, "misses") && !strstr(t, "stunned")) my_strcpy(hit, t, sizeof(hit));
    }
    check("attacks", hit, "HIT_BY:");

    add_monster_message(mon, MON_MSG_DIE, false);
    show_monster_messages();
    check("dies", said(start), "DIED:");
    require(wrong == 0);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/cavemsg-704";
struct test tests[] = { { "cave_messages", scenario }, { NULL, NULL } };
