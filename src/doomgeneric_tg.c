/*
 * Doom on the DJI Goggles 3.
 *
 * The screen and the buttons come from tg_ui. Head aim comes from the hub IMU.
 * Doom itself is doomgeneric, drawing 320x200; this file scales that into the
 * 1920x1080 canvas and turns the stick into Doom keys.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <linux/input.h>

#include "doomgeneric.h"
#include "dg_look.h"

/* Doom key codes (doomkeys.h). Not that header: it redefines KEY_* from linux/input.h. */
#define DOOM_UP 0xad
#define DOOM_DOWN 0xaf
#define DOOM_LEFT 0xac
#define DOOM_RIGHT 0xae
#define DOOM_STRAFE_L 0xa0
#define DOOM_STRAFE_R 0xa1
#define DOOM_USE 0xa2
#define DOOM_FIRE 0xa3
#include "tg_hub.h"
#include "tg_ui.h"
#include "tgc.h"
#include "ui_internal.h"

#define SCALE 5
#define VIEW_W (DOOMGENERIC_RESX * SCALE)
#define VIEW_H (DOOMGENERIC_RESY * SCALE)
#define VIEW_X ((TG_UI_W - VIEW_W) / 2)
#define VIEW_Y ((TG_UI_H - VIEW_H) / 2)

int dg_look_head = 1;
float dg_yaw_delta;
float dg_pitch_deg;
int dg_recenter;
unsigned dg_yaw_base;
int dg_yaw_base_valid;

static tg_ui *g_ui;
static int g_quit;
static int g_pause;
static int g_skill = 3;
static int g_episode = 1;
static int g_sens = 5;
static int g_hub = -1;
static int g_have_ref;
static float g_yaw_ref;
static float g_last_yaw;
static float g_last_pitch;
static int g_have_sample;
static int g_back_down;
static int g_back_in_menu;     /* the Back that opened the pause menu is still down */
static int g_use_down;
static int64_t g_back_at;
#define MENU_HOLD_MS 600

static unsigned char g_q_key[64];
static unsigned char g_q_down[64];
static int g_qh, g_qt;

static unsigned char g_held_key[8];
static int g_held[8];

static const char *SKILL[] = { "Too young to die", "Not too rough", "Hurt me plenty", "Ultra-Violence", "Nightmare" };

static void enqueue(int down, unsigned char key) {
    int next = (g_qt + 1) % 64;
    if (next == g_qh) return;
    g_q_key[g_qt] = key;
    g_q_down[g_qt] = (unsigned char)(down ? 1 : 0);
    g_qt = next;
}

static void release_held(void) {
    for (int i = 0; i < 8; i++) {
        if (!g_held[i]) continue;
        enqueue(0, g_held_key[i]);
        g_held[i] = 0;
    }
}

static float wrap_deg(float d) {
    while (d > 180.f) d -= 360.f;
    while (d < -180.f) d += 360.f;
    return d;
}

static float sens_scale(void) {
    float s = g_sens / 5.f;
    if (s < 0.2f) s = 0.2f;
    return s;
}

static void apply_sample(float yaw, float pitch) {
    g_last_yaw = yaw;
    g_last_pitch = pitch;
    g_have_sample = 1;
    if (!g_have_ref) {
        g_yaw_ref = yaw;
        g_have_ref = 1;
        dg_recenter = 1;
    }
    float s = sens_scale();
    dg_yaw_delta = wrap_deg(yaw - g_yaw_ref) * s;
    dg_pitch_deg = pitch * s;
}

static void hub_close(void) {
    if (g_hub >= 0) tg_hub_close(g_hub);
    g_hub = -1;
}

static int hub_open(void) {
    int st;
    tg_hub_welcome w;
    if (g_hub >= 0) return 0;
    g_hub = tg_hub_open("maxde_doom", &w, &st);
    if (g_hub < 0) {
        tgc_log('W', "doom", "hub: %s", tg_hub_strerror(st));
        return -1;
    }
    st = tg_hub_subscribe(g_hub, TG_HUB_TOPIC_IMU);
    if (st != TG_HUB_OK) {
        tgc_log('W', "doom", "imu: %s", tg_hub_strerror(st));
        hub_close();
        return -1;
    }
    tgc_log('I', "doom", "imu on");
    return 0;
}

