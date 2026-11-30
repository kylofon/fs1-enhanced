/* Key bindings: the launcher's Game settings > Key bindings, handed over with --keys "name=code,...". Not in the
 * original, which has fixed keys.
 *
 * The keys are changed where main.c turns host keys into the emulated keyboard's scancodes: while the game
 * flies, a key bound to an action is sent as the action's own key, so the original code sees its original
 * keys; a key that is the default of an action now bound elsewhere is dropped; every other key goes
 * through as it is. The start-up menus and the editor (typed values) always get the keys as they are, and
 * so do scripted keys (--keys FRAME:KEY, --type, --start), which never pass through here. */
#include <SDL3/SDL.h>

#include "enhanced.h"
#include "keymap.h"

/* The launcher's list (launcher/keys.cpp): the same names and defaults. */
typedef struct {
    const char *name;
    uint8_t def;   /* its key in the game */
    uint8_t key;   /* the key it has now (0 = none) */
} Action;

static Action actions[] = {
    { "elevator_down", 0x48, 0x48 },  /* KP8 / Up */
    { "elevator_up", 0x50, 0x50 },    /* KP2 / Down */
    { "aileron_left", 0x4B, 0x4B },   /* KP4 / Left */
    { "aileron_right", 0x4D, 0x4D },  /* KP6 / Right */
    { "rudder_left", 0x52, 0x52 },    /* KP0 / Insert */
    { "rudder_right", 0x4E, 0x4E },   /* KP+ */
    { "centre", 0x4C, 0x4C },         /* KP5 */
    { "trim_down", 0x47, 0x47 },      /* KP7 / Home */
    { "trim_up", 0x4F, 0x4F },        /* KP1 / End */
    { "brakes", 0x34, 0x34 },         /* . */
    { "gear", 0x22, 0x22 },           /* G */
    { "slew_bank", 0x49, 0x49 },      /* KP9 / Page Up */
    { "slew_turn", 0x51, 0x51 },      /* KP3 / Page Down */
    { "throttle_full", 0x3C, 0x3C },  /* F2 */
    { "throttle_up", 0x3E, 0x3E },    /* F4 */
    { "throttle_up_small", 0x40, 0x40 }, /* F6 */
    { "throttle_down", 0x42, 0x42 },  /* F8 */
    { "throttle_cut", 0x44, 0x44 },   /* F10 */
    { "flaps_up", 0x3B, 0x3B },       /* F1 */
    { "flaps_10", 0x3D, 0x3D },       /* F3 */
    { "flaps_20", 0x3F, 0x3F },       /* F5 */
    { "flaps_30", 0x41, 0x41 },       /* F7 */
    { "flaps_40", 0x43, 0x43 },       /* F9 */
    { "carb_heat", 0x23, 0x23 },      /* H */
    { "lights", 0x26, 0x26 },         /* L */
    { "heading_gyro", 0x20, 0x20 },   /* D */
    { "altimeter", 0x1E, 0x1E },      /* A */
    { "com", 0x2E, 0x2E },            /* C */
    { "nav", 0x31, 0x31 },            /* N */
    { "obi", 0x2F, 0x2F },            /* V */
    { "transponder", 0x14, 0x14 },    /* T */
    { "decrease", 0x0C, 0x0C },       /* - */
    { "increase", 0x0D, 0x0D },       /* = */
    { "guns", 0x39, 0x39 },           /* Space */
    { "bomb", 0x2D, 0x2D },           /* X */
    { "war_status", 0x11, 0x11 },     /* W */
    { "pause", 0x19, 0x19 },          /* P */
    { "restart", 0x37, 0x37 },        /* KP* */
};
#define NACTIONS ((int)SDL_arraysize(actions))

static bool bound;          /* an action is off its default key */
/* per key while it is down: the scancode sent for it (0 = nothing); NONE = up, or down before tracking */
#define NONE 0xFF
static uint8_t sent[0x80];
static bool sent_ready;

bool keymap_bind(const char *entry)
{
    const char *eq = SDL_strchr(entry, '=');
    if (!eq)
        return false;
    char *end;
    unsigned long code = SDL_strtoul(eq + 1, &end, 0);
    if (eq[1] == 0 || *end || code > 0x58)
        return false;
    for (int i = 0; i < NACTIONS; i++) {
        if (SDL_strlen(actions[i].name) == (size_t)(eq - entry) &&
            SDL_strncmp(actions[i].name, entry, (size_t)(eq - entry)) == 0) {
            actions[i].key = (uint8_t)code;
            bound = false;
            for (int j = 0; j < NACTIONS; j++)
                bound |= actions[j].key != actions[j].def;
            SDL_Log("Key binding: %s on scancode %02Xh (default %02Xh)", actions[i].name, actions[i].key,
                    actions[i].def);
            return true;
        }
    }
    return false;
}

static bool active(void)
{
    if (!bound || enh.classic)
        return false;
    if (!sent_ready) {
        SDL_memset(sent, NONE, sizeof sent);
        sent_ready = true;
    }
    return true;
}

uint8_t keymap_down(uint8_t xt, bool remap)
{
    if (!active() || xt >= 0x80)
        return xt;
    if (sent[xt] != NONE) /* typematic repeat: as it went down */
        return sent[xt];
    uint8_t out = xt;
    if (remap) {
        int i = 0;
        while (i < NACTIONS && actions[i].key != xt)
            i++;
        if (i < NACTIONS) {
            out = actions[i].def;
        } else {
            for (i = 0; i < NACTIONS; i++)
                if (actions[i].def == xt && actions[i].key != xt)
                    out = 0; /* its action moved to another key */
        }
    }
    sent[xt] = out;
    return out;
}

uint8_t keymap_up(uint8_t xt)
{
    if (!active() || xt >= 0x80)
        return xt;
    uint8_t was = sent[xt];
    sent[xt] = NONE;
    return was == NONE ? xt : was;
}
