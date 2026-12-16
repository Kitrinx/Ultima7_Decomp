/* Scripted, headless runs for checking a build against another:
 *
 *   Ultima7Modern --tas walk.tas [--tas-out walk.run] [--tas-saves DIR]
 *
 * The run folder (by default the script's name with .run) must be new or empty. It holds the
 * run's settings and saves, trace.txt and what the script writes. No window opens and no sound
 * plays; the game runs on the frame clock (testinput.c) with no real sleeps, so it goes as fast
 * as the host allows and every run of one build takes the same path.
 *
 * One command a line; # starts a comment and "double quotes" keep spaces. Each command finishes
 * before the next starts. A point P is x y in screen pixels (320 to 432 by 200), "npc N" or
 * "tile X Y Z": where a click reaches that NPC or world tile now.
 *
 *   game bg|si             the game, for a program that plays both
 *   program NAME [ARGS]    runs that program alone, as --program does ("program si p" plays
 *                          the game in progress from the saves folder, with no menu)
 *   saves DIR              starts from a copy of DIR, laid out as the run's Saves folder (a
 *                          Black Gate or Serpent Isle folder holding GAMEDAT and saved games);
 *                          --tas-saves names another
 *   set NAME VALUE         a setting for the run, where the program has settings
 *   limit N                fails once N frames have passed (default 2000000)
 *   include FILE
 *   wait N                 N frames, or with t after it (wait 60t) N game ticks of 1/60 s
 *   until COND [within N]  waits for COND; fails after N frames (default 3000)
 *   expect COND            fails unless COND holds
 *   key NAME               a character, esc, enter, space, tab, backspace, up, down, left,
 *                          right, f1 to f12, with alt- or ctrl- before it for those keys
 *   type TEXT              types the text
 *   move P, click P, dclick P, rclick P, rdclick P
 *   down, up, rdown, rup   the left or right button, at the pointer
 *   walk X Y Z [within R]  right double-clicks the tile so the Avatar finds a way there, waits,
 *                          and checks the Avatar ended within R tiles (default 1)
 *   talk N                 double-clicks NPC N and waits for the conversation
 *   answer TEXT            clicks on through the text until TEXT is on offer, then picks it
 *   skip                   clicks on through the text until answers are offered or the
 *                          conversation ends
 *   shot FILE              the screen as a PPM
 *   dump WHAT FILE [ARGS]  state, flags, npcs, or arena [start length]
 *   checkpoint NAME        NAME.ppm and NAME.txt (the state), with digests in the trace
 *   log TEXT
 *   quit                   ends the run with exit code 0
 *
 * COND is a value the game reports, true when not 0, or compared with == != < <= > >=:
 * "conversation", "!combat", "flag 123", "npc.hp 5 < 10". Values: ready (the main loop waits for
 * a command), conversation, answering, clicking (the text waits for a click), dialog, combat,
 * walking, x, y, z, hour, minute, day, party, flag N, npc.x|y|z|hp|dead|party N, frame,
 * near X Y R, offered TEXT.
 *
 * A failure is written to the trace and stderr, with fail.ppm and fail.txt, and exits with 2,
 * as does a game that ends before the script.
 */
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend.h"

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

#define MAX_ARGS 12
#define MAX_INPUTS 256
#define MAX_SETTINGS 32
#define MAX_INCLUDE_DEPTH 8
#define DEFAULT_WITHIN 3000
#define DEFAULT_LIMIT 2000000
#define WALK_TRIES 3

typedef struct {
	const char *file;
	int line;
	char *text;
	int argc;
	char *argv[MAX_ARGS];
} command;

typedef struct {
	uint32_t tick;
	MTY_Event event;
	bool move;
	int16_t x, y;       /* in the game's mouse range */
} input;

static bool active;
static char run_dir[1024];
static char saves_from[1024];
static int script_game = -1;
static command program;
static int64_t frame_limit = DEFAULT_LIMIT;
static const char *setting_names[MAX_SETTINGS];
static int16_t setting_values[MAX_SETTINGS];
static int setting_count;

static command *commands;
static int command_count, command_space;
static int pc;
static bool finished;
static FILE *trace;
static MTY_Time wall_start;

