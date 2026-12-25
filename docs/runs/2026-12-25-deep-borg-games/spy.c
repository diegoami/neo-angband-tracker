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
#include "obj-desc.h"
#include "obj-gear.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-util.h"
#include "object.h"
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
#include "borg/borg-danger.h"
#include "borg/borg-flow-kill.h"
#include "borg/borg-item-wear.h"
#include "borg/borg-trait-swap.h"
#include "borg/borg-trait.h"
#include "borg/borg-think.h"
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
static void give(int tval, const char *name, int n)
{
    struct object_kind *k = lookup_kind(tval, lookup_sval(tval, name));
    if (!k) { printf("NOTE no kind %s\n", name); return; }
    struct object *o = object_new();
    object_prep(o, k, 20, RANDOMISE);
    o->number = n; o->known = object_new();
    object_set_base_known(player, o); object_flavor_aware(player, o);
    inven_carry(player, o, true, false);
}
/* The last commands: where, and what the borg noted. */
#define RING 400
static struct { struct loc g; int32_t t; char note[72]; } ring[RING];
static long nring; static int loops_said;
static void tail(int n)
{
    int c = messages_num();
    for (int i = MIN(n, c - 1); i >= 0; i--) if (!streq(message_str(i), "@@mark")) printf("  LOG %s%s\n", message_str(i), message_count(i) > 1 ? format(" (x%d)", message_count(i)) : "");
}
static struct keypress (*real_hook)(int);
static int spying;
static struct keypress spy(int f)
{
    struct keypress k = real_hook(f);
    if (spying > 0) { spying--; char row[3][82];
        for (int r = 0; r < 3; r++) { for (int x = 0; x < 80; x++) { int a; wchar_t c; Term_what(x, r, &a, &c); row[r][x] = c > 31 && c < 127 ? c : ' '; } row[r][80] = 0; for (int x = 79; x >= 0 && row[r][x] == ' '; x--) row[r][x] = 0; }
        printf("KEY %s | %s | %s\n", k.code == ESCAPE ? "ESC" : k.code == KC_ENTER ? "ENTER" : format("%c", (int)k.code), row[0], row[1]); }
    if (!inkey_hack) spying = 0;
    return k;
}
static void spy_on(void)
{
    printf("PACK\n");
    for (int i = 0; i < z_info->pack_size; i++) { struct object *o = player->upkeep->inven[i]; if (!o) break; char n[90]; object_desc(n, sizeof(n), o, ODESC_FULL, player);
        printf("  %d %s value=%d known_value=%d borg_value=%d worth_id=%d\n", i, n, object_value_real(o, 1), object_value(o, 1), borg_items[i].value, object_fully_known(o)); }
    borg_notice(true);
    printf("SWAP weapon_swap=%d armour_swap=%d danger_now(avg,!full)=%d\n", weapon_swap, armour_swap, borg_danger(borg.c.y, borg.c.x, 1, true, false));
    for (int i = 1; i < borg_kills_nxt; i++) if (borg_kills[i].r_idx) printf("  KILL %s at %d,%d awake=%d dist=%d danger=%d\n", r_info[borg_kills[i].r_idx].name, borg_kills[i].pos.x, borg_kills[i].pos.y, borg_kills[i].awake, distance(borg.c, borg_kills[i].pos), borg_danger_one_kill(borg.c.y, borg.c.x, 1, i, true, false));
    printf("AT %d,%d feat=%d goal=%d kill_here=%d\n", borg.c.x, borg.c.y, borg_grids[borg.c.y][borg.c.x].feat, borg.goal.type, borg_grids[borg.c.y][borg.c.x].kill);
    for (int i = 1; i < borg_kills_nxt; i++) if (borg_kills[i].r_idx && distance(borg.c, borg_kills[i].pos) < 6) { struct monster *mm = square_monster(cave, borg_kills[i].pos); printf("  NEAR rec=%d %s at %d,%d awake=%d when=%d now=%d grid_kill=%d game_has=%s midx=%d\n", i, r_info[borg_kills[i].r_idx].name, borg_kills[i].pos.x, borg_kills[i].pos.y, borg_kills[i].awake, (int)borg_kills[i].when, (int)borg.time.now, borg_grids[borg_kills[i].pos.y][borg_kills[i].pos.x].kill, mm ? mm->race->name : "nothing", borg_kills[i].m_idx); }
    real_hook = inkey_hack; inkey_hack = spy; spying = 60;
}
static void look_for_loop(void)
{
    static struct { const char *s; int n; } top[RING];
    int nt = 0, places = 0; struct loc p[8];
    if (loops_said >= 6) return;
    for (int i = 0; i < RING; i++) {
        int k; for (k = 0; k < places; k++) if (loc_eq(p[k], ring[i].g)) break;
        if (k == places) { if (places == 7) return; p[places++] = ring[i].g; }
        for (k = 0; k < nt; k++) if (streq(top[k].s, ring[i].note)) break;
        if (k == nt) { top[nt].s = ring[i].note; top[nt++].n = 0; }
        top[k].n++;
    }
    loops_said++;
    int o = nring % RING;
    printf("LOOP turn=%d gameturns=%d places=%d depth=%d hp=%d/%d sp=%d/%d", (int)turn, (int)(ring[(o + RING - 1) % RING].t - ring[o].t), places, player->depth, player->chp, player->mhp, player->csp, player->msp);
    for (int r = 0; r < 5; r++) { int b = -1; for (int k = 0; k < nt; k++) if (top[k].n > 0 && (b < 0 || top[k].n > top[b].n)) b = k; if (b < 0) break; printf(" | %d x %s", top[b].n, top[b].s); top[b].n = 0; }
    printf("\n"); if (loops_said <= 2) tail(12);
    if (loops_said == 1) spy_on();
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
        int dep = getenv("P_DEP") ? atoi(getenv("P_DEP")) : 1;
        player_exp_gain(player, player_exp[atoi(getenv("P_LEV")) - 2] * player->expfact / 100 + 1);
        player->au = 60000 + 6000 * dep;
        player->max_depth = player->recall_depth = dep;
        give(TV_SCROLL, "Word of Recall", 6); give(TV_POTION, "Cure Light Wounds", 10);
        give(TV_SCROLL, "Phase Door", 15);
        give(TV_SCROLL, "Teleportation", 5); give(TV_FOOD, "Ration of Food", 8);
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
        cmd_get_hook(CTX_GAME);
        run_game_loop();
        /* notes made since the last look */
        for (int i = 0; i < 12 && i < messages_num(); i++) {
            const char *m = message_str(i);
            if (streq(m, "@@mark")) break;
            for (int w = 0; watch[w]; w++) if (prefix(m, watch[w])) seen[w] += message_count(i);
        }
        { int q = nring++ % RING; ring[q].g = player->grid; ring[q].t = turn; ring[q].note[0] = 0;
          for (int i = 0; i < 8 && i < messages_num(); i++) { const char *m = message_str(i); if (streq(m, "@@mark")) break; if (m[0] == '#') { my_strcpy(ring[q].note, m, sizeof(ring[q].note)); } }
          if (nring % RING == 0) look_for_loop(); }
        message_add("@@mark", MSG_GENERIC);
        loops++;
        if (turn == lastturn) { if (++still > 20000) { report("stuck_no_time"); _exit(0); } } else { still = 0; lastturn = turn; }
        if (!borg.status.active || !inkey_hack) { 
            printf("NOTE stopped\n"); tail(30); report("borg_stopped"); _exit(0); }
    }
    if (player->is_dead) { printf("DEATH\n"); tail(45); }
    report(player->is_dead ? "died" : "limit");
    _exit(0);
}
const char *suite_name = "play";
struct test tests[] = { { "play", play }, { NULL, NULL } };