static void hub_poll(void) {
    if (g_hub < 0) return;
    for (;;) {
        tg_hub_msg m;
        int r = tg_hub_recv(g_hub, &m, 0);
        if (r == 0) return;
        if (r < 0) {
            tgc_log('W', "doom", "imu dropped");
            hub_close();
            return;
        }
        if (m.hdr.type == TG_HUB_SAMPLE && m.hdr.topic == TG_HUB_TOPIC_IMU) {
            float yaw, pitch, roll;
            tg_hub_imu_ypr(&m.u.imu, &yaw, &pitch, &roll);
            apply_sample(yaw, pitch);
        }
    }
}

static void recenter(void) {
    hub_poll();
    if (g_have_sample) g_yaw_ref = g_last_yaw;
    g_have_ref = g_have_sample;
    dg_yaw_delta = 0;
    dg_pitch_deg = g_have_sample ? g_last_pitch * sens_scale() : 0;
    dg_recenter = 1;
}

static void set_look(int head) {
    if (head == dg_look_head && (head == 0 || g_hub >= 0)) {
        dg_look_head = head;
        return;
    }
    dg_look_head = head;
    if (head) {
        if (hub_open() == 0) recenter();
        else { dg_yaw_delta = 0; dg_pitch_deg = 0; }
    } else {
        hub_close();
        dg_yaw_delta = 0;
        dg_pitch_deg = 0;
    }
}

static void save_cfg(void) {
    char sens[8];
    const char *keys[] = { "look", "sensitivity" };
    const char *vals[2];
    snprintf(sens, sizeof sens, "%d", g_sens);
    vals[0] = dg_look_head ? "Head" : "Stick";
    vals[1] = sens;
    tgc_cfg_set("maxde_doom", 2, keys, vals, NULL, NULL, 0);
}

static void load_cfg(void) {
    char v[32];
    if (tgc_cfg_get("maxde_doom", "look", v, sizeof v) >= 0)
        dg_look_head = strcmp(v, "Stick") != 0;
    if (tgc_cfg_get("maxde_doom", "sensitivity", v, sizeof v) >= 0) {
        int n = atoi(v);
        if (n >= 1 && n <= 10) g_sens = n;
    }
}

static int bundled_iwad(char *out, size_t n) {
    char exe[512];
    ssize_t r = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (r <= 0 || (size_t)r >= sizeof exe) return 0;
    exe[r] = 0;
    char *slash = strrchr(exe, '/');
    if (!slash) return 0;
    *slash = 0;
    slash = strrchr(exe, '/');
    if (!slash) return 0;
    *slash = 0;
    snprintf(out, n, "%s/assets/doom1.wad", exe);
    return access(out, R_OK) == 0;
}

static int find_iwad(char *out, size_t n) {
    const char *dir = getenv("TG_DATA_DIR");
    const char *names[] = {
        "iwad.wad", "doom1.wad", "DOOM1.WAD", "freedoom1.wad", "freedoom2.wad",
        "doom.wad", "DOOM.WAD", "doom2.wad", "DOOM2.WAD", NULL
    };
    if (!dir || !*dir) dir = "/data/vendor/tinkerglass/data/maxde_doom";
    for (int i = 0; names[i]; i++) {
        snprintf(out, n, "%s/%s", dir, names[i]);
        if (access(out, R_OK) == 0) return 1;
    }
    if (bundled_iwad(out, n)) return 1;
    snprintf(out, n, "%s/iwad.wad", dir);
    return 0;
}

static int lump_named(const unsigned char *n, const char *want) {
    size_t len = strlen(want);
    if (len > 8 || strncasecmp((const char *)n, want, len) != 0) return 0;
    for (size_t i = len; i < 8; i++) if (n[i] != 0 && n[i] != ' ') return 0;
    return 1;
}