/* The running command's progress. */
static bool started;
static int64_t start_frame;
static uint32_t start_tick;
static int phase, tries;

static input inputs[MAX_INPUTS];
static int input_count, input_next;

static int64_t frame_now = -1, frame_done = -1;
static int64_t steps, steps_seen;
static int16_t wait_mark = PLAT_TAS_WAIT_DONE;
/* Waits for an answer or a click begun so far. */
static int64_t waits_begun, waits_at_click;
static bool step_since_frame;

static void quit_now(int code)
{
	fflush(NULL);
	exit(code);
}

static void setup_error(const char *file, int line, const char *message)
{
	fprintf(stderr, "tas: %s:%d: %s\n", file, line, message);
	quit_now(2);
}

/* ---- Loading ---- */

static char *copy_string(const char *s)
{
	size_t n = strlen(s) + 1;
	char *copy = malloc(n);

	memcpy(copy, s, n);
	return copy;
}

/* Splits a line into words in place; "quoted words" keep their spaces. */
static int split(char *line, char **argv)
{
	int argc = 0;
	char *p = line;

	for (;;) {
		while (isspace((unsigned char) *p))
			p++;
		if (*p == '\0' || *p == '#' || argc == MAX_ARGS)
			return argc;
		if (*p == '"') {
			argv[argc++] = ++p;
			while (*p != '\0' && *p != '"')
				p++;
		} else {
			argv[argc++] = p;
			while (*p != '\0' && !isspace((unsigned char) *p))
				p++;
		}
		if (*p != '\0')
			*p++ = '\0';
	}
}

static void path_beside(char *out, size_t size, const char *script, const char *name)
{
	const char *slash = strrchr(script, '/');

	if (name[0] == '/' || slash == NULL)
		snprintf(out, size, "%s", name);
	else
		snprintf(out, size, "%.*s/%s", (int) (slash - script), script, name);
}

static void load(const char *path, int depth)
{
	size_t size;
	char *text = MTY_ReadFile(path, &size), *line, *next;
	const char *file = copy_string(path);
	int number = 0;

	if (text == NULL)
		setup_error(path, 0, "cannot read the script");
	for (line = text; line != NULL; line = next) {
		command c = {file, ++number};
		char *end;

		next = strchr(line, '\n');
		if (next != NULL)
			*next++ = '\0';
		end = line + strlen(line);
		while (end > line && (end[-1] == '\r' || isspace((unsigned char) end[-1])))
			*--end = '\0';
		c.text = copy_string(line);
		c.argc = split(line, c.argv);
		if (c.argc == 0)
			continue;
		if (strcmp(c.argv[0], "include") == 0 && c.argc == 2) {
			char included[1024];

			if (depth >= MAX_INCLUDE_DEPTH)
				setup_error(file, number, "includes nest too deep");
			path_beside(included, sizeof included, path, c.argv[1]);
			load(included, depth + 1);
		} else if (strcmp(c.argv[0], "game") == 0 && c.argc == 2) {
			script_game = strcmp(c.argv[1], "bg") == 0 ? 0 : strcmp(c.argv[1], "si") == 0 ? 1 : -2;
			if (script_game < 0)
				setup_error(file, number, "game is bg or si");
		} else if (strcmp(c.argv[0], "program") == 0 && c.argc >= 2) {
			program = c;
		} else if (strcmp(c.argv[0], "saves") == 0 && c.argc == 2) {
			path_beside(saves_from, sizeof saves_from, path, c.argv[1]);
		} else if (strcmp(c.argv[0], "set") == 0 && c.argc == 3 && setting_count < MAX_SETTINGS) {
			setting_names[setting_count] = c.argv[1];
			setting_values[setting_count++] = (int16_t) atoi(c.argv[2]);
		} else if (strcmp(c.argv[0], "limit") == 0 && c.argc == 2) {
			frame_limit = atoll(c.argv[1]);
		} else {
			if (command_count == command_space) {
				command_space = command_space ? 2 * command_space : 256;
				commands = realloc(commands, (size_t) command_space * sizeof *commands);
			}
			commands[command_count++] = c;
		}
	}
	/* The words point into text, which is kept. */
}

static bool folder_empty(const char *dir)
{
	MTY_FileList *list = MTY_GetFileList(dir, NULL);
	bool empty = list == NULL || list->len == 0;

	MTY_FreeFileList(&list);
	return empty;
}

