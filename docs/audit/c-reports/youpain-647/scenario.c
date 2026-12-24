/* Synthetic native C fixture for youpain-647.  Not part of the fix.
 *
 * The game ends a timed effect on the player, or on a monster, and prints its
 * own message.  The fixture passes that exact text to the production
 * borg_parse().  Which reaction does the borg queue?
 *
 *   stun, confused         the player recovers: no monster is involved
 *   held                   the player can move again (control: this message is
 *                          not mistaken for a monster's)
 *   monster                a wolf recovers from a stun (control)
 *   hurt                   a wolf's pain message (control)
 *
 * Intervention: the text is taken from the game's message log, not read off
 * the screen.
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
    Rand_quick = false; Rand_state_init(647);
    if (!player_make_simple("Human", "Warrior", "YouPain647")) return 1;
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

static int scenario(void *state)
{
    struct monster *mon = t_add_monster(cave, loc(19, 12), "wolf");
    mflag_on(mon->mflag, MFLAG_AWARE);
    update_mon(mon, cave, true);
    borg_update();
    int race = streq(mode, "monster") || streq(mode, "hurt") ? mon->race->ridx : z_info->r_max - 1;
    bool own = race == z_info->r_max - 1;
    int eff = streq(mode, "stun") ? TMD_STUN : streq(mode, "confused") ? TMD_CONFUSED : TMD_PARALYZED;

    if (own) player_set_timed(player, eff, 5, false, false);
    if (streq(mode, "monster")) mon_inc_timed(mon, MON_TMD_STUN, 5, MON_TMD_FLG_NOFAIL | MON_TMD_FLG_NOMESSAGE);
    event_signal(EVENT_MESSAGE_FLUSH);
    borg_parse(NULL);
    borg_msg_num = 0;
    if (own) player_clear_timed(player, eff, true, false);
    else if (streq(mode, "monster")) { mon_clear_timed(mon, MON_TMD_STUN, MON_TMD_FLG_NOTIFY); }
    else { mon->hp = mon->maxhp / 2; message_pain(mon, mon->maxhp / 2); }
    show_monster_messages();
    char text[256] = "";
    /* the newest message that is not one of the borg's own notes */
    for (int i = 0; i < 20 && !text[0]; i++)
        if (message_str(i)[0] && !prefix(message_str(i), "#"))
            my_strcpy(text, message_str(i), sizeof(text));

    int seen = borg_race_count[race];
    borg_parse(text);
    borg_parse(NULL);
    char react[256] = "";
    for (int i = 0; i < borg_msg_num; i++)
        my_strcat(react, format("[%s]", borg_msg_buf + borg_msg_pos[i]), sizeof(react));
    borg.time.now++;
    borg_update();
    int counted = borg_race_count[race] - seen;
    bool pain = strstr(react, "PAIN:") != NULL;
    printf("OUTCOME mode=%s game_said=\"%s\" reaction=%s counted_as=\"%s\" times=%d %s\n",
        mode, text, react[0] ? react : "none", own ? "player ghost" : r_info[race].name,
        counted, pain == !own ? "ok" : "WRONG");
    require(pain == !own);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/youpain-647";
struct test tests[] = { { "recovery", scenario }, { NULL, NULL } };