/* The app stores every upload as iwad.wad. Doom II, TNT and Plutonia all
 * contain MAP01, so the filename cannot separate them. TNT has REDTNT2,
 * Plutonia has CAMO1. */
static const char *wad_pack(const char *path) {
    FILE *f = fopen(path, "rb");
    unsigned char hdr[12];
    int32_t nlumps, offs;
    int tnt = 0, plut = 0;
    if (!f) return NULL;
    if (fread(hdr, 1, 12, f) != 12 || memcmp(hdr, "IWAD", 4) != 0) {
        fclose(f);
        return NULL;
    }
    memcpy(&nlumps, hdr + 4, 4);
    memcpy(&offs, hdr + 8, 4);
    if (nlumps < 1 || nlumps > 20000 || fseek(f, offs, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    for (int32_t i = 0; i < nlumps; i++) {
        unsigned char ent[16];
        if (fread(ent, 1, 16, f) != 16) break;
        if (lump_named(ent + 8, "REDTNT2")) tnt = 1;
        else if (lump_named(ent + 8, "CAMO1")) plut = 1;
    }
    fclose(f);
    if (tnt) return "tnt";
    if (plut) return "plutonia";
    return NULL;
}

/* tg dev snap writes a request file; the UI toolkit answers it from tg_ui_key,
 * which this loop does not use, so answer it here. */
static void answer_snap(void) {
    char req[TGC_PATH_MAX], buf[16] = "";
    if (!g_ui) return;
    tgc_join(req, sizeof req, TG_PATH_RUN, TG_FILE_SCREENCAP_REQ);
    if (access(req, F_OK) != 0) return;
    long n = tgc_read(req, buf, sizeof buf);
    unlink(req);
    int s = n > 0 ? atoi(buf) : 1;
    if (s != 2 && s != 4) s = 1;
    int w = TG_UI_W / s, h = TG_UI_H / s;
    uint32_t *o = malloc((size_t)w * h * 4);
    if (!o) return;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            unsigned sum[4] = { 0, 0, 0, 0 };
            for (int dy = 0; dy < s; dy++) {
                for (int dx = 0; dx < s; dx++) {
                    uint32_t p = g_ui->px[(size_t)(y * s + dy) * TG_UI_W + x * s + dx];
                    for (int c = 0; c < 4; c++) sum[c] += (p >> (8 * c)) & 255;
                }
            }
            uint32_t v = 0;
            for (int c = 0; c < 4; c++) v |= (sum[c] / (unsigned)(s * s)) << (8 * c);
            o[(size_t)y * w + x] = v;
        }
    }
    char outp[TGC_PATH_MAX];
    tgc_join(outp, sizeof outp, TG_PATH_RUN, TG_FILE_SCREENCAP);
    tgc_write_atomic(outp, o, (size_t)w * h * 4, 0644);
    free(o);
}

static const struct { const char *dev; int code; int key; } KEYMAP[] = {
    { TG_KEY_UP_DEV, TG_KEY_UP_CODE, TG_UI_UP },
    { TG_KEY_DOWN_DEV, TG_KEY_DOWN_CODE, TG_UI_DOWN },
    { TG_KEY_LEFT_DEV, TG_KEY_LEFT_CODE, TG_UI_LEFT },
    { TG_KEY_RIGHT_DEV, TG_KEY_RIGHT_CODE, TG_UI_RIGHT },
    { TG_KEY_OK_DEV, TG_KEY_OK_CODE, TG_UI_OK },
    { TG_KEY_BACK_DEV, TG_KEY_BACK_CODE, TG_UI_BACK },
};

#ifdef input_event_sec
#define EV_MS(e) ((int64_t)(e)->input_event_sec * 1000 + (e)->input_event_usec / 1000)
#else
#define EV_MS(e) ((int64_t)(e)->time.tv_sec * 1000 + (e)->time.tv_usec / 1000)
#endif