static void copy_folder(const char *from, const char *to)
{
	MTY_FileList *list = MTY_GetFileList(from, NULL);

	if (list == NULL)
		setup_error(from, 0, "cannot read the saves folder");
	MTY_Mkdir(to);
	for (uint32_t i = 0; i < list->len; i++) {
		const char *name = list->files[i].name;
		char source[1024], target[1024];

		if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
			continue;
		snprintf(source, sizeof source, "%s/%s", from, name);
		snprintf(target, sizeof target, "%s/%s", to, name);
		if (list->files[i].dir)
			copy_folder(source, target);
		else if (!MTY_CopyFile(source, target))
			setup_error(source, 0, "cannot copy into the run folder");
	}
	MTY_FreeFileList(&list);
}

void tas_configure(int argc, char **argv)
{
	const char *script = NULL, *out = NULL, *saves = NULL;
	char path[1024];

	for (int i = 1; i + 1 < argc; i++) {
		if (strcmp(argv[i], "--tas") == 0)
			script = argv[++i];
		else if (strcmp(argv[i], "--tas-out") == 0)
			out = argv[++i];
		else if (strcmp(argv[i], "--tas-saves") == 0)
			saves = argv[++i];
	}
	if (script == NULL)
		return;
	active = true;
	wall_start = MTY_GetTime();
	load(script, 0);
	if (saves != NULL)
		snprintf(saves_from, sizeof saves_from, "%s", saves);
	if (out != NULL) {
		snprintf(run_dir, sizeof run_dir, "%s", out);
	} else {
		const char *dot = strrchr(script, '.'), *slash = strrchr(script, '/');
		int n = dot != NULL && (slash == NULL || dot > slash) ? (int) (dot - script) : (int) strlen(script);

		snprintf(run_dir, sizeof run_dir, "%.*s.run", n, script);
	}
	if (!folder_empty(run_dir))
		setup_error(run_dir, 0, "the run folder must be new or empty");
	MTY_Mkdir(run_dir);
	if (saves_from[0] != '\0') {
		snprintf(path, sizeof path, "%s/Saves", run_dir);
		copy_folder(saves_from, path);
	}
	snprintf(path, sizeof path, "%s/trace.txt", run_dir);
	trace = fopen(path, "w");
	if (trace == NULL)
		setup_error(path, 0, "cannot write the trace");
}

bool tas_active(void)
{
	return active;
}

const char *tas_run_dir(void)
{
	return run_dir;
}

int tas_game(void)
{
	return script_game;
}

const char *tas_program(int *argc, char ***argv)
{
	*argc = program.argc - 2;
	*argv = program.argv + 2;
	return program.argc >= 2 ? program.argv[1] : NULL;
}

bool tas_setting(int i, const char **name, int16_t *value)
{
	if (i >= setting_count)
		return false;
	*name = setting_names[i];
	*value = setting_values[i];
	return true;
}

/* Ticks of 1/60 s since the run began; the game's own count restarts with each program. */
static uint32_t run_ticks(void)
{
	return (uint32_t) (backend_elapsed_us() * PLAT_TICKS_PER_SECOND / 1000000);
}

/* ---- The game's marks ---- */

void plat_tas_mark(int16_t mark)
{
	if (mark == PLAT_TAS_STEP)
		steps++;
	else
		wait_mark = mark;
	if (mark == PLAT_TAS_ANSWER_WAIT || mark == PLAT_TAS_CLICK_WAIT)
		waits_begun++;
}

/* ---- Input ---- */

static void add_input(uint32_t delay, const MTY_Event *event, bool move, int16_t x, int16_t y)
{
	input *in;

	if (input_count == MAX_INPUTS)
		return;
	in = &inputs[input_count++];
	in->tick = run_ticks() + delay;
	if (event != NULL)
		in->event = *event;
	in->move = move;
	in->x = x;
	in->y = y;
}

static void add_key(uint32_t delay, MTY_Key key, MTY_Mod mod)
{
	MTY_Event e = {.type = MTY_EVENT_KEY};

	e.key.key = key;
	e.key.mod = mod;
	e.key.pressed = true;
	add_input(delay, &e, false, 0, 0);
	e.key.pressed = false;
	add_input(delay + 2, &e, false, 0, 0);
}

