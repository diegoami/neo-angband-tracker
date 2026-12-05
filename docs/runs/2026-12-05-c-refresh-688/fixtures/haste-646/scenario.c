/* Synthetic native C fixture for issue #646 (an expired haste effect can leave
 * the borg's temporary speed flag set).  Excluded from any source change.
 *
 * The borg keeps borg.temp.fast (and, since the haste rework, borg.temp.sprint,
 * terror, slow, stone_skin) as message-driven flags.  The game ends haste with
 * "You feel yourself slow down."  Before the message reordering the borg's
 * monster-message suffix table ("slow[s] down.") matched that player message
 * first, so the dedicated player handler was never reached.
 *
 * Modes (the timed effect is set through the real engine function
 * player_set_timed(), one production borg_notice() syncs the flag, then the
 * game's own end message is delivered through the production message parser
 * borg_parse()):
 *  expire_msg   TMD_FAST ends and the game's end message arrives: the flag must clear
 *  monster_msg  control: a monster's "slows down." message while the player is
 *               still hasted must NOT clear the flag
 *  overlap      TMD_FAST ends with its message while TMD_SPRINT stays active:
 *               the borg's modelled speed must still equal the engine's
 *  missed_end   observation: the timer expires with no message (a missed or
 *               flushed message): does the periodic refresh clear the flag?
 */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "game-world.h"
#include "init.h"
#include "message.h"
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
#include "player-timed.h"
#include "player-util.h"
#include "ui-term.h"
#include "ui-prefs.h"
#include "borg/borg-cave.h"
#include "borg/borg-cave-util.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-io.h"
#include "borg/borg-item.h"
#include "borg/borg-trait.h"
#include "borg/borg-update.h"
#include "borg/borg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "borg/borg-messages.h"

static void evidence_map(const char *caption)
{
    printf("MAP %s\n", caption);
    for (int y = 0; y < cave->height; ++y) {
        char row[256];
        int x;
        for (x = 0; x < cave->width && x < 255; ++x) {
            struct loc grid = loc(x, y);
            wchar_t c = f_info[square(cave, grid)->feat].d_char;
            if (loc_eq(grid, player->grid))
                c = L'@';
            row[x] = (c > 31 && c < 127) ? (char)c : '?';
        }
        row[x] = 0;
        printf("MAPROW %s\n", row);
    }
    printf("MAPEND\n");
}

static term screen;
#define H 24
#define W 40

static struct object *known_item(int tval, const char *name, int number)
{
    struct object *obj       = object_new();
    struct object_kind *kind = lookup_kind(tval, lookup_sval(tval, name));
    if (!kind) { fprintf(stderr, "MISSING KIND %s\n", name); quit("fixture item kind missing"); }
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

static const char *mode;

/* Set one timed effect through the real engine API (no message). */
static void set_timed(int idx, int v)
{
    if (v > 0)
        player_set_timed(player, idx, v, false, false);
}

int setup_tests(void **state)
{
    const char *profile = getenv("HS646_PROFILE");
    mode = getenv("HS646_MODE");
    if (!profile || !mode) return 1;
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    if (!init_angband()) { printf("SETUPFAIL init\n"); return 1; }
    create_needed_dirs();
    Rand_quick = false; Rand_state_init(646);
    if (!player_make_simple("Human", "Warrior", "Haste646")) { printf("SETUPFAIL birth\n"); return 1; }
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    /* An open floor arena; nothing here influences speed. */
    cave = t_build_arena(H, W);
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(20, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 5;
    player_exp_gain(player, player_exp[18] * player->expfact / 100);
    character_dungeon = true;
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    known_item(TV_FOOD, "Ration of Food", 5);
    player->upkeep->update |= PU_BONUS | PU_HP | PU_TORCH | PU_INVEN | PU_UPDATE_VIEW | PU_MONSTERS;
    update_stuff(player);
    player->chp = player->mhp;
    borg_init();
    if (borg_init_failure || borg_cfg[BORG_CHEAT_DEATH] || OPT(player, cheat_live)) { printf("SETUPFAIL borg\n"); return 1; }
    borg.c = player->grid;
    borg.status.active = true;
    borg.ready_morgoth = 0;
    borg.time.level = borg.time.town = borg.time.now;
    borg_equipment(); borg_inventory(); borg_notice(true);
    borg_alloc_detection();
    borg.avoidance = player->chp;
    /* The borg arrives on the level: the first production update takes
     * the new-level reset, which later state depends on. */
    borg_update();
    if (borg.status.old_depth != borg.trait[BI_CDEPTH]) { printf("SETUPFAIL arrival old_depth=%d depth=%d\n", borg.status.old_depth, borg.trait[BI_CDEPTH]); return 1; }
    printf("SETUP seed=646 mode=%s class=%s clevel=%d hp=%d depth=%d\n",
           mode, player->class->name, player->lev, player->chp, player->depth);
    return 0;
}


static int scenario_haste(void *state)
{
    int sprint_too = streq(mode, "overlap");
    char buf[128];
    set_timed(TMD_FAST, 30);
    if (sprint_too) set_timed(TMD_SPRINT, 30);
    player->upkeep->update |= PU_BONUS;
    update_stuff(player);
    borg_notice(true);
    printf("PRE fast_flag=%d borg_speed=%d engine_speed=%d\n",
           borg.temp.fast, borg.trait[BI_SPEED], player->state.speed);
    require(borg.temp.fast == 1);

    if (streq(mode, "monster_msg")) {
        my_strcpy(buf, "The wild dog slows down.", sizeof(buf));
        borg_parse(buf);
        borg_parse(NULL);
    } else {
        /* the haste timer runs out */
        player_clear_timed(player, TMD_FAST, false, false);
        player->upkeep->update |= PU_BONUS;
        update_stuff(player);
        if (!streq(mode, "missed_end")) {
            /* the game's own end message (list-player-timed / player_timed.txt) */
            my_strcpy(buf, "You feel yourself slow down.", sizeof(buf));
            borg_parse(buf);
            borg_parse(NULL);
        }
    }
    borg_notice(true);
    printf("POST fast_flag=%d borg_speed=%d engine_speed=%d fast_timer=%d sprint_timer=%d\n",
           borg.temp.fast, borg.trait[BI_SPEED], player->state.speed,
           player->timed[TMD_FAST], player->timed[TMD_SPRINT]);
    int ok_flag;
    if (streq(mode, "monster_msg"))
        ok_flag = (borg.temp.fast == 1);
    else if (streq(mode, "overlap"))
        ok_flag = (borg.temp.fast == 0 && borg.trait[BI_SPEED] == player->state.speed);
    else
        ok_flag = (borg.temp.fast == 0);
    printf("STATE fast_flag=%d borg_speed=%d engine_speed=%d\n", borg.temp.fast, borg.trait[BI_SPEED], player->state.speed);
    printf("OUTCOME flag_ok=%d fast_flag=%d\n", ok_flag, borg.temp.fast);
    require(ok_flag == 1);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL; return 0;
}

const char *suite_name = "native-c/haste-646";
struct test tests[] = {
    {"haste_flag_follows_the_game", scenario_haste},
    {NULL, NULL}};