/* ---- the stick --------------------------------------------------------------
 * What the stick sends (recorded on fw 01.00.1600, sampled every 60 ms): it is
 * in one direction at a time, never two. Moving from one direction straight to
 * another sends only the press of the new one. The release comes when the stick
 * returns to the middle, and only for the direction it was in last. So a
 * direction left sideways stays down in the kernel, and the kernel then drops
 * that key's next press as a repeat of a key that is already down: the stick
 * can go back there, or be pushed there again, without any event.
 *
 * Two things follow. Reading: a press means the stick is there now, a release
 * means it is in the middle and nothing is held. Repairing: the key the stick
 * left gets the release it never got, written into the input device, so its
 * next press arrives. That write comes back to us as an event, which is not
 * the stick returning to the middle; g_echo counts those.
 *
 * Forward plus strafe: the stick cannot say both, so the direction it came
 * from stays held as long as the new one is at a right angle to it, until the
 * stick goes back there or to the middle. */
#define STICK_HEAL_MS 50      /* under one sample: the stick cannot have moved on yet */
#define STICK_LINGER_MS 150   /* a diagonal that flips between its two directions stays one */
static int g_inj_fd = -1;
static int g_k_down[8];       /* the kernel's key state as the events imply it, by TG_UI_* */
static int g_echo[8];
static int g_cur, g_combo, g_linger;
static int64_t g_linger_until;
static const int STICK[4] = { TG_UI_UP, TG_UI_DOWN, TG_UI_LEFT, TG_UI_RIGHT };

static int stick_dir(int key) {
    return key == TG_UI_UP || key == TG_UI_DOWN || key == TG_UI_LEFT || key == TG_UI_RIGHT;
}

static int stick_opposite(int a, int b) {
    return (a == TG_UI_UP && b == TG_UI_DOWN) || (a == TG_UI_DOWN && b == TG_UI_UP) ||
           (a == TG_UI_LEFT && b == TG_UI_RIGHT) || (a == TG_UI_RIGHT && b == TG_UI_LEFT);
}

static int stick_code(int key) {
    for (size_t k = 0; k < sizeof KEYMAP / sizeof KEYMAP[0]; k++)
        if (KEYMAP[k].key == key) return KEYMAP[k].code;
    return -1;
}

/* How long ago the kernel stamped this event. The clock is the wall clock
 * unless someone changed it; whichever fits is taken. */