static void add_button(uint32_t delay, MTY_Button button, bool pressed)
{
	MTY_Event e = {.type = MTY_EVENT_BUTTON};

	e.button.button = button;
	e.button.pressed = pressed;
	add_input(delay, &e, false, 0, 0);
}

/* Screen pixel x in the game's doubled mouse range. The odd half: the game ignores the buttons
 * while the keys steer the pointer, until the mouse leaves the place it last put the pointer,
 * which is always even. */
static int16_t mouse_x(int16_t x)
{
	return (int16_t) (2 * x + 1);
}

/* A press held long enough for loops that poll the buttons to see it; a double click's two
 * fit inside the game's 12-tick window. */
static void add_click(int16_t x, int16_t y, MTY_Button button, int count)
{
	uint32_t hold = count == 1 ? 6 : 2;

	add_input(0, NULL, true, mouse_x(x), y);
	for (int i = 0; i < count; i++) {
		add_button(1 + 2 * hold * (uint32_t) i, button, true);
		add_button(1 + 2 * hold * (uint32_t) i + hold, button, false);
	}
}

static void deliver_inputs(void)
{
	uint32_t now = run_ticks();

	while (input_next < input_count && (int32_t) (now - inputs[input_next].tick) >= 0) {
		input *in = &inputs[input_next++];

		if (in->move)
			events_push_mouse(in->x, in->y);
		else
			events_push(&in->event, backend_view_size());
	}
	if (input_next == input_count)
		input_count = input_next = 0;
}

static MTY_Key named_key(const char *name)
{
	static const struct {
		const char *name;
		MTY_Key key;
	} names[] = {
		{"esc", MTY_KEY_ESCAPE}, {"enter", MTY_KEY_ENTER}, {"space", MTY_KEY_SPACE},
		{"tab", MTY_KEY_TAB}, {"backspace", MTY_KEY_BACKSPACE}, {"up", MTY_KEY_UP},
		{"down", MTY_KEY_DOWN}, {"left", MTY_KEY_LEFT}, {"right", MTY_KEY_RIGHT},
		{"f1", MTY_KEY_F1}, {"f2", MTY_KEY_F2}, {"f3", MTY_KEY_F3}, {"f4", MTY_KEY_F4},
		{"f5", MTY_KEY_F5}, {"f6", MTY_KEY_F6}, {"f7", MTY_KEY_F7}, {"f8", MTY_KEY_F8},
		{"f9", MTY_KEY_F9}, {"f10", MTY_KEY_F10}, {"f11", MTY_KEY_F11}, {"f12", MTY_KEY_F12},
	};

	for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
		if (strcmp(name, names[i].name) == 0)
			return names[i].key;
	}
	return name[0] != '\0' && name[1] == '\0' ? keys_for_char((char) tolower((unsigned char) name[0]))
		: MTY_KEY_NONE;
}

/* ---- Output ---- */

static void out_path(char *path, size_t size, const char *name)
{
	snprintf(path, size, "%s/%s", run_dir, name);
}

static FILE *dump_file;
static bool dump_failed;
static uint64_t digest;

static void write_to_dump(const void *data, uint32_t size)
{
	if (dump_file != NULL && fwrite(data, 1, size, dump_file) != size)
		dump_failed = true;
	/* FNV-1a */
	for (uint32_t i = 0; i < size; i++)
		digest = (digest ^ ((const uint8_t *) data)[i]) * UINT64_C(0x100000001b3);
}

/* Writes the named state to the file (or only digests it, with no file); NULL when done, else
 * what went wrong. */
static const char *dump(const char *what, const char *name, char **argv, int argc)
{
	int32_t args[MAX_ARGS];
	char path[1024];
	bool known;

	for (int i = 0; i < argc; i++)
		args[i] = (int32_t) strtol(argv[i], NULL, 0);
	digest = UINT64_C(0xcbf29ce484222325);
	dump_file = NULL;
	dump_failed = false;
	if (name != NULL) {
		out_path(path, sizeof path, name);
		dump_file = fopen(path, "wb");
		if (dump_file == NULL)
			return "cannot write the file";
	}
	known = plat_tas_dump(what, args, (int16_t) argc, write_to_dump) != 0;
	if (dump_file != NULL && fclose(dump_file) != 0)
		dump_failed = true;
	dump_file = NULL;
	return !known ? "the game cannot dump that here" : dump_failed ? "cannot write the file" : NULL;
}

