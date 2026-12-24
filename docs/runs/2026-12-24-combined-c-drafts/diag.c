/* Headless driver: a new character, the game's real loop, the borg on its
 * inkey hook.  One line of results at the end. */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "cmd-core.h"
#include "game-event.h"
#include "game-input.h"
#include "game-world.h"
#include "init.h"
#include "message.h"
#include "monster.h"
#include "player.h"
#include "player-birth.h"
#include "player-calcs.h"
#include "player-util.h"
#include "ui-command.h"
#include "ui-display.h"
#include "ui-game.h"
#include "ui-map.h"
#include "ui-output.h"
#include "ui-event.h"
#include "target.h"
#include "ui-target.h"
#include "ui-init.h"
#include "ui-input.h"
#include "ui-prefs.h"
#include "ui-term.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-io.h"
#include "borg/borg-item.h"
#include "borg/borg-trait.h"
#include "borg/borg-think.h"
#include "borg/borg-cave.h"
#include "borg/borg.h"
#include <locale.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

static term screen;
static const char *watch[] = { "# Illuminating the dungeon", "# Illuminating this hallway",
    "# Assuming player ghost", "# Lighted the darkened", "# Resting to gain Mana", NULL };
static long seen[8], quakes, keys, frozen;
static long limit;
static time_t t0; static int wall;
static struct loc maxg;

static void pre_turn_refresh(void)
{
	if (character_dungeon) {
		/* Redraw map */
		player->upkeep->redraw |= (PR_MAP | PR_STATE);
		player->upkeep->redraw |= (PR_MONLIST | PR_ITEMLIST);
		handle_stuff(player);

		if (OPT(player, show_target) && target_sighted()) {
			struct loc target;
			target_get(&target);
			move_cursor_relative(target.y, target.x);
		} else {
			move_cursor_relative(player->grid.y, player->grid.x);
		}

		(void)Term_fresh_all();
	}
}

static errr xtra(int n, int v)
{
    static long idle;
    (void)v;
    if (n == TERM_XTRA_EVENT && v) { Term_keypress(ESCAPE, 0); idle++; }
    return 0;
}
static errr noop_curs(int x, int y) { return 0; }
static errr noop_wipe(int x, int y, int n) { return 0; }
static errr noop_text(int x, int y, int n, int a, const wchar_t *s) { return 0; }

static void report(const char *end)
{
    printf("RESULT end=%s turn=%ld clevel=%d maxdepth=%d depth=%d hp=%d/%d gold=%ld exp=%ld secs=%ld by=\"%s\"",
        end, (long)turn, player->max_lev, player->max_depth, player->depth, player->chp, player->mhp,
        (long)player->au, (long)player->max_exp, (long)(time(NULL) - t0), player->is_dead ? player->died_from : "");
    for (int i = 0; watch[i]; i++) printf(" n%d=%ld", i, seen[i]);
    printf("\n"); fflush(stdout);
}
static void crash(int sig) { printf("CRASH signal=%d ", sig); report("crash"); _exit(3); }
static void on_alarm(int sig) { report("walltime"); _exit(0); }

int setup_tests(void **state) { return 0; }
int teardown_tests(void *state) { return 0; }

