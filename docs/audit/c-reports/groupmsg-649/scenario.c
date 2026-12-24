/* Synthetic native C fixture for groupmsg-649.  Not part of the fix.
 *
 * Monsters the borg is tracking die or vanish together, and the game reports
 * them in one message.  The text goes to the production borg_parse(), and the
 * borg then updates its records.
 *
 *   die        three wolves die ("3 wolves die.")
 *   dark       the same, five grids away in the dark, sensed by telepathy
 *   derived    three of a race whose plural is not in monster.txt die
 *   stun       three wolves recover from a stun
 *   unseen     three wolves the player cannot see die ("3 monsters die.")
 *   one        one wolf of three dies (control)
 *
 * What is measured: how many deaths of the right race the borg counts, how
 * often it blames a player ghost, and how many it still believes are there.
 *
 * Interventions: the monsters are placed and removed directly; the text is
 * taken from the game's message log, not read off the screen.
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
    Rand_quick = false; Rand_state_init(649);
    if (!player_make_simple("Human", "Warrior", "GroupMsg649")) return 1;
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
    bool dark = streq(mode, "dark");
    int px[3] = { 19, 18, 17 }, py[3] = { 11, 11, 11 };
    if (dark) {
        px[0] = px[1] = 23; px[2] = 24; py[0] = 12; py[1] = 13; py[2] = 12;
        player->timed[TMD_TELEPATHY] = 500;
        player->upkeep->update |= PU_BONUS;
        update_stuff(player);
    }
    struct monster *mon[3];
    bool stun = streq(mode, "stun"), unseen = streq(mode, "unseen");
    int n = streq(mode, "one") ? 1 : 3;
    const char *race = "wolf";
    if (streq(mode, "derived"))
        for (int i = 1; i < z_info->r_max - 1; i++)
            if (r_info[i].name && !r_info[i].plural && r_info[i].level > 5
                && !rf_has(r_info[i].flags, RF_UNIQUE)
                && !rf_has(r_info[i].flags, RF_INVISIBLE)
                && !rf_has(r_info[i].flags, RF_NAME_COMMA)) { race = r_info[i].name; break; }
    for (int i = 0; i < 3; i++) {
        mon[i] = t_add_monster(cave, loc(px[i], py[i]), race);
        mflag_on(mon[i]->mflag, MFLAG_AWARE);
        update_mon(mon[i], cave, true);
    }
    int ridx = mon[0]->race->ridx, ghost = z_info->r_max - 1;
    borg_update();
    int before = 0, after = 0;
    for (int i = 1; i < borg_kills_nxt; i++) if (borg_kills[i].r_idx == ridx) before++;
    if (before != 3) { printf("SETUPFAIL tracked=%d\n", before); return 1; }
    int deaths = borg_race_death[ridx], ghosts = borg_race_count[ghost];

    for (int i = 0; i < n; i++) {
        if (unseen) mflag_off(mon[i]->mflag, MFLAG_VISIBLE);
        add_monster_message(mon[i], stun ? MON_MSG_NOT_DAZED : MON_MSG_DIE, false);
    }
    show_monster_messages();
    char text[256] = "";
    for (int i = 0; i < 20 && !text[0]; i++)
        if (message_str(i)[0] && !prefix(message_str(i), "#") && (isdigit((unsigned char)message_str(i)[0]) || prefix(message_str(i), "The ")))
            my_strcpy(text, message_str(i), sizeof(text));
    if (!stun) for (int i = 0; i < n; i++) delete_monster(cave, loc(px[i], py[i]));

    borg_parse(NULL);
    borg_msg_num = 0;
    char copy[256];
    my_strcpy(copy, text, sizeof(copy));
    borg_parse(copy);
    borg_parse(NULL);
    borg.goal.g = loc(px[1], py[1]);
    borg.time.now++;
    borg_update();
    for (int i = 1; i < borg_kills_nxt; i++) if (borg_kills[i].r_idx == ridx) after++;
    deaths = borg_race_death[ridx] - deaths;
    ghosts = borg_race_count[ghost] - ghosts;
    int want_deaths = stun || unseen ? 0 : n;
    bool good = text[0] && ghosts == 0 && deaths == want_deaths && after == (stun ? 3 : 3 - n);
    printf("OUTCOME mode=%s game_said=\"%s\" deaths_counted=%d of %d blamed_on_ghost=%d still_tracked=%d really_there=%d %s\n",
        mode, text, deaths, want_deaths, ghosts, after, stun ? 3 : 3 - n, good ? "ok" : "WRONG");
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

const char *suite_name = "native-c/groupmsg-649";
struct test tests[] = { { "scenario", scenario }, { NULL, NULL } };
