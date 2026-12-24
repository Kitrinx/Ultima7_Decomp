/* Shared state between the parts of the libmatoya backend.
 *
 *   app thread (process main)   game thread (ProgramMain)   audio thread
 *   window, events, drawing     plat_* calls, game timers   sound tick, Munt, speech
 *        |  events_push ------------> plat_pump                   ^
 *        |  video_draw <------------ plat_video_present           |
 *                                    plat_midi_send / plat_pcm ---+
 *
 * A launcher thread runs SerpentMain (or the one program named) and starts each program on
 * a new game thread, after the *_reset calls below clear what the last one left.
 */
#ifndef BACKEND_H
#define BACKEND_H

#include <stdbool.h>
#include <stdint.h>

#include <matoya.h>

#include "plat.h"

/* main.c */
int64_t backend_elapsed_us(void);
/* Asks the app thread to close the window and end the process with this code. */
void backend_request_exit(int code);

/* events.c */
void events_init(void);
void events_reset(void);
void events_push(const MTY_Event *event, MTY_Size view);
/* Moves the pointer to x, y in the game's mouse range (twice the frame's width by 200). */
void events_push_mouse(int16_t x, int16_t y);
bool events_take_warp(MTY_Size view, uint32_t *x, uint32_t *y);
/* The getch word for a key press (scan code high, ASCII low), or 0 when BIOS gave none. */
uint16_t keys_bios_word(MTY_Key key, MTY_Mod mod);
/* The unshifted key that types c, or MTY_KEY_NONE. */
MTY_Key keys_for_char(char c);

/* The window's client size, as the app thread last saw it. */
MTY_Size backend_view_size(void);

/* tas.c: scripted headless runs, from --tas. */
/* Reads the script and makes the run folder; does nothing without --tas. */
void tas_configure(int argc, char **argv);
bool tas_active(void);
/* The run folder, which takes the place of the user data folder. */
const char *tas_run_dir(void);
/* The game the script names: 0 Black Gate, 1 Serpent Isle, -1 none. */
int tas_game(void);
/* The program the script names to run alone, and its arguments; NULL for none. */
const char *tas_program(int *argc, char ***argv);
/* The script's settings, in order; false past the last. */
bool tas_setting(int i, const char **name, int16_t *value);
/* The exit code to end with: 2 when the game ended before the script did. */
int tas_exit_code(int code);
/* Delivers due input and, on a new frame, runs the script. Game thread. */
void tas_pump(int64_t frames);

/* testinput.c */
bool test_input_active(void);
/* Queues the U7_TEST_INPUT steps that are due, as if the user had made them. Game thread. */
void test_input_poll(void);
/* Called as each frame is presented. Game thread. */
void test_input_frame(void);
/* True when the script runs the game on its fixed clock, which test_clock_us reads. */
bool test_clock_fixed(void);
int64_t test_clock_us(void);
/* Sleeps, and moves the fixed clock on by the same time. Game thread. */
void backend_sleep(uint32_t milliseconds);

/* video.c */
void video_init(void);
void video_reset(void);
/* The game's frame inside a window of this size, in window pixels. */
void video_view_rect(MTY_Size view, int32_t *x, int32_t *y, int32_t *w, int32_t *h);
/* The mouse's x range: twice the frame's width, as the DOS driver doubled it. */
int16_t video_mouse_width(void);
void video_draw(MTY_App *app, MTY_Window window);
/* The game's screen memory: the buffer it last presented, or NULL before its first frame. */
uint8_t *video_screen(void);
/* Its width, 320 to 432 bytes a row. */
int16_t video_screen_width(void);
/* Shows the last presented frame again when the palette changed or time has passed. */
void video_refresh(bool force);
/* Shows 80x25 text cells (character, attribute << 8) and the cursor in place of the game's
 * screen until video_show_game. */
void video_show_text(const uint16_t *cells, int16_t cursor_x, int16_t cursor_y);
void video_show_game(void);
/* The text screen as VGA showed it, 720x400, at this count of 70 Hz frames (for blinking). */
void video_render_text(uint8_t (*rgba)[4], const uint16_t *cells, int16_t cursor_x,
	int16_t cursor_y, int64_t frame);
/* Saves the frame on show as a PPM. */
bool video_write_shot(const char *path);

/* files.c */
/* Each game's folder (0 Black Gate, 1 Serpent Isle) and the folder holding both games' saves. */
void files_set_game_root(int16_t game, const char *dir);
const char *files_game_root(int16_t game);
void files_set_saves(const char *dir);
/* The played game's folder. */
const char *files_root(void);
/* Whether the game's folder holds its files; if not, says what is wrong in message. */
bool files_check_data(int16_t game, char *message, size_t size);
void files_reset(void);
bool files_make_dir(const char *dir);

/* settings.c */
/* Finds the user data folder and reads settings.json from it. */
/* Saves and settings go in local when it is given, else in the user's data folder. */
void settings_load(const char *local);
const char *settings_data_dir(void);
/* Sets a value for this run only, as a command-line switch does. */
void settings_override(const char *name, int16_t value);

/* console.c */
/* A new program's text cursor starts at the top left, as after a mode set. */
void console_reset(void);

/* nullpage.c */
/* Lets the game read and write through null pointers as DOS did; see nullpage.c. */
void nullpage_install(void);
void nullpage_reset(void);

/* audio.c */
#define U7_AUDIO_RATE 48000
void audio_start(void);
/* Takes ownership of interleaved, little-endian signed stereo samples at the output rate. */
void audio_play_pcm16(uint8_t *samples, uint32_t frames);
/* The volume in tenths of full, 0 to 10. */
void audio_set_volume(int16_t tenths);
/* Applies the sound-device setting before a program starts. */
void audio_choose_music(void);
/* Stops the sound tick, flushes MIDI, OPL and speech, and resets both synths. */
void audio_reset(void);
/* For a scripted run: one game tick of sound, on the game thread. */
void audio_game_tick(void);
/* Releases the sound lock if this thread holds it. */
void audio_drop_lock(void);

#ifndef _WIN32
/* Prints an access the way null-access reports read: where, the address, and the callers. */
void print_access(const char *what, uintptr_t pc, uintptr_t address, const uintptr_t *callers, int count);
#endif

#ifdef U7_ARENA_CHECK
/* arenacheck.c: logs a crash with its callers and exits without a crash report. */
void arena_check_crash(int sig, uintptr_t pc, uintptr_t address, const uintptr_t *callers, int count);
void arena_check_trace(const char *what);
#endif

#ifdef U7_RESET_CHECK
/* resetcheck.c: records the game's globals at start-up and after the first reset, and reports
 * what differs after each reset. */
void reset_check_startup(void);
void reset_check(void);
#endif

#endif