static long ev_age_ms(const struct input_event *ev) {
    static const clockid_t clocks[2] = { CLOCK_REALTIME, CLOCK_MONOTONIC };
    int64_t t = EV_MS(ev);
    long best = -1;
    for (int i = 0; i < 2; i++) {
        struct timespec ts;
        if (clock_gettime(clocks[i], &ts) != 0) continue;
        int64_t d = (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000 - t;
        if (d < 0 && d > -20) d = 0;
        if (d >= 0 && (best < 0 || d < best)) best = (long)d;
    }
    return best < 0 ? 1000000 : best;
}

static void stick_inject_release(int key) {
    struct input_event ev[2];
    int code = stick_code(key);
    if (g_inj_fd < 0 || code < 0) return;
    memset(ev, 0, sizeof ev);
    ev[0].type = EV_KEY;
    ev[0].code = (unsigned short)code;
    ev[1].type = EV_SYN;
    ev[1].code = SYN_REPORT;
    if (write(g_inj_fd, ev, sizeof ev) != (ssize_t)sizeof ev) {
        tgc_log('W', "doom", "stick: release of key %d not written (%s); a direction can miss a press", code, strerror(errno));
        close(g_inj_fd);
        g_inj_fd = -1;
        return;
    }
    g_k_down[key] = 0;
    g_echo[key]++;
}

/* Release every direction the kernel still holds except `keep`. */
static void stick_heal(int keep) {
    for (int i = 0; i < 4; i++)
        if (STICK[i] != keep && g_k_down[STICK[i]]) stick_inject_release(STICK[i]);
}

/* Keys left down before we started are unknown: release all four once. */
static void stick_open(void) {
    char p[64];
    snprintf(p, sizeof p, "%s/%s", TG_PATH_INPUT_DIR, TG_KEY_UP_DEV);
    g_inj_fd = open(p, O_WRONLY | O_CLOEXEC | O_NONBLOCK);
    if (g_inj_fd < 0) {
        tgc_log('W', "doom", "stick: %s not writable (%s); a direction can miss a press", p, strerror(errno));
        return;
    }
    for (int i = 0; i < 4; i++) stick_inject_release(STICK[i]);
}

/* One stick key event. 1 = it was our own release coming back: not for the caller. */
static int stick_event(int key, const struct input_event *ev) {
    if (ev->value == 0) {
        g_k_down[key] = 0;
        if (g_echo[key] > 0) {
            g_echo[key]--;
            return 1;
        }
        g_cur = g_combo = g_linger = 0;
        stick_heal(0);
        return 0;
    }
    if (ev->value != 1) return 0;
    g_echo[key] = 0;       /* a release of ours would have come before this press */
    g_k_down[key] = 1;
    if (key != g_cur) {
        if (key == g_combo) {              /* back where it came from: the other one ends */
            g_linger = g_cur;
            g_linger_until = tgc_mono_ms() + STICK_LINGER_MS;
            g_combo = 0;
        } else if (g_cur && !stick_opposite(g_cur, key)) {
            g_combo = g_cur;
        }
        g_cur = key;
        if (g_linger == key) g_linger = 0;
    }
    if (ev_age_ms(ev) < STICK_HEAL_MS) stick_heal(key);
    return 0;
}

/* One decoded button event. Stick, OK and Back pass the evdev value through:
 * 1 press, 0 release, 2 repeat. In the game a short Back opens doors and a held
 * Back opens the pause menu; that split is not done here. */
static int raw_event(int timeout_ms, int *tgkey, int *value) {
    static const char *devs[2] = { TG_KEY_BACK_DEV, TG_KEY_UP_DEV };
    int64_t end = tgc_mono_ms() + timeout_ms;
    if (!g_ui || g_ui->key_fd[0] < 0) return 0;
    for (;;) {
        int wait = 0;
        if (timeout_ms > 0) {
            int64_t left = end - tgc_mono_ms();
            if (left <= 0) return 0;
            wait = (int)left;
        }
        struct pollfd pf[2] = {
            { g_ui->key_fd[0], POLLIN, 0 },
            { g_ui->key_fd[1], POLLIN, 0 },
        };
        int r = poll(pf, 2, wait);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) {
            /* a release of ours is in the queue before the write returns: none left to wait for */
            if (r == 0) memset(g_echo, 0, sizeof g_echo);
            if (timeout_ms <= 0 || tgc_mono_ms() >= end) return 0;
            continue;
        }
        for (int i = 0; i < 2; i++) {
            if (!(pf[i].revents & POLLIN)) continue;
            struct input_event ev;
            if (read(g_ui->key_fd[i], &ev, sizeof ev) != (ssize_t)sizeof ev) continue;
            if (ev.type != EV_KEY) continue;
            for (size_t k = 0; k < sizeof KEYMAP / sizeof KEYMAP[0]; k++) {
                if (strcmp(KEYMAP[k].dev, devs[i]) || KEYMAP[k].code != ev.code) continue;
                if (stick_dir(KEYMAP[k].key) && stick_event(KEYMAP[k].key, &ev)) break;
                *tgkey = KEYMAP[k].key;
                *value = ev.value;
                return 1;
            }
        }
    }
}

static int doom_for(int key) {
    switch (key) {
    case TG_UI_UP: return DOOM_UP;
    case TG_UI_DOWN: return DOOM_DOWN;
    case TG_UI_LEFT: return dg_look_head ? DOOM_STRAFE_L : DOOM_LEFT;
    case TG_UI_RIGHT: return dg_look_head ? DOOM_STRAFE_R : DOOM_RIGHT;
    case TG_UI_OK: return DOOM_FIRE;
    default: return 0;
    }
}