static bool shot(const char *name, uint64_t *shot_digest)
{
	char path[1024];
	size_t size;
	void *bytes;

	out_path(path, sizeof path, name);
	if (!video_write_shot(path))
		return false;
	bytes = MTY_ReadFile(path, &size);
	digest = UINT64_C(0xcbf29ce484222325);
	write_to_dump(bytes, (uint32_t) size);
	MTY_Free(bytes);
	*shot_digest = digest;
	return true;
}

static void finish(int code)
{
	double seconds = MTY_TimeDiff(wall_start, MTY_GetTime()) / 1000.0;

	finished = true;
	fprintf(trace, "end %lld\n", (long long) frame_now);
	fclose(trace);
	fprintf(stderr, "tas: %s after %lld frames in %.1f s\n", code == 0 ? "done" : "failed",
		(long long) frame_now, seconds);
	backend_request_exit(code);
}

static bool ready(void);

static void fail(const char *format, ...)
{
	command *c = command_count == 0 ? NULL : &commands[pc < command_count ? pc : command_count - 1];
	char reason[1024];
	uint64_t ignored;
	va_list list;

	if (finished)
		return;
	va_start(list, format);
	vsnprintf(reason, sizeof reason, format, list);
	va_end(list);
	if (command_count == 0) {
		fprintf(trace, "%lld FAIL %s\n", (long long) frame_now, reason);
		fprintf(stderr, "tas: %s\n", reason);
	} else {
		fprintf(trace, "%lld FAIL %s:%d: %s: %s\n", (long long) frame_now, c->file, c->line, c->text, reason);
		fprintf(stderr, "tas: %s:%d: %s: %s\n", c->file, c->line, c->text, reason);
	}
	fprintf(trace, "%lld runner: wait mark %d, waits begun %lld, ready %d, conversation %d\n",
		(long long) frame_now, wait_mark, (long long) waits_begun, ready(),
		plat_tas_value("conversation", NULL, 0, &(int16_t) {0}));
	shot("fail.ppm", &ignored);
	dump("state", "fail.txt", NULL, 0);
	finish(2);
}

/* ---- Conditions ---- */

static bool ready(void)
{
	int16_t ok;

	return step_since_frame && wait_mark == PLAT_TAS_WAIT_DONE
		&& plat_tas_value("idle", NULL, 0, &ok) != 0 && ok;
}

/* Whether TEXT is on offer; with x and y, also where to click it. */
static bool offered(const char *text, int16_t *x, int16_t *y)
{
	char answer[64];

	for (int16_t i = 0; plat_tas_answer(i, answer, sizeof answer, x, y); i++) {
		if (strcasecmp(answer, text) == 0)
			return true;
	}
	return false;
}

static int32_t value(const char *name, char **argv, int argc, bool *ok)
{
	int32_t args[MAX_ARGS];
	int16_t found = 1;
	int32_t v = 0;

	for (int i = 0; i < argc; i++)
		args[i] = (int32_t) strtol(argv[i], NULL, 0);
	*ok = true;
	if (strcmp(name, "frame") == 0)
		return (int32_t) frame_now;
	if (strcmp(name, "ready") == 0)
		return ready();
	if (strcmp(name, "answering") == 0)
		return wait_mark == PLAT_TAS_ANSWER_WAIT;
	if (strcmp(name, "clicking") == 0)
		return wait_mark == PLAT_TAS_CLICK_WAIT;
	if (strcmp(name, "offered") == 0 && argc == 1)
		return offered(argv[0], NULL, NULL);
	if (strcmp(name, "near") == 0 && argc == 3) {
		int16_t got_x, got_y;
		int32_t x = plat_tas_value("x", NULL, 0, &got_x), y = plat_tas_value("y", NULL, 0, &got_y);

		return got_x && got_y && abs(x - args[0]) <= args[2] && abs(y - args[1]) <= args[2];
	}
	v = plat_tas_value(name, args, (int16_t) argc, &found);
	*ok = found != 0;
	return v;
}

