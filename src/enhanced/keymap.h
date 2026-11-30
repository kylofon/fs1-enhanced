/* Key bindings (the launcher's Game settings > Key bindings, keymap.c). A key is an XT make code as main.c sends it
 * to the emulated keyboard (the arrows and Home ... Delete are the keypad's codes, as in the game). */
#ifndef KEYMAP_H
#define KEYMAP_H

#include <stdbool.h>
#include <stdint.h>

/* One "name=code" entry of --keys (code 0 = no key). False if the name or the code is unknown. */
bool keymap_bind(const char *entry);

/* main.c: host key xt went down. remap = the game is flying (not in the start-up menus or the editor) and
 * the key is not part of a system combination. Returns the scancode to send, 0 for nothing. Without
 * bindings (or under --classic) it returns xt and keeps no state. */
uint8_t keymap_down(uint8_t xt, bool remap);
/* main.c: host key xt went up. Returns the scancode to release (as it went down), 0 for nothing. */
uint8_t keymap_up(uint8_t xt);

#endif