static void set_held(int slot, unsigned char doom, int down) {
    if (slot < 0 || slot >= 8) return;
    if (down) {
        if (g_held[slot] && g_held_key[slot] == doom) return;
        if (g_held[slot]) enqueue(0, g_held_key[slot]);
        g_held[slot] = 1;
        g_held_key[slot] = doom;
        enqueue(1, doom);
    } else if (g_held[slot]) {
        g_held[slot] = 0;
        enqueue(0, g_held_key[slot]);
    }
}

/* Doom samples use once per tic. A press and release in the same read never
 * sets BT_USE, so the release waits until the next read. */
static void use_tap(void) {
    if (g_use_down) return;
    enqueue(1, DOOM_USE);
    g_use_down = 1;
}

/* Doom's movement keys follow where the stick is (see "the stick" above). */
static void stick_apply(void) {
    if (g_linger && tgc_mono_ms() >= g_linger_until) g_linger = 0;
    for (int i = 0; i < 4; i++) {
        int d = STICK[i];
        if (d == g_cur || d == g_combo || d == g_linger) set_held(d, (unsigned char)doom_for(d), 1);
        else set_held(d, 0, 0);
    }
}

static void poll_game_keys(void) {
    int key, value;
    if (g_use_down) {
        enqueue(0, DOOM_USE);
        g_use_down = 0;
    }
    while (raw_event(0, &key, &value)) {
        if (key == TG_UI_BACK) {           /* a tap uses, a hold pauses */
            if (value == 1) {
                g_back_down = 1;
                g_back_at = tgc_mono_ms();
            } else if (value == 0 && g_back_down) {
                g_back_down = 0;
                use_tap();
            }
            continue;
        }
        if (stick_dir(key)) continue;      /* raw_event keeps the stick's state */
        int doom = doom_for(key);          /* OK fires while it is down */
        if (!doom) continue;
        set_held(key, doom, value == 1 || value == 2);
    }
    stick_apply();
    if (g_back_down && tgc_mono_ms() - g_back_at >= MENU_HOLD_MS) {
        g_back_down = 0;
        g_back_in_menu = 1;
        g_pause = 1;
        release_held();
    }
}

static void draw_menu(const char *title, const char *subtitle, const tg_ui_item *items, int n, int sel) {
    tg_ui_list(g_ui, title, subtitle, items, n, sel,
               "Up/Down selects  ·  Left/Right changes  ·  OK confirms");
    tg_ui_present(g_ui);
    answer_snap();
}