/* COND: [!]NAME ARGS... [OP NUMBER] */
static bool condition(char **argv, int argc, bool *ok)
{
	static const char *ops[] = {"==", "!=", "<", "<=", ">", ">="};
	bool negate = argv[0][0] == '!';
	int op = -1, n = argc;
	int32_t v, against = 0;

	for (int i = 1; i < argc && op < 0; i++) {
		for (int k = 0; k < 6; k++) {
			if (strcmp(argv[i], ops[k]) == 0 && i == argc - 2) {
				op = k;
				n = i;
				against = (int32_t) strtol(argv[i + 1], NULL, 0);
			}
		}
	}
	v = value(argv[0] + negate, argv + 1, n - 1, ok);
	if (op < 0)
		return (v != 0) != negate;
	switch (op) {
	case 0: return v == against;
	case 1: return v != against;
	case 2: return v < against;
	case 3: return v <= against;
	case 4: return v > against;
	default: return v >= against;
	}
}

/* ---- Commands ---- */

/* The words of argv taken as a point; *used counts them. */
static bool point(char **argv, int argc, int16_t *x, int16_t *y, int *used)
{
	if (argc >= 2 && strcmp(argv[0], "npc") == 0) {
		*used = 2;
		return plat_tas_npc_point((int16_t) atoi(argv[1]), x, y) != 0;
	}
	if (argc >= 4 && strcmp(argv[0], "tile") == 0) {
		*used = 4;
		return plat_tas_tile_point((int16_t) atoi(argv[1]), (int16_t) atoi(argv[2]),
			(int16_t) atoi(argv[3]), x, y) != 0;
	}
	if (argc >= 2) {
		*used = 2;
		*x = (int16_t) atoi(argv[0]);
		*y = (int16_t) atoi(argv[1]);
		return true;
	}
	*used = 0;
	return false;
}

/* The number after "within" in argv, or the default. */
static int64_t within(char **argv, int argc, int64_t otherwise)
{
	for (int i = 0; i + 1 < argc; i++) {
		if (strcmp(argv[i], "within") == 0)
			return atoll(argv[i + 1]);
	}
	return otherwise;
}

static int without_within(int argc, char **argv)
{
	return argc >= 2 && strcmp(argv[argc - 2], "within") == 0 ? argc - 2 : argc;
}

static void checkpoint(const char *name)
{
	char file[256];
	const char *problem;
	uint64_t screen = 0, state, arena;

	snprintf(file, sizeof file, "%s.ppm", name);
	if (!shot(file, &screen)) {
		fail("cannot write %s", file);
		return;
	}
	snprintf(file, sizeof file, "%s.txt", name);
	if ((problem = dump("state", file, NULL, 0)) != NULL) {
		fail("%s: %s", file, problem);
		return;
	}
	state = digest;
	dump("arena", NULL, NULL, 0);
	arena = digest;
	fprintf(trace, "%lld checkpoint %s screen %016llx state %016llx arena %016llx\n",
		(long long) frame_now, name, (unsigned long long) screen, (unsigned long long) state,
		(unsigned long long) arena);
}

/* Clicks the text on to its next page, once for each time the game waits. */
static bool click_text(void)
{
	if (wait_mark != PLAT_TAS_CLICK_WAIT || waits_begun == waits_at_click)
		return false;
	add_click(160, 100, MTY_BUTTON_LEFT, 1);
	waits_at_click = waits_begun;
	return true;
}