static int play(void *state)
{
    const char *profile = getenv("P_PROFILE");
    int seed = atoi(getenv("P_SEED"));
    limit = atol(getenv("P_TURNS")); wall = atoi(getenv("P_SECS"));
    t0 = time(NULL);
    setlocale(LC_CTYPE, "C.UTF-8");
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    create_needed_dirs();
    term_init(&screen, 80, 24, 1024);
    screen.xtra_hook = xtra; screen.curs_hook = noop_curs; screen.wipe_hook = noop_wipe; screen.text_hook = noop_text;
    screen.mapped_flag = true;
    Term_activate(&screen); angband_term[0] = &screen;
    cmd_get_hook = textui_get_cmd;
    init_display();
    if (!init_angband()) return 1;
    textui_init();
    Rand_quick = false; Rand_state_init(seed);
    if (!player_make_simple(getenv("P_RACE"), getenv("P_CLASS"), "Tester")) { printf("SETUPFAIL birth\n"); return 1; }
#ifndef NOCRASH
    signal(SIGSEGV, crash); signal(SIGABRT, crash); signal(SIGFPE, crash);
#endif
    signal(SIGALRM, on_alarm); alarm(wall);
    savefile[0] = 0;
    if (getenv("P_LEV") && atoi(getenv("P_LEV")) > 1) {
        player_exp_gain(player, player_exp[atoi(getenv("P_LEV")) - 2] * player->expfact / 100 + 1);
        player->au = 3000;
        player->upkeep->update |= PU_BONUS | PU_HP | PU_SPELLS;
        update_stuff(player);
        player->chp = player->mhp; player->csp = player->msp;
    }
    event_signal(EVENT_LEAVE_INIT); event_signal(EVENT_ENTER_GAME); event_signal(EVENT_ENTER_WORLD);
    player->upkeep->autosave = false;
    if (!character_dungeon) prepare_next_level(player);
    on_new_level();
    player->upkeep->playing = true;
    borg_init();
    if (borg_init_failure) { printf("SETUPFAIL borg\n"); return 1; }
    borg_reinit_options();
    borg.status.active = true;
    borg_update_entrypoint(true);
    uint16_t last = messages_num();
    long loops = 0, still = 0; int32_t lastturn = turn;
    while (!player->is_dead && player->upkeep->playing && turn < limit) {
        pre_turn_refresh();
        int dk = 0, fl = 0; struct loc pg = player->grid; int32_t t1 = turn; long s0 = seen[0], s1 = seen[1];
        for (int i = 0; i < 9; i++) { struct loc g = loc_sum(pg, ddgrid_ddd[i]); if (square_in_bounds_fully(cave, g) && square_ispassable(cave, g)) { fl++; if (!square_isglow(cave, g)) dk++; } }
        int room = square_isroom(cave, pg), csp = player->csp;
        cmd_get_hook(CTX_GAME);
        run_game_loop();
        /* notes made since the last look */
        for (int i = 0; i < 12 && i < messages_num(); i++) {
            const char *m = message_str(i);
            if (streq(m, "@@mark")) break;
            for (int w = 0; watch[w]; w++) if (prefix(m, watch[w])) seen[w] += message_count(i);
        }
        if (seen[0] > s0 || seen[1] > s1) { int dk2 = 0; for (int i = 0; i < 9; i++) { struct loc g = loc_sum(pg, ddgrid_ddd[i]); if (square_in_bounds_fully(cave, g) && square_ispassable(cave, g) && !square_isglow(cave, g)) dk2++; }
            printf("DIAG %s turn=%d at=%d,%d room=%d floors=%d dark=%d dark_after=%d sp=%d->%d\n", seen[0] > s0 ? "room" : "beam", (int)t1, pg.x, pg.y, room, fl, dk, dk2, csp, player->csp); }
        if (seen[1] > s1 || seen[0] > s0) { char row[4][8]; int D[4][2] = {{0,-1},{0,1},{1,0},{-1,0}};
            for (int q = 0; q < 4; q++) { for (int i = 0; i < 6; i++) { int gx = pg.x + D[q][0]*(i+1), gy = pg.y + D[q][1]*(i+1); int f = (gx>0&&gy>0&&gx<DUNGEON_WID&&gy<DUNGEON_HGT) ? borg_grids[gy][gx].feat : 99; row[q][i] = f==FEAT_NONE?'?':f==FEAT_FLOOR?'.':f==FEAT_PASS_RUBBLE?':':f==FEAT_LAVA?'~':f==FEAT_OPEN||f==FEAT_BROKEN?'d':f==FEAT_CLOSED?'+':f==FEAT_RUBBLE?'%':f==FEAT_LESS||f==FEAT_MORE?'s':'#'; } row[q][6]=0; }
            printf("MAP N%s S%s E%s W%s light=%d offs=%d,%d last=%s|%s|%s\n", row[0], row[1], row[2], row[3], borg.trait[BI_LIGHT], Term->offset_x, Term->offset_y, message_str(0), message_str(1), message_str(2)); }
        message_add("@@mark", MSG_GENERIC);
        loops++;
        if (turn == lastturn) { if (++still > 20000) { report("stuck_no_time"); _exit(0); } } else { still = 0; lastturn = turn; }
        if (!borg.status.active || !inkey_hack) { 
            printf("NOTE stopped: %s | %s | %s\n", message_str(1), message_str(2), message_str(3)); report("borg_stopped"); _exit(0); }
    }
    report(player->is_dead ? "died" : "limit");
    _exit(0);
}
const char *suite_name = "play";
struct test tests[] = { { "play", play }, { NULL, NULL } };