/* 1 = start or resume, 0 = leave the app. `pause_menu` is the in-game one. */
static int run_menu(int pause_menu, int have_iwad) {
    static char sens_txt[8], ep_txt[4], skill_txt[24], look_txt[8];
    int sel = 0;
    const int n = pause_menu ? 5 : 6;
    if (!pause_menu && tgc_mono_ms() - g_ui->opened_ms < 400) {
        draw_menu("Doom", "One moment", NULL, 0, 0);
        while (tgc_mono_ms() - g_ui->opened_ms < 400) usleep(20000);
        int k, v;
        while (raw_event(0, &k, &v)) {}
    }
    for (;;) {
        snprintf(sens_txt, sizeof sens_txt, "%d", g_sens);
        snprintf(ep_txt, sizeof ep_txt, "%d", g_episode);
        snprintf(skill_txt, sizeof skill_txt, "%s", SKILL[g_skill - 1]);
        snprintf(look_txt, sizeof look_txt, "%s", dg_look_head ? "Head" : "Stick");
        tg_ui_item items[6];
        memset(items, 0, sizeof items);
        if (pause_menu) {
            items[0] = (tg_ui_item){ "Continue", NULL, NULL, TG_ITEM_LINK };
            items[1] = (tg_ui_item){ "Recenter", "Zero the view here", NULL, TG_ITEM_LINK };
            items[2] = (tg_ui_item){ "Controls", NULL, look_txt, TG_ITEM_CHOICE };
            items[3] = (tg_ui_item){ "Sensitivity", NULL, sens_txt, TG_ITEM_SLIDER, g_sens, 1, 10 };
            items[4] = (tg_ui_item){ "Quit", NULL, NULL, TG_ITEM_LINK };
        } else {
            items[0] = (tg_ui_item){ "Play", have_iwad ? NULL : "No IWAD", NULL, TG_ITEM_LINK };
            items[1] = (tg_ui_item){ "Episode", NULL, ep_txt, TG_ITEM_CHOICE };
            items[2] = (tg_ui_item){ "Skill", NULL, skill_txt, TG_ITEM_CHOICE };
            items[3] = (tg_ui_item){ "Controls", NULL, look_txt, TG_ITEM_CHOICE };
            items[4] = (tg_ui_item){ "Sensitivity", NULL, sens_txt, TG_ITEM_SLIDER, g_sens, 1, 10 };
            items[5] = (tg_ui_item){ "Quit", NULL, NULL, TG_ITEM_LINK };
        }
        const char *sub = pause_menu ? "Paused"
            : "OK: fire. Back tap: doors. Back hold: menu.";
        draw_menu("Doom", sub, items, n, sel);

        int key, value;
        if (!raw_event(80, &key, &value)) continue;
        if (key == TG_UI_BACK) {
            if (value == 1) g_back_in_menu = 0;
            else if (value == 0 && g_back_in_menu) g_back_in_menu = 0;   /* letting go of the hold that opened this */
            else if (value == 0) return pause_menu ? 1 : 0;
            continue;
        }
        if (key == TG_UI_EXIT) return 0;
        if (value != 1 && value != 2) continue;
        if (value == 2 && (key == TG_UI_OK || key == TG_UI_BACK)) continue;
        if (key == TG_UI_UP) { sel = (sel + n - 1) % n; continue; }
        if (key == TG_UI_DOWN) { sel = (sel + 1) % n; continue; }

        int dir = key == TG_UI_RIGHT ? 1 : key == TG_UI_LEFT ? -1 : 0;
        int ok = key == TG_UI_OK && value == 1;
        if (pause_menu) {
            if (sel == 0 && ok) return 1;
            if (sel == 1 && ok) { recenter(); continue; }
            if (sel == 2 && dir) { set_look(!dg_look_head); save_cfg(); }
            if (sel == 3 && dir) {
                g_sens += dir;
                if (g_sens < 1) g_sens = 1;
                if (g_sens > 10) g_sens = 10;
                if (dg_look_head && g_have_sample) apply_sample(g_last_yaw, g_last_pitch);
                save_cfg();
            }
            if (sel == 4 && ok) return 0;
        } else {
            if (sel == 0 && ok) {
                if (!have_iwad) {
                    tg_ui_message(g_ui, "No IWAD", "The shareware WAD is missing. Or upload an IWAD in the app.");
                    tg_ui_present(g_ui);
                    answer_snap();
                    for (;;) {
                        int k, v;
                        if (raw_event(200, &k, &v)) break;
                    }
                    continue;
                }
                return 1;
            }
            if (sel == 1 && dir) {
                g_episode += dir;
                if (g_episode < 1) g_episode = 4;
                if (g_episode > 4) g_episode = 1;
                save_cfg();
            }
            if (sel == 2 && dir) {
                g_skill += dir;
                if (g_skill < 1) g_skill = 5;
                if (g_skill > 5) g_skill = 1;
                save_cfg();
            }
            if (sel == 3 && dir) { set_look(!dg_look_head); save_cfg(); }
            if (sel == 4 && dir) {
                g_sens += dir;
                if (g_sens < 1) g_sens = 1;
                if (g_sens > 10) g_sens = 10;
                save_cfg();
            }
            if (sel == 5 && ok) return 0;
        }
    }
}