/* Runs the command at pc; true when it has finished. */
static bool run(command *c)
{
	const char *verb = c->argv[0];
	char **argv = c->argv + 1;
	int argc = c->argc - 1, used;
	int64_t elapsed = frame_now - start_frame;
	int16_t x, y;
	bool ok = true;

	if (strcmp(verb, "wait") == 0 && argc == 1) {
		if (argv[0][strlen(argv[0]) - 1] == 't')
			return (int32_t) (run_ticks() - start_tick) >= atoi(argv[0]);
		return elapsed >= atoll(argv[0]);
	}
	if (strcmp(verb, "until") == 0 && argc >= 1) {
		if (condition(argv, without_within(argc, argv), &ok) && ok)
			return true;
		if (!ok)
			fail("the game has no such value here");
		else if (elapsed >= within(argv, argc, DEFAULT_WITHIN))
			fail("still false after %lld frames", (long long) elapsed);
		return false;
	}
	if (strcmp(verb, "expect") == 0 && argc >= 1) {
		if (!condition(argv, argc, &ok) || !ok)
			fail(ok ? "false" : "the game has no such value here");
		return true;
	}
	if (strcmp(verb, "key") == 0 && argc == 1) {
		const char *name = argv[0];
		MTY_Mod mod = MTY_MOD_NONE;
		MTY_Key key;

		if (strncmp(name, "alt-", 4) == 0 && name[4] != '\0') {
			mod = MTY_MOD_LALT;
			name += 4;
		} else if (strncmp(name, "ctrl-", 5) == 0 && name[5] != '\0') {
			mod = MTY_MOD_LCTRL;
			name += 5;
		}
		key = named_key(name);
		if (key == MTY_KEY_NONE)
			fail("no such key");
		else
			add_key(0, key, isupper((unsigned char) name[0]) && name[1] == '\0' ? MTY_MOD_LSHIFT : mod);
		return true;
	}
	if (strcmp(verb, "type") == 0 && argc == 1) {
		for (uint32_t i = 0; argv[0][i] != '\0'; i++) {
			char ch = argv[0][i];
			MTY_Key key = keys_for_char((char) tolower((unsigned char) ch));

			if (key == MTY_KEY_NONE) {
				fail("cannot type '%c'", ch);
				return true;
			}
			add_key(4 * i, key, isupper((unsigned char) ch) ? MTY_MOD_LSHIFT : MTY_MOD_NONE);
		}
		return true;
	}
	if (strcmp(verb, "move") == 0 || strcmp(verb, "click") == 0 || strcmp(verb, "dclick") == 0
		|| strcmp(verb, "rclick") == 0 || strcmp(verb, "rdclick") == 0) {
		if (!point(argv, argc, &x, &y, &used) || used != argc) {
			fail(used == argc ? "not in view" : "expected a point");
			return true;
		}
		if (verb[0] == 'm')
			add_input(0, NULL, true, mouse_x(x), y);
		else
			add_click(x, y, verb[0] == 'r' ? MTY_BUTTON_RIGHT : MTY_BUTTON_LEFT,
				strstr(verb, "dclick") != NULL ? 2 : 1);
		return true;
	}
	if ((strcmp(verb, "down") == 0 || strcmp(verb, "up") == 0) && argc == 0) {
		add_button(0, MTY_BUTTON_LEFT, verb[0] == 'd');
		return true;
	}
	if ((strcmp(verb, "rdown") == 0 || strcmp(verb, "rup") == 0) && argc == 0) {
		add_button(0, MTY_BUTTON_RIGHT, verb[1] == 'd');
		return true;
	}
	if (strcmp(verb, "walk") == 0 && (argc == 3 || argc == 5)) {
		int32_t r = (int32_t) within(argv, argc, 1);
		char *near[3] = {argv[0], argv[1], NULL};
		char radius[16];

		if (phase == 0) {
			char *tile[4] = {"tile", argv[0], argv[1], argv[2]};

			if (!point(tile, 4, &x, &y, &used)) {
				fail("the tile is not in view");
				return true;
			}
			add_click(x, y, MTY_BUTTON_RIGHT, 2);
			start_frame = frame_now;
			phase = 1;
			return false;
		}
		/* The walk has begun and ended. */
		if (elapsed < 3 || !ready())
			return elapsed >= DEFAULT_WITHIN ? (fail("the walk did not end"), true) : false;
		snprintf(radius, sizeof radius, "%d", (int) r);
		near[2] = radius;
		if (value("near", near, 3, &ok))
			return true;
		if (++tries >= WALK_TRIES) {
			fail("the Avatar stopped short");
			return true;
		}
		phase = 0;
		return false;
	}
	if (strcmp(verb, "talk") == 0 && argc == 1) {
		char *npc[2] = {"npc", argv[0]};

		if (phase == 0) {
			if (!point(npc, 2, &x, &y, &used)) {
				fail("the NPC is not in view");
				return true;
			}
			add_click(x, y, MTY_BUTTON_LEFT, 2);
			start_frame = frame_now;
			phase = 1;
			return false;
		}
		if (plat_tas_value("conversation", NULL, 0, &(int16_t) {0}) != 0)
			return true;
		if (elapsed >= 100)
			fail("no conversation began");
		return false;
	}
	if (strcmp(verb, "answer") == 0 && argc == 1) {
		char list[512] = "", answer[64];

		if (phase == 1) {
			/* The pick has been made; done once the game has taken it. */
			return wait_mark != PLAT_TAS_ANSWER_WAIT || waits_begun != waits_at_click;
		}
		if (wait_mark == PLAT_TAS_ANSWER_WAIT) {
			if (offered(argv[0], &x, &y)) {
				add_click(x, y, MTY_BUTTON_LEFT, 1);
				waits_at_click = waits_begun;
				phase = 1;
				return false;
			}
			for (int16_t i = 0; plat_tas_answer(i, answer, sizeof answer, NULL, NULL); i++)
				snprintf(list + strlen(list), sizeof list - strlen(list), "%s\"%s\"", i ? " " : "", answer);
			fail("not on offer; the answers are %s", list);
			return true;
		}
		if (!click_text() && plat_tas_value("conversation", NULL, 0, &(int16_t) {0}) == 0 && ready())
			fail("the conversation is over");
		if (elapsed >= DEFAULT_WITHIN)
			fail("never on offer");
		return false;
	}
	if (strcmp(verb, "skip") == 0 && argc == 0) {
		if (wait_mark == PLAT_TAS_ANSWER_WAIT
			|| (plat_tas_value("conversation", NULL, 0, &(int16_t) {0}) == 0 && wait_mark == PLAT_TAS_WAIT_DONE))
			return true;
		click_text();
		if (elapsed >= DEFAULT_WITHIN)
			fail("the text did not end");
		return false;
	}
	if (strcmp(verb, "shot") == 0 && argc == 1) {
		uint64_t d;

		if (!shot(argv[0], &d))
			fail("cannot write it");
		return true;
	}
	if (strcmp(verb, "dump") == 0 && argc >= 2) {
		const char *problem = dump(argv[0], argv[1], argv + 2, argc - 2);

		if (problem != NULL) {
			fail("%s", problem);
			return true;
		}
		fprintf(trace, "%lld dump %s %016llx\n", (long long) frame_now, argv[1], (unsigned long long) digest);
		return true;
	}
	if (strcmp(verb, "checkpoint") == 0 && argc == 1) {
		checkpoint(argv[0]);
		return true;
	}
	if (strcmp(verb, "log") == 0)
		return true;
	if (strcmp(verb, "quit") == 0 && argc == 0) {
		finish(0);
		return true;
	}
	fail("unknown command");
	return true;
}