static void blit_frame(void) {
    uint32_t *px = tg_ui_pixels(g_ui);
    memset(px, 0, (size_t)TG_UI_W * TG_UI_H * 4);
    if (!DG_ScreenBuffer) return;
    for (int y = 0; y < DOOMGENERIC_RESY; y++) {
        uint32_t *row = px + (size_t)(VIEW_Y + y * SCALE) * TG_UI_W + VIEW_X;
        const pixel_t *src = DG_ScreenBuffer + (size_t)y * DOOMGENERIC_RESX;
        for (int x = 0; x < DOOMGENERIC_RESX; x++) {
            uint32_t p = src[x] | 0xFF000000u;
            uint32_t *d = row + x * SCALE;
            for (int k = 0; k < SCALE; k++) d[k] = p;
        }
        for (int k = 1; k < SCALE; k++)
            memcpy(row + (size_t)k * TG_UI_W, row, (size_t)VIEW_W * 4);
    }
}

void DG_Init(void) {}

void DG_DrawFrame(void) {
    if (!g_ui) return;
    blit_frame();
    tg_ui_present(g_ui);
    answer_snap();
}

void DG_SleepMs(uint32_t ms) { usleep(ms * 1000); }

uint32_t DG_GetTicksMs(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)(t.tv_sec * 1000u + t.tv_nsec / 1000000u);
}

int DG_GetKey(int *pressed, unsigned char *key) {
    static int batch;
    if (!batch) {
        batch = 1;
        if (dg_look_head) hub_poll();
        poll_game_keys();
    }
    if (g_qh == g_qt) {
        batch = 0;
        return 0;
    }
    *pressed = g_q_down[g_qh];
    *key = g_q_key[g_qh];
    g_qh = (g_qh + 1) % 64;
    return 1;
}

void DG_SetWindowTitle(const char *title) { (void)title; }

int main(void) {
    char iwad[512];
    int have;
    g_ui = tg_ui_open("doom");
    if (!g_ui) {
        tgc_log('E', "doom", "no screen");
        return 1;
    }
    load_cfg();
    stick_open();
    have = find_iwad(iwad, sizeof iwad);
    tgc_log('I', "doom", "iwad %s (%s)", iwad, have ? "ok" : "missing");
    if (dg_look_head) hub_open();
    if (!run_menu(0, have)) {
        hub_close();
        tg_ui_close(g_ui);
        return 0;
    }
    save_cfg();
    if (dg_look_head && g_hub < 0) hub_open();
    {
        const char *data = getenv("TG_DATA_DIR");
        if (!data || !*data) data = "/data/vendor/tinkerglass/data/maxde_doom";
        tgc_mkdirs(data, 0771);
        if (chdir(data) != 0) tgc_log('W', "doom", "chdir %s: %s", data, strerror(errno));
    }
    /* myargv keeps this array for the whole run, so it stays for the process. */
    {
        static char skill[8], episode[8];
        static char *argv[12];
        const char *pack = wad_pack(iwad);
        int argc = 9;
        snprintf(skill, sizeof skill, "%d", g_skill);
        snprintf(episode, sizeof episode, "%d", g_episode);
        argv[0] = "maxde_doom";
        argv[1] = "-iwad";
        argv[2] = iwad;
        argv[3] = "-skill";
        argv[4] = skill;
        argv[5] = "-warp";
        argv[6] = episode;
        argv[7] = "1";
        argv[8] = "-nosound";
        if (pack) {
            argv[9] = "-pack";
            argv[10] = (char *)pack;
            argv[11] = NULL;
            argc = 11;
        } else {
            argv[9] = NULL;
        }
        tgc_log('I', "doom", "start skill %s episode %s look %s pack %s", skill, episode,
                dg_look_head ? "head" : "stick", pack ? pack : "auto");
        doomgeneric_Create(argc, argv);
    }
    while (!g_quit) {
        if (g_pause) {
            g_pause = 0;
            if (!run_menu(1, 1)) g_quit = 1;
        }
        if (!g_quit) doomgeneric_Tick();
    }
    hub_close();
    tg_ui_close(g_ui);
    return 0;
}