/* Runs commands until one has to wait for later frames. */
static void evaluate(void)
{
	step_since_frame = steps != steps_seen;
	steps_seen = steps;
	if (frame_now >= frame_limit) {
		fail("the frame limit has passed");
		return;
	}
	while (!finished && input_count == 0) {
		command *c;

		if (pc >= command_count) {
			fail("the script ended without quit");
			return;
		}
		c = &commands[pc];
		if (!started) {
			started = true;
			start_frame = frame_now;
			start_tick = run_ticks();
			phase = tries = 0;
			waits_at_click = -1;
			fprintf(trace, "%lld %u %s:%d %s\n", (long long) frame_now, run_ticks(), c->file, c->line, c->text);
			fflush(trace);
		}
		if (!run(c))
			return;
		if (!finished) {
			pc++;
			started = false;
		}
	}
}

/* The process's exit code: a run that ends before its script does has failed. */
int tas_exit_code(int code)
{
	if (!active || finished)
		return code;
	fprintf(trace, "%lld FAIL the game ended with code %d before the script did\n", (long long) frame_now, code);
	fprintf(stderr, "tas: the game ended with code %d before the script did\n", code);
	finish(2);
	return 2;
}

/* Each pump delivers what input is due; each new frame runs the script. */
void tas_pump(int64_t frames)
{
	if (!active || finished)
		return;
	deliver_inputs();
	frame_now = frames;
	if (frames != frame_done && input_count == 0) {
		frame_done = frames;
		evaluate();
	}
}
