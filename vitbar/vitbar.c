#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <locale.h>
#include <linux/input-event-codes.h>
#include <fcntl.h>
#include <math.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <pixman.h>
#include <wayland-client.h>
#include <wayland-cursor.h>
#include <fcft/fcft.h>

#include "wlr-layer-shell-unstable-v1-protocol.h"
#include "xdg-output-unstable-v1-protocol.h"

#define VERSION "1.0.0"
#define SPARK_LEN 8
#define MAX_CAVA_BARS 32
#define MAX_JOBS 8

#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

/* ------------------------------------------------------------------ */
/* Color helpers                                                      */
/* ------------------------------------------------------------------ */

typedef struct {
    float r, g, b, a;
} Color;

static Color rgb(int hex)
{
    return (Color){
        ((hex >> 16) & 0xff) / 255.f,
        ((hex >> 8) & 0xff) / 255.f,
        (hex & 0xff) / 255.f,
        1.f,
    };
}

static Color rgba(int hex, float a)
{
    Color c = rgb(hex);
    c.a = a;
    return c;
}

static Color with_alpha(Color c, float a)
{
    c.a = a;
    return c;
}

static pixman_color_t pcol(Color c)
{
    float a = CLAMP(c.a, 0.f, 1.f);
    pixman_color_t p = {
        .alpha = (uint16_t)(a * 65535.f),
        .red = (uint16_t)(CLAMP(c.r, 0.f, 1.f) * a * 65535.f),
        .green = (uint16_t)(CLAMP(c.g, 0.f, 1.f) * a * 65535.f),
        .blue = (uint16_t)(CLAMP(c.b, 0.f, 1.f) * a * 65535.f),
    };
    return p;
}

/* ------------------------------------------------------------------ */
/* Configuration                                                      */
/* ------------------------------------------------------------------ */

typedef enum {
    MOD_LAUNCHER = 0,
    MOD_CLOCK,
    MOD_CAVA,
    MOD_MUSIC,
    MOD_CPU,
    MOD_RAM,
    MOD_UPDATES,
    MOD_NET,
    MOD_VOLUME,
    MOD_BACKLIGHT,
    MOD_BATTERY,
    MOD_WORKSPACES,
    MOD_GITHUB,
    MOD_COUNT,
} ModuleId;

typedef enum {
    ACT_CLICK = 0,
    ACT_RIGHT,
    ACT_SCROLL_UP,
    ACT_SCROLL_DOWN,
    ACT_COUNT,
} Action;

typedef struct {
    int width;
    int margin_top, margin_right, margin_bottom, margin_left;
    int padding_top, padding_bottom;
    int capsule_margin_x, capsule_gap;
    int radius, capsule_radius, continuous_radius;
    bool reserve_space;

    char font[128];
    int font_small, font_med, font_big;

    char output[64];

    int group_mods[3][MOD_COUNT];
    int group_n[3];

    char cmd[MOD_COUNT][ACT_COUNT][384];
    char cava_cmd[512];
    int cava_bars;
    char music_cmd[512];
    char volume_cmd[512];
    char updates_cmd[512];
    char workspaces_cmd[512];
    char github_cmd[512];
    int interval_metrics;
    int interval_music;
    int interval_volume;
    int interval_updates;
    int interval_workspaces;
    int interval_github;

    unsigned int color_bg, color_surface, color_text, color_subtext, color_bright;
    unsigned int color_primary, color_secondary, color_ok, color_focus, color_crit;
    float color_bg_alpha;
} Config;

static void set_str(char *dst, size_t sz, const char *val)
{
    if (sz == 0)
        return;
    snprintf(dst, sz, "%.*s", (int)(sz - 1), val ? val : "");
}

static void trim(char *s)
{
    char *p = s;
    while (*p && isspace((unsigned char)*p))
        p++;
    if (p != s)
        memmove(s, p, strlen(p) + 1);
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1]))
        s[--n] = '\0';
}

static bool parse_hex_color(const char *val, unsigned int *out)
{
    if (*val == '#')
        val++;
    if (strlen(val) != 6)
        return false;
    unsigned int v = 0;
    for (int i = 0; i < 6; i++) {
        int d;
        if (val[i] >= '0' && val[i] <= '9') d = val[i] - '0';
        else if (val[i] >= 'a' && val[i] <= 'f') d = val[i] - 'a' + 10;
        else if (val[i] >= 'A' && val[i] <= 'F') d = val[i] - 'A' + 10;
        else return false;
        v = (v << 4) | (unsigned int)d;
    }
    *out = v;
    return true;
}

static const char *module_key(ModuleId id)
{
    switch (id) {
    case MOD_LAUNCHER: return "launcher";
    case MOD_CLOCK: return "clock";
    case MOD_CAVA: return "cava";
    case MOD_MUSIC: return "music";
    case MOD_CPU: return "cpu";
    case MOD_RAM: return "ram";
    case MOD_UPDATES: return "updates";
    case MOD_NET: return "net";
    case MOD_VOLUME: return "volume";
    case MOD_BACKLIGHT: return "backlight";
    case MOD_BATTERY: return "battery";
    case MOD_WORKSPACES: return "workspaces";
    case MOD_GITHUB: return "github";
    default: return "";
    }
}

static int module_from_key(const char *key)
{
    for (int i = 0; i < MOD_COUNT; i++)
        if (strcmp(key, module_key((ModuleId)i)) == 0)
            return i;
    return -1;
}

static bool module_is_continuous(ModuleId id)
{
    (void)id;
    return false;
}

static void config_defaults(Config *c)
{
    memset(c, 0, sizeof(*c));
    c->width = 170;
    c->margin_top = 12;
    c->margin_right = 10;
    c->margin_bottom = 12;
    c->margin_left = 12;
    c->padding_top = 12;
    c->padding_bottom = 12;
    c->capsule_margin_x = 10;
    c->capsule_gap = 8;
    c->radius = 14;
    c->capsule_radius = 12;
    c->continuous_radius = 12;
    c->reserve_space = true;

    set_str(c->font, sizeof(c->font), "JetBrainsMono Nerd Font");
    c->font_small = 9;
    c->font_med = 10;
    c->font_big = 32;

    c->cava_bars = 14;
    c->interval_metrics = 1;
    c->interval_music = 2;
    c->interval_volume = 2;
    c->interval_updates = 3600;
    c->interval_workspaces = 1;
    c->interval_github = 1800;

    c->color_bg = 0x0d0e14;
    c->color_bg_alpha = 0.85f;
    c->color_surface = 0x313244;
    c->color_text = 0xcdd6f4;
    c->color_subtext = 0xbac2de;
    c->color_bright = 0xe8ebf7;
    c->color_primary = 0xcba6f7;
    c->color_secondary = 0x89dceb;
    c->color_ok = 0xa6e3a1;
    c->color_focus = 0xf5c2e7;
    c->color_crit = 0xf38ba8;

    set_str(c->cmd[MOD_LAUNCHER][ACT_CLICK], sizeof(c->cmd[0][0]), "rofi -show drun");
    set_str(c->cmd[MOD_LAUNCHER][ACT_RIGHT], sizeof(c->cmd[0][0]),
            "~/.config/mango/scripts/wallpaper_selector.sh");
    set_str(c->cmd[MOD_MUSIC][ACT_CLICK], sizeof(c->cmd[0][0]), "playerctl play-pause");
    set_str(c->cmd[MOD_MUSIC][ACT_RIGHT], sizeof(c->cmd[0][0]), "playerctl next");
    set_str(c->cmd[MOD_MUSIC][ACT_SCROLL_UP], sizeof(c->cmd[0][0]), "playerctl previous");
    set_str(c->cmd[MOD_MUSIC][ACT_SCROLL_DOWN], sizeof(c->cmd[0][0]), "playerctl next");
    set_str(c->cmd[MOD_CPU][ACT_CLICK], sizeof(c->cmd[0][0]), "footclient -e btop");
    set_str(c->cmd[MOD_RAM][ACT_CLICK], sizeof(c->cmd[0][0]), "footclient -e btop");
    set_str(c->cmd[MOD_UPDATES][ACT_CLICK], sizeof(c->cmd[0][0]),
            "footclient -e sh -c 'sudo xbps-install -Su; echo; printf \"Presiona Enter para salir...\"; read'");
    set_str(c->cmd[MOD_VOLUME][ACT_CLICK], sizeof(c->cmd[0][0]), "pavucontrol");
    set_str(c->cmd[MOD_VOLUME][ACT_SCROLL_UP], sizeof(c->cmd[0][0]),
            "sh -c 'pactl set-sink-volume @DEFAULT_SINK@ +5% 2>/dev/null || wpctl set-volume -l 1.5 @DEFAULT_AUDIO_SINK@ 5%+ 2>/dev/null || amixer -q sset Master 5%+ 2>/dev/null'");
    set_str(c->cmd[MOD_VOLUME][ACT_SCROLL_DOWN], sizeof(c->cmd[0][0]),
            "sh -c 'pactl set-sink-volume @DEFAULT_SINK@ -5% 2>/dev/null || wpctl set-volume -l 1.5 @DEFAULT_AUDIO_SINK@ 5%- 2>/dev/null || amixer -q sset Master 5%- 2>/dev/null'");
    set_str(c->cmd[MOD_BACKLIGHT][ACT_SCROLL_UP], sizeof(c->cmd[0][0]),
            "brightnessctl set +5%");
    set_str(c->cmd[MOD_BACKLIGHT][ACT_SCROLL_DOWN], sizeof(c->cmd[0][0]),
            "brightnessctl set 5%-");

    set_str(c->cava_cmd, sizeof(c->cava_cmd), "cava -p ~/.config/vitbar/cava.conf");
    set_str(c->music_cmd, sizeof(c->music_cmd),
            "playerctl metadata --format '{{status}}|{{artist}}|{{title}}' 2>/dev/null");
    set_str(c->volume_cmd, sizeof(c->volume_cmd),
            "sh -c 'if pactl get-sink-volume @DEFAULT_SINK@ >/dev/null 2>&1; then pactl get-sink-volume @DEFAULT_SINK@ | head -n1; pactl get-sink-mute @DEFAULT_SINK@ | head -n1; elif command -v wpctl >/dev/null 2>&1 && wpctl get-volume @DEFAULT_AUDIO_SINK@ >/dev/null 2>&1; then wpctl get-volume @DEFAULT_AUDIO_SINK@; elif command -v amixer >/dev/null 2>&1; then amixer sget Master 2>/dev/null; fi'");
    set_str(c->updates_cmd, sizeof(c->updates_cmd),
            "~/.config/vitbar/scripts/updates.sh count");
    set_str(c->workspaces_cmd, sizeof(c->workspaces_cmd),
            "mmsg get all-tags 2>/dev/null");
    set_str(c->github_cmd, sizeof(c->github_cmd),
            "~/.config/vitbar/scripts/github_contrib.sh");

    /* default module groups (rediseño glassmorphism minimalista) */
    const char *top[] = { "launcher", "clock", "workspaces", "music", "cava" };
    const char *center[] = { "cpu", "ram", "updates", "net", "github" };
    const char *bottom[] = { "volume", "backlight", "battery" };
    for (size_t i = 0; i < sizeof(top) / sizeof(top[0]); i++)
        c->group_mods[0][c->group_n[0]++] = module_from_key(top[i]);
    for (size_t i = 0; i < sizeof(center) / sizeof(center[0]); i++)
        c->group_mods[1][c->group_n[1]++] = module_from_key(center[i]);
    for (size_t i = 0; i < sizeof(bottom) / sizeof(bottom[0]); i++)
        c->group_mods[2][c->group_n[2]++] = module_from_key(bottom[i]);
}

static void parse_module_list(Config *c, int group, const char *val)
{
    c->group_n[group] = 0;
    char buf[256];
    set_str(buf, sizeof(buf), val);
    char *save = NULL;
    for (char *tok = strtok_r(buf, " \t,", &save); tok; tok = strtok_r(NULL, " \t,", &save)) {
        int id = module_from_key(tok);
        if (id < 0)
            continue;
        bool dup = false;
        for (int g = 0; g < 3; g++)
            for (int i = 0; i < c->group_n[g]; i++)
                if (c->group_mods[g][i] == id)
                    dup = true;
        if (!dup && c->group_n[group] < MOD_COUNT)
            c->group_mods[group][c->group_n[group]++] = id;
    }
}

static int handle_config_line(Config *c, char *line)
{
    trim(line);
    if (line[0] == '\0' || line[0] == '#' || line[0] == ';')
        return 0;
    char *eq = strchr(line, '=');
    if (!eq)
        return 0;
    *eq = '\0';
    char *key = line;
    char *val = eq + 1;
    trim(key);
    trim(val);

    if (!strcmp(key, "width")) c->width = atoi(val);
    else if (!strcmp(key, "margin_top")) c->margin_top = atoi(val);
    else if (!strcmp(key, "margin_right")) c->margin_right = atoi(val);
    else if (!strcmp(key, "margin_bottom")) c->margin_bottom = atoi(val);
    else if (!strcmp(key, "margin_left")) c->margin_left = atoi(val);
    else if (!strcmp(key, "padding_top")) c->padding_top = atoi(val);
    else if (!strcmp(key, "padding_bottom")) c->padding_bottom = atoi(val);
    else if (!strcmp(key, "capsule_margin_x")) c->capsule_margin_x = atoi(val);
    else if (!strcmp(key, "capsule_gap")) c->capsule_gap = atoi(val);
    else if (!strcmp(key, "radius")) c->radius = atoi(val);
    else if (!strcmp(key, "capsule_radius")) c->capsule_radius = atoi(val);
    else if (!strcmp(key, "continuous_radius")) c->continuous_radius = atoi(val);
    else if (!strcmp(key, "reserve_space")) c->reserve_space = atoi(val) != 0;
    else if (!strcmp(key, "font")) set_str(c->font, sizeof(c->font), val);
    else if (!strcmp(key, "font_small")) c->font_small = atoi(val);
    else if (!strcmp(key, "font_med")) c->font_med = atoi(val);
    else if (!strcmp(key, "font_big")) c->font_big = atoi(val);
    else if (!strcmp(key, "output")) set_str(c->output, sizeof(c->output), val);
    else if (!strcmp(key, "modules_top")) parse_module_list(c, 0, val);
    else if (!strcmp(key, "modules_center")) parse_module_list(c, 1, val);
    else if (!strcmp(key, "modules_bottom")) parse_module_list(c, 2, val);
    else if (!strcmp(key, "cava_cmd")) set_str(c->cava_cmd, sizeof(c->cava_cmd), val);
    else if (!strcmp(key, "cava_bars")) c->cava_bars = CLAMP(atoi(val), 1, MAX_CAVA_BARS);
    else if (!strcmp(key, "music_cmd")) set_str(c->music_cmd, sizeof(c->music_cmd), val);
    else if (!strcmp(key, "volume_cmd")) set_str(c->volume_cmd, sizeof(c->volume_cmd), val);
    else if (!strcmp(key, "updates_cmd")) set_str(c->updates_cmd, sizeof(c->updates_cmd), val);
    else if (!strcmp(key, "workspaces_cmd")) set_str(c->workspaces_cmd, sizeof(c->workspaces_cmd), val);
    else if (!strcmp(key, "github_cmd")) set_str(c->github_cmd, sizeof(c->github_cmd), val);
    else if (!strcmp(key, "interval_metrics")) c->interval_metrics = CLAMP(atoi(val), 1, 60);
    else if (!strcmp(key, "interval_music")) c->interval_music = CLAMP(atoi(val), 1, 60);
    else if (!strcmp(key, "interval_volume")) c->interval_volume = CLAMP(atoi(val), 1, 60);
    else if (!strcmp(key, "interval_updates")) c->interval_updates = CLAMP(atoi(val), 30, 86400);
    else if (!strcmp(key, "interval_workspaces")) c->interval_workspaces = CLAMP(atoi(val), 1, 60);
    else if (!strcmp(key, "interval_github")) c->interval_github = CLAMP(atoi(val), 60, 86400);
    else if (!strcmp(key, "color_bg")) parse_hex_color(val, &c->color_bg);
    else if (!strcmp(key, "color_bg_alpha")) {
        char *end = NULL;
        float a = strtof(val, &end);
        if (end != val)
            c->color_bg_alpha = CLAMP(a, 0.f, 1.f);
    }
    else if (!strcmp(key, "color_surface")) parse_hex_color(val, &c->color_surface);
    else if (!strcmp(key, "color_text")) parse_hex_color(val, &c->color_text);
    else if (!strcmp(key, "color_subtext")) parse_hex_color(val, &c->color_subtext);
    else if (!strcmp(key, "color_bright")) parse_hex_color(val, &c->color_bright);
    else if (!strcmp(key, "color_primary")) parse_hex_color(val, &c->color_primary);
    else if (!strcmp(key, "color_secondary")) parse_hex_color(val, &c->color_secondary);
    else if (!strcmp(key, "color_ok")) parse_hex_color(val, &c->color_ok);
    else if (!strcmp(key, "color_focus")) parse_hex_color(val, &c->color_focus);
    else if (!strcmp(key, "color_crit")) parse_hex_color(val, &c->color_crit);
    else {
        /* <module>_click / <module>_right / <module>_scroll_up / <module>_scroll_down */
        char base[64];
        const char *act = NULL;
        Action a = ACT_CLICK;
        if (strstr(key, "_scroll_up")) { act = "_scroll_up"; a = ACT_SCROLL_UP; }
        else if (strstr(key, "_scroll_down")) { act = "_scroll_down"; a = ACT_SCROLL_DOWN; }
        else if (strstr(key, "_right")) { act = "_right"; a = ACT_RIGHT; }
        else if (strstr(key, "_click")) { act = "_click"; a = ACT_CLICK; }
        if (act) {
            size_t n = (size_t)(strstr(key, act) - key);
            if (n < sizeof(base)) {
                memcpy(base, key, n);
                base[n] = '\0';
                int id = module_from_key(base);
                if (id >= 0)
                    set_str(c->cmd[id][a], sizeof(c->cmd[0][0]), val);
            }
        }
    }
    return 0;
}

static void config_load(Config *c, const char *path)
{
    config_defaults(c);
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        size_t n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = '\0';
        handle_config_line(c, line);
    }
    fclose(f);
    if (c->width < 90) c->width = 90;
    if (c->width > 600) c->width = 600;
    if (c->radius < 0) c->radius = 0;
    if (c->capsule_gap < 0) c->capsule_gap = 0;
}

/* ------------------------------------------------------------------ */
/* Drawing primitives                                                 */
/* ------------------------------------------------------------------ */

static void fill_rect_op(pixman_image_t *img, int x, int y, int w, int h, Color c, pixman_op_t op)
{
    if (w <= 0 || h <= 0)
        return;
    pixman_color_t pc = pcol(c);
    pixman_box32_t box = { x, y, x + w, y + h };
    pixman_image_fill_boxes(op, img, &pc, 1, &box);
}

static float corner_inset_top(int row, int r)
{
    if (r <= 0 || row >= r)
        return 0.f;
    float dy = r - (row + 0.5f);
    if (dy >= r)
        return (float)r;
    float v = (float)r * r - dy * dy;
    return v > 0 ? (float)r - sqrtf(v) : (float)r;
}

static float corner_inset_bottom(int row, int h, int r)
{
    if (r <= 0 || row < h - r)
        return 0.f;
    float dy = (row + 0.5f) - (h - r);
    if (dy >= r)
        return (float)r;
    float v = (float)r * r - dy * dy;
    return v > 0 ? (float)r - sqrtf(v) : (float)r;
}

static void fill_round_rect(pixman_image_t *img, int x0, int y0, int w, int h,
                            int rtl, int rtr, int rbr, int rbl, Color c, pixman_op_t op)
{
    if (w <= 0 || h <= 0)
        return;
    int m = (w < h ? w : h) / 2;
    rtl = CLAMP(rtl, 0, m);
    rtr = CLAMP(rtr, 0, m);
    rbr = CLAMP(rbr, 0, m);
    rbl = CLAMP(rbl, 0, m);

    for (int j = 0; j < h; j++) {
        float li = corner_inset_top(j, rtl);
        float bi = corner_inset_bottom(j, h, rbl);
        if (bi > li)
            li = bi;
        float ri = corner_inset_top(j, rtr);
        float bri = corner_inset_bottom(j, h, rbr);
        if (bri > ri)
            ri = bri;
        float fl = x0 + li;
        float fr = x0 + w - ri;
        if (fr <= fl)
            continue;
        int l = (int)floorf(fl);
        int r = (int)ceilf(fr);
        int y = y0 + j;
        if (r - l <= 1) {
            float cov = fr - fl;
            if (cov > 1.f) cov = 1.f;
            Color cc = with_alpha(c, c.a * cov);
            fill_rect_op(img, l, y, 1, 1, cc, op);
            continue;
        }
        int full_l = l;
        int full_r = r;
        if (fl > l + 0.001f) {
            Color cc = with_alpha(c, c.a * (l + 1 - fl));
            fill_rect_op(img, l, y, 1, 1, cc, op);
            full_l = l + 1;
        }
        if (fr < r - 0.001f) {
            Color cc = with_alpha(c, c.a * (fr - (r - 1)));
            fill_rect_op(img, r - 1, y, 1, 1, cc, op);
            full_r = r - 1;
        }
        if (full_r > full_l)
            fill_rect_op(img, full_l, y, full_r - full_l, 1, c, op);
    }
}

static void fill_gradient_round_rect(pixman_image_t *target, int x, int y, int w, int h,
                                     int rtl, int rtr, int rbr, int rbl, Color c1, Color c2)
{
    if (w <= 0 || h <= 0)
        return;
    pixman_image_t *mask = pixman_image_create_bits(PIXMAN_a8, w, h, NULL, w);
    if (!mask)
        return;
    fill_rect_op(mask, 0, 0, w, h, (Color){ 0, 0, 0, 0 }, PIXMAN_OP_SRC);
    fill_round_rect(mask, 0, 0, w, h, rtl, rtr, rbr, rbl, (Color){ 1, 1, 1, 1 }, PIXMAN_OP_SRC);

    pixman_point_fixed_t p0 = { 0, 0 };
    pixman_point_fixed_t p1 = { pixman_int_to_fixed(w), pixman_int_to_fixed(h) };
    pixman_gradient_stop_t stops[2] = {
        { .x = 0, .color = pcol(c1) },
        { .x = pixman_int_to_fixed(1), .color = pcol(c2) },
    };
    pixman_image_t *grad = pixman_image_create_linear_gradient(&p0, &p1, stops, 2);
    if (grad) {
        pixman_image_set_repeat(grad, PIXMAN_REPEAT_PAD);
        pixman_image_composite32(PIXMAN_OP_OVER, grad, mask, target, 0, 0, 0, 0, x, y, w, h);
        pixman_image_unref(grad);
    }
    pixman_image_unref(mask);
}

static int utf8_next(const char **p, uint32_t *out)
{
    const unsigned char *s = (const unsigned char *)*p;
    uint32_t cp;
    int n;
    if (s[0] < 0x80) {
        cp = s[0];
        n = 1;
    } else if ((s[0] & 0xE0) == 0xC0 && s[1]) {
        cp = ((uint32_t)(s[0] & 0x1F) << 6) | (s[1] & 0x3F);
        n = 2;
    } else if ((s[0] & 0xF0) == 0xE0 && s[1] && s[2]) {
        cp = ((uint32_t)(s[0] & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        n = 3;
    } else if ((s[0] & 0xF8) == 0xF0 && s[1] && s[2] && s[3]) {
        cp = ((uint32_t)(s[0] & 0x07) << 18) | ((uint32_t)(s[1] & 0x3F) << 12) |
             ((uint32_t)(s[2] & 0x3F) << 6) | (s[3] & 0x3F);
        n = 4;
    } else {
        cp = '?';
        n = 1;
    }
    *p += n;
    *out = cp;
    return n;
}

static int text_width(struct fcft_font *font, const char *str)
{
    int pen = 0;
    uint32_t last = 0;
    const char *p = str;
    while (*p) {
        uint32_t cp;
        utf8_next(&p, &cp);
        const struct fcft_glyph *g = fcft_rasterize_char_utf32(font, cp, FCFT_SUBPIXEL_NONE);
        if (!g)
            continue;
        long kern = 0;
        if (last)
            fcft_kerning(font, last, cp, &kern, NULL);
        pen += (int)kern + g->advance.x;
        last = cp;
    }
    return pen;
}

/* Draws text; returns advance in pixels. x/baseline are in buffer pixels. */
static int draw_text(pixman_image_t *dst, struct fcft_font *font, int x, int baseline,
                     const char *str, Color col, int max_x, bool use_max)
{
    pixman_color_t pc = pcol(col);
    pixman_image_t *solid = pixman_image_create_solid_fill(&pc);
    int pen = x;
    uint32_t last = 0;
    const char *p = str;
    while (*p) {
        uint32_t cp;
        utf8_next(&p, &cp);
        const struct fcft_glyph *g = fcft_rasterize_char_utf32(font, cp, FCFT_SUBPIXEL_NONE);
        if (!g)
            continue;
        long kern = 0;
        if (last)
            fcft_kerning(font, last, cp, &kern, NULL);
        last = cp;
        pen += (int)kern;
        if (use_max && pen + g->advance.x > max_x)
            break;
        if (g->pix && g->width > 0 && g->height > 0) {
            if (g->is_color_glyph) {
                pixman_image_composite32(PIXMAN_OP_OVER, g->pix, NULL, dst, 0, 0, 0, 0,
                                         pen + g->x, baseline - g->y, g->width, g->height);
            } else if (solid) {
                pixman_image_composite32(PIXMAN_OP_OVER, solid, g->pix, dst, 0, 0, 0, 0,
                                         pen + g->x, baseline - g->y, g->width, g->height);
            }
        }
        pen += g->advance.x;
    }
    if (solid)
        pixman_image_unref(solid);
    return pen - x;
}

/* ------------------------------------------------------------------ */
/* Bar state                                                          */
/* ------------------------------------------------------------------ */

typedef struct {
    int x, y, w, h;
    int rtl, rtr, rbr, rbl;
    bool visible;
} Rect;

typedef struct Buffer {
    struct wl_buffer *wl;
    uint32_t *data;
    size_t size;
    int bw, bh;
    bool busy;
    bool retired;
    struct Buffer *next;
} Buffer;

typedef struct {
    struct wl_output *output;
    struct zxdg_output_v1 *xdg_output;
    uint32_t global_name;
    char name[64];
    int scale;
} Output;

typedef struct {
    bool has;
    int pct;
    int max;
    char path[512];
} BacklightState;

typedef struct {
    bool has;
    int pct;
    bool charging;
    bool plugged;
    char path[512];
} BatteryState;

typedef struct {
    uint64_t prev_total, prev_idle;
    double value;
    double hist[SPARK_LEN];
    int head;
} CpuState;

typedef struct {
    double value;
    double hist[SPARK_LEN];
    int head;
} RamState;

typedef struct {
    uint64_t prev_rx, prev_tx;
    double rx_bps, tx_bps;
    double hist_rx[SPARK_LEN];
    double hist_tx[SPARK_LEN];
    int head;
} NetState;

typedef enum {
    JOB_MUSIC = 0,
    JOB_VOLUME,
    JOB_UPDATES,
    JOB_WORKSPACES,
    JOB_GITHUB,
    JOB_COUNT,
} JobId;

typedef struct {
    pid_t pid;
    int fd;
    bool running;
    time_t start;
    int64_t next_run_ms;
    char buf[8192];
    size_t len;
    int interval;
} Job;

typedef struct {
    bool valid;
    int pct;
    bool muted;
} VolumeState;

typedef struct {
    bool valid;
    int count;
} UpdatesState;

typedef struct {
    bool valid;
    struct {
        bool active;
        bool urgent;
        int clients;
    } tag[9];
} WorkspacesState;

typedef struct {
    bool valid;
    int level[28];
} GithubState;

typedef struct {
    bool valid;
    bool playing;
    bool paused;
    char display[256];
    char raw[256];
    int64_t scroll_t0_ms;
} MusicState;

typedef struct {
    pid_t pid;
    int fd;
    bool running;
    bool got_data;
    int64_t last_data_ms;
    int64_t next_spawn_ms;
    double target[MAX_CAVA_BARS];
    double cur[MAX_CAVA_BARS];
    int nbars;
    char buf[2048];
    size_t len;
} CavaState;

static Config g_cfg;

static Color col_bg(void) { return rgba((int)g_cfg.color_bg, g_cfg.color_bg_alpha); }
static Color col_surface(void) { return rgb((int)g_cfg.color_surface); }
static Color col_text(void) { return rgb((int)g_cfg.color_text); }
static Color col_subtext(void) { return rgb((int)g_cfg.color_subtext); }
static Color col_bright(void) { return rgb((int)g_cfg.color_bright); }
static Color col_primary(void) { return rgb((int)g_cfg.color_primary); }
static Color col_secondary(void) { return rgb((int)g_cfg.color_secondary); }
static Color col_ok(void) { return rgb((int)g_cfg.color_ok); }
static Color col_focus(void) { return rgb((int)g_cfg.color_focus); }
static Color col_crit(void) { return rgb((int)g_cfg.color_crit); }
static char g_config_path[512];
static char g_output_override[64];
static char g_cava_config_path[512];

static struct wl_display *g_display;
static struct wl_compositor *g_compositor;
static struct wl_shm *g_shm;
static struct zwlr_layer_shell_v1 *g_layer_shell;
static struct zxdg_output_manager_v1 *g_output_manager;

static struct wl_seat *g_seat;
static struct wl_pointer *g_pointer;
static struct wl_output *g_bar_output;
static struct wl_cursor_theme *g_cursor_theme;
static struct wl_surface *g_cursor_surface;
static uint32_t g_pointer_enter_serial;

static struct wl_surface *g_surface;
static struct zwlr_layer_surface_v1 *g_layer_surface;
static struct zxdg_output_v1 *g_bar_xdg_output;
static char g_bar_output_name[64];

static Output g_outputs[8];
static int g_output_count;

static Buffer *g_buffers;
static pixman_image_t *g_bg_cache;
static int g_bg_w, g_bg_h;
static bool g_bg_dirty = true;
static bool g_redraw = true;
static bool g_configured = false;
static int g_bar_width, g_bar_height;
static int g_bar_scale = 1;
static int g_style_sig = -1;

static struct fcft_font *g_font_small;
static struct fcft_font *g_font_med;
static struct fcft_font *g_font_big;
static struct fcft_font *g_font_tiny;

static Rect g_rects[MOD_COUNT];
static bool g_module_avail[MOD_COUNT];
static int g_hover = -1;
static int g_hover_part = 0;

static CpuState g_cpu;
static RamState g_ram;
static NetState g_net;
static BacklightState g_backlight;
static BatteryState g_battery;
static VolumeState g_volume;
static UpdatesState g_updates;
static WorkspacesState g_workspaces;
static GithubState g_github;
static MusicState g_music;
static Job g_jobs[JOB_COUNT];
static CavaState g_cava;

static int64_t g_now_ms;
static int64_t g_next_tick_ms;
static int64_t g_next_anim_ms;
static int64_t g_next_marquee_ms;
static int g_last_minute = -1;
static bool g_marquee_active = false;
static bool g_anim_active = false;
static volatile sig_atomic_t g_quit = 0;
static volatile sig_atomic_t g_reload = 0;
static volatile sig_atomic_t g_toggle = 0;
static bool g_hidden = false;

/* ------------------------------------------------------------------ */
/* Time helpers                                                       */
/* ------------------------------------------------------------------ */

static int64_t mono_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* ------------------------------------------------------------------ */
/* Geometry helpers                                                   */
/* ------------------------------------------------------------------ */

static int module_height(ModuleId id)
{
    switch (id) {
    case MOD_LAUNCHER: return 28;
    case MOD_CLOCK: return 80;
    case MOD_WORKSPACES: return 28;
    case MOD_MUSIC: return 32;
    case MOD_CAVA: return 34;
    case MOD_CPU:
    case MOD_RAM:
    case MOD_UPDATES: return 30;
    case MOD_NET: return 46;
    case MOD_GITHUB: return 52;
    case MOD_VOLUME:
    case MOD_BACKLIGHT: return 28;
    case MOD_BATTERY: return 30;
    default: return 30;
    }
}

static bool module_visible(ModuleId id)
{
    return g_module_avail[id];
}

static int find_next_visible(int group, int from)
{
    for (int i = from; i < g_cfg.group_n[group]; i++) {
        int id = g_cfg.group_mods[group][i];
        if (module_visible((ModuleId)id))
            return id;
    }
    return -1;
}

static int find_prev_visible(int group, int from)
{
    for (int i = from; i >= 0; i--) {
        int id = g_cfg.group_mods[group][i];
        if (module_visible((ModuleId)id))
            return id;
    }
    return -1;
}

static int group_height(int group)
{
    int total = 0;
    int prev = -1;
    for (int i = 0; i < g_cfg.group_n[group]; i++) {
        int id = g_cfg.group_mods[group][i];
        if (!module_visible((ModuleId)id))
            continue;
        bool cont = prev >= 0 && module_is_continuous((ModuleId)prev) &&
                    module_is_continuous((ModuleId)id);
        if (prev >= 0)
            total += cont ? 0 : g_cfg.capsule_gap;
        total += module_height((ModuleId)id);
        prev = id;
    }
    return total;
}

static void place_group(int group, int start_y)
{
    int x = g_cfg.capsule_margin_x;
    int w = g_bar_width - 2 * g_cfg.capsule_margin_x;
    if (w < 20) {
        w = g_bar_width;
        x = 0;
    }
    int y = start_y;
    for (int i = 0; i < g_cfg.group_n[group]; i++) {
        ModuleId id = (ModuleId)g_cfg.group_mods[group][i];
        if (!module_visible(id))
            continue;
        int prev = find_prev_visible(group, i - 1);
        int next = find_next_visible(group, i + 1);
        bool cont_prev = prev >= 0 && module_is_continuous((ModuleId)prev) &&
                         module_is_continuous(id);
        bool cont_next = next >= 0 && module_is_continuous(id) &&
                         module_is_continuous((ModuleId)next);
        if (prev >= 0)
            y += cont_prev ? 0 : g_cfg.capsule_gap;
        int h = module_height(id);
        Rect r = { 0 };
        r.x = x;
        r.y = y;
        r.w = w;
        r.h = h;
        int radius = module_is_continuous(id) ? g_cfg.continuous_radius : g_cfg.capsule_radius;
        r.rtl = r.rtr = cont_prev ? 0 : radius;
        r.rbl = r.rbr = cont_next ? 0 : radius;
        r.visible = true;
        g_rects[id] = r;
        y += h;
    }
}

static void layout_modules(void)
{
    for (int i = 0; i < MOD_COUNT; i++)
        g_rects[i].visible = false;
    if (g_bar_width <= 0 || g_bar_height <= 0)
        return;

    int h_top = group_height(0);
    int h_center = group_height(1);
    int h_bottom = group_height(2);
    int top_start = g_cfg.padding_top;
    int bottom_start = g_bar_height - g_cfg.padding_bottom - h_bottom;
    int top_end = top_start + h_top;
    int center_start = top_end + (bottom_start - top_end - h_center) / 2;
    if (center_start < top_end + g_cfg.capsule_gap)
        center_start = top_end + g_cfg.capsule_gap;
    if (center_start + h_center > bottom_start - g_cfg.capsule_gap)
        center_start = bottom_start - g_cfg.capsule_gap - h_center;
    if (center_start < top_end + g_cfg.capsule_gap)
        center_start = top_end + g_cfg.capsule_gap;

    place_group(0, top_start);
    place_group(1, center_start);
    place_group(2, bottom_start);
}

/* ------------------------------------------------------------------ */
/* Fonts                                                              */
/* ------------------------------------------------------------------ */

static struct fcft_font *load_font(const char *family, int size)
{
    char attr[128];
    snprintf(attr, sizeof(attr), "size=%d:dpi=%d:weight=200", size, 96 * g_bar_scale);
    const char *names[] = {
        family && family[0] ? family : "JetBrainsMono Nerd Font",
        "FiraCode Nerd Font",
        "Iosevka Nerd Font",
        "DejaVu Sans Mono",
        "monospace",
    };
    struct fcft_font *f = fcft_from_name(sizeof(names) / sizeof(names[0]), names, attr);
    if (!f) {
        const char *fallback[] = { "monospace" };
        f = fcft_from_name(1, fallback, attr);
    }
    return f;
}

static void fonts_reload(void)
{
    if (g_font_small) fcft_destroy(g_font_small);
    if (g_font_med) fcft_destroy(g_font_med);
    if (g_font_big) fcft_destroy(g_font_big);
    if (g_font_tiny) fcft_destroy(g_font_tiny);
    g_font_small = load_font(g_cfg.font, g_cfg.font_small);
    g_font_med = load_font(g_cfg.font, g_cfg.font_med);
    g_font_big = load_font(g_cfg.font, g_cfg.font_big);
    g_font_tiny = load_font(g_cfg.font, g_cfg.font_small > 6 ? g_cfg.font_small - 1 : g_cfg.font_small);
}

/* ------------------------------------------------------------------ */
/* Sparklines & formatting                                            */
/* ------------------------------------------------------------------ */

static void spark_push(double *hist, int *head, double v)
{
    hist[*head] = CLAMP(v, 0.0, 100.0);
    *head = (*head + 1) % SPARK_LEN;
}

static void fmt_rate(double bps, char *out, size_t n)
{
    if (bps >= 1048576.0)
        snprintf(out, n, "%.1fM/s", bps / 1048576.0);
    else if (bps >= 1024.0)
        snprintf(out, n, "%.1fK/s", bps / 1024.0);
    else
        snprintf(out, n, "%.0fB/s", bps);
}

/* ------------------------------------------------------------------ */
/* Metrics: native /proc & /sys readers                               */
/* ------------------------------------------------------------------ */

static void read_cpu(void)
{
    FILE *f = fopen("/proc/stat", "r");
    if (!f)
        return;
    char line[512];
    if (!fgets(line, sizeof(line), f)) {
        fclose(f);
        return;
    }
    fclose(f);
    unsigned long long u=0, n=0, s=0, i=0, w=0, iq=0, si=0, st=0;
    if (sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
               &u, &n, &s, &i, &w, &iq, &si, &st) < 4)
        return;
    uint64_t total = u + n + s + i + w + iq + si + st;
    uint64_t idle = i + w;
    if (g_cpu.prev_total > 0 && total > g_cpu.prev_total) {
        uint64_t dt = total - g_cpu.prev_total;
        uint64_t di = idle >= g_cpu.prev_idle ? idle - g_cpu.prev_idle : 0;
        g_cpu.value = CLAMP((double)(dt - di) * 100.0 / (double)dt, 0.0, 100.0);
        spark_push(g_cpu.hist, &g_cpu.head, g_cpu.value);
    }
    g_cpu.prev_total = total;
    g_cpu.prev_idle = idle;
}

static void read_ram(void)
{
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f)
        return;
    char key[64];
    unsigned long long val = 0;
    unsigned long long total = 0, avail = 0;
    char unit[16];
    while (fscanf(f, "%63s %llu %15s", key, &val, unit) == 3) {
        if (!strcmp(key, "MemTotal:"))
            total = val;
        else if (!strcmp(key, "MemAvailable:")) {
            avail = val;
            break;
        }
    }
    fclose(f);
    if (total > 0) {
        g_ram.value = CLAMP((double)(total - avail) * 100.0 / (double)total, 0.0, 100.0);
        spark_push(g_ram.hist, &g_ram.head, g_ram.value);
    }
}

static void read_net(bool push)
{
    FILE *f = fopen("/proc/net/dev", "r");
    if (!f)
        return;
    char line[512];
    if (!fgets(line, sizeof(line), f) || !fgets(line, sizeof(line), f)) {
        fclose(f);
        return;
    }
    uint64_t rx = 0, tx = 0;
    while (fgets(line, sizeof(line), f)) {
        char *colon = strchr(line, ':');
        if (!colon)
            continue;
        *colon = '\0';
        trim(line);
        if (!strcmp(line, "lo"))
            continue;
        char *p = colon + 1;
        unsigned long long vals[16] = { 0 };
        int n = 0;
        while (n < 16) {
            while (*p && isspace((unsigned char)*p))
                p++;
            if (!*p)
                break;
            char *end = NULL;
            vals[n] = strtoull(p, &end, 10);
            if (end == p)
                break;
            n++;
            p = end;
        }
        if (n > 8) {
            rx += vals[0];
            tx += vals[8];
        }
    }
    fclose(f);
    if (g_net.prev_rx > 0 && rx >= g_net.prev_rx)
        g_net.rx_bps = (double)(rx - g_net.prev_rx);
    else
        g_net.rx_bps = 0;
    if (g_net.prev_tx > 0 && tx >= g_net.prev_tx)
        g_net.tx_bps = (double)(tx - g_net.prev_tx);
    else
        g_net.tx_bps = 0;
    g_net.prev_rx = rx;
    g_net.prev_tx = tx;
    if (push) {
        double drx = 100.0 * log10(g_net.rx_bps + 1.0) / log10(16.0 * 1048576.0);
        double dtx = 100.0 * log10(g_net.tx_bps + 1.0) / log10(16.0 * 1048576.0);
        int idx = g_net.head;
        g_net.hist_rx[idx] = CLAMP(drx, 0.0, 100.0);
        g_net.hist_tx[idx] = CLAMP(dtx, 0.0, 100.0);
        g_net.head = (g_net.head + 1) % SPARK_LEN;
    }
}

static bool read_int_file(const char *path, long *out)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return false;
    long v = 0;
    bool ok = fscanf(f, "%ld", &v) == 1;
    fclose(f);
    if (ok)
        *out = v;
    return ok;
}

static void init_backlight(void)
{
    g_backlight.has = false;
    DIR *d = opendir("/sys/class/backlight");
    if (!d)
        return;
    struct dirent *de;
    char name[128] = "";
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.')
            continue;
        set_str(name, sizeof(name), de->d_name);
        break;
    }
    closedir(d);
    if (!name[0])
        return;
    char tmp[320];
    snprintf(tmp, sizeof(tmp), "/sys/class/backlight/%s/max_brightness", name);
    long maxv = 0;
    if (read_int_file(tmp, &maxv) && maxv > 0) {
        snprintf(g_backlight.path, sizeof(g_backlight.path),
                 "/sys/class/backlight/%s/brightness", name);
        g_backlight.max = (int)maxv;
        g_backlight.has = true;
    }
}

static void read_backlight(void)
{
    if (!g_backlight.has)
        return;
    long v = 0;
    if (read_int_file(g_backlight.path, &v) && g_backlight.max > 0) {
        g_backlight.pct = (int)(v * 100 / g_backlight.max);
        g_backlight.pct = CLAMP(g_backlight.pct, 0, 100);
    }
}

static bool backlight_adjust(int delta_pct)
{
    if (!g_backlight.has || g_backlight.max <= 0)
        return false;
    long cur = 0;
    if (!read_int_file(g_backlight.path, &cur))
        return false;
    long step = (long)g_backlight.max * delta_pct / 100;
    if (step == 0)
        step = delta_pct > 0 ? 1 : -1;
    long nv = cur + step;
    long minv = g_backlight.max / 100;
    if (minv < 1)
        minv = 1;
    if (nv < minv)
        nv = minv;
    if (nv > g_backlight.max)
        nv = g_backlight.max;
    FILE *f = fopen(g_backlight.path, "w");
    if (!f)
        return false;
    fprintf(f, "%ld\n", nv);
    bool ok = fclose(f) == 0;
    if (ok) {
        read_backlight();
        g_redraw = true;
    }
    return ok;
}

static bool read_text_file(const char *path, char *buf, size_t sz)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return false;
    if (!fgets(buf, (int)sz, f)) {
        fclose(f);
        return false;
    }
    fclose(f);
    trim(buf);
    return true;
}

static void init_battery(void)
{
    g_battery.has = false;
    DIR *d = opendir("/sys/class/power_supply");
    if (!d)
        return;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.')
            continue;
        char path[320], type[64];
        snprintf(path, sizeof(path), "/sys/class/power_supply/%s/type", de->d_name);
        if (read_text_file(path, type, sizeof(type)) && !strcmp(type, "Battery")) {
            snprintf(g_battery.path, sizeof(g_battery.path),
                     "/sys/class/power_supply/%s", de->d_name);
            g_battery.has = true;
            break;
        }
    }
    closedir(d);
}

static bool ac_online(void)
{
    DIR *d = opendir("/sys/class/power_supply");
    if (!d)
        return false;
    bool online = false;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.')
            continue;
        char path[320], type[64], val[32];
        snprintf(path, sizeof(path), "/sys/class/power_supply/%s/type", de->d_name);
        if (!read_text_file(path, type, sizeof(type)) || strcmp(type, "Mains"))
            continue;
        snprintf(path, sizeof(path), "/sys/class/power_supply/%s/online", de->d_name);
        if (read_text_file(path, val, sizeof(val)) && atoi(val) == 1) {
            online = true;
            break;
        }
    }
    closedir(d);
    return online;
}

static void read_battery(void)
{
    if (!g_battery.has)
        return;
    char path[1024], status[64];
    long cap = 0;
    snprintf(path, sizeof(path), "%s/capacity", g_battery.path);
    if (read_int_file(path, &cap))
        g_battery.pct = (int)CLAMP(cap, 0, 100);
    snprintf(path, sizeof(path), "%s/status", g_battery.path);
    status[0] = '\0';
    read_text_file(path, status, sizeof(status));
    g_battery.charging = strstr(status, "Charging") != NULL;
    g_battery.plugged = strstr(status, "Full") != NULL || ac_online();
}

/* ------------------------------------------------------------------ */
/* Async jobs                                                         */
/* ------------------------------------------------------------------ */

static const char *job_command(JobId id)
{
    switch (id) {
    case JOB_MUSIC: return g_cfg.music_cmd;
    case JOB_VOLUME: return g_cfg.volume_cmd;
    case JOB_UPDATES: return g_cfg.updates_cmd;
    case JOB_WORKSPACES: return g_cfg.workspaces_cmd;
    case JOB_GITHUB: return g_cfg.github_cmd;
    default: return "";
    }
}

static int job_interval(JobId id)
{
    switch (id) {
    case JOB_MUSIC: return g_cfg.interval_music;
    case JOB_VOLUME: return g_cfg.interval_volume;
    case JOB_UPDATES: return g_cfg.interval_updates;
    case JOB_WORKSPACES: return g_cfg.interval_workspaces;
    case JOB_GITHUB: return g_cfg.interval_github;
    default: return 5;
    }
}

static void job_spawn(JobId id)
{
    Job *j = &g_jobs[id];
    if (j->running)
        return;
    const char *cmd = job_command(id);
    if (!cmd || !cmd[0]) {
        j->next_run_ms = g_now_ms + 60000;
        return;
    }
    int p[2];
    if (pipe2(p, O_CLOEXEC) < 0)
        return;
    pid_t pid = fork();
    if (pid == 0) {
        setsid();
        dup2(p[1], STDOUT_FILENO);
        int dn = open("/dev/null", O_RDWR);
        if (dn >= 0) {
            dup2(dn, STDIN_FILENO);
            dup2(dn, STDERR_FILENO);
        }
        close(p[0]);
        close(p[1]);
        execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
        _exit(127);
    }
    close(p[1]);
    if (pid < 0) {
        close(p[0]);
        return;
    }
    j->pid = pid;
    j->fd = p[0];
    j->running = true;
    j->start = time(NULL);
    j->len = 0;
    j->buf[0] = '\0';
    int fl = fcntl(j->fd, F_GETFL);
    if (fl >= 0)
        fcntl(j->fd, F_SETFL, fl | O_NONBLOCK);
    j->interval = job_interval(id);
}

static void parse_music(const char *out, size_t len)
{
    char buf[512];
    snprintf(buf, sizeof(buf), "%.*s", (int)(len < sizeof(buf) - 1 ? len : sizeof(buf) - 1), out);
    trim(buf);
    if (!buf[0]) {
        g_music.valid = false;
        g_music.playing = g_music.paused = false;
        g_music.display[0] = '\0';
        g_music.raw[0] = '\0';
        return;
    }
    char *p1 = strchr(buf, '|');
    char *p2 = p1 ? strchr(p1 + 1, '|') : NULL;
    char status[32] = "", artist[128] = "", title[192] = "";
    if (p1 && p2) {
        *p1 = '\0';
        *p2 = '\0';
        set_str(status, sizeof(status), buf);
        set_str(artist, sizeof(artist), p1 + 1);
        set_str(title, sizeof(title), p2 + 1);
    } else {
        set_str(title, sizeof(title), buf);
    }
    trim(status);
    trim(artist);
    trim(title);
    if (title[0] == '\0' && artist[0] == '\0') {
        g_music.valid = false;
        g_music.playing = g_music.paused = false;
        g_music.display[0] = '\0';
        g_music.raw[0] = '\0';
        return;
    }
    g_music.valid = true;
    g_music.playing = strstr(status, "Playing") != NULL;
    g_music.paused = strstr(status, "Paused") != NULL;
    char raw[256];
    if (artist[0] && title[0])
        snprintf(raw, sizeof(raw), "%s - %s", artist, title);
    else if (title[0])
        snprintf(raw, sizeof(raw), "%s", title);
    else
        snprintf(raw, sizeof(raw), "%s", artist);
    if (strcmp(raw, g_music.raw) != 0) {
        set_str(g_music.raw, sizeof(g_music.raw), raw);
        set_str(g_music.display, sizeof(g_music.display), raw);
        g_music.scroll_t0_ms = g_now_ms;
    }
}

static void parse_volume(const char *out, size_t len)
{
    char buf[1024];
    snprintf(buf, sizeof(buf), "%.*s", (int)(len < sizeof(buf) - 1 ? len : sizeof(buf) - 1), out);
    int pct = -1;
    char *pctpos = strchr(buf, '%');
    if (pctpos) {
        char *s = pctpos;
        while (s > buf && isdigit((unsigned char)s[-1]))
            s--;
        if (s < pctpos)
            pct = atoi(s);
    }
    if (pct < 0) {
        char *v = strstr(buf, "Volume:");
        if (v) {
            double f = atof(v + 7);
            if (f >= 0.0 && f <= 2.0)
                pct = (int)(f * 100.0 + 0.5);
        }
    }
    if (pct >= 0) {
        g_volume.valid = true;
        g_volume.pct = CLAMP(pct, 0, 150);
        g_volume.muted = strstr(buf, "MUTED") != NULL ||
                         strstr(buf, "[off]") != NULL ||
                         strstr(buf, "yes") != NULL;
    } else {
        g_volume.valid = false;
    }
}

static void parse_workspaces(const char *out, size_t len)
{
    char buf[8192];
    snprintf(buf, sizeof(buf), "%.*s", (int)(len < sizeof(buf) - 1 ? len : sizeof(buf) - 1), out);
    char *tags = strstr(buf, "\"tags\":[");
    if (!tags)
        return;
    char *p = strchr(tags, '[');
    if (!p)
        return;
    p++;
    struct { bool active; bool urgent; int clients; } parsed[9];
    memset(parsed, 0, sizeof(parsed));
    bool any = false;
    while (p && *p) {
        char *ip = strstr(p, "\"index\":");
        if (!ip)
            break;
        int idx = atoi(ip + 8);
        char *next = strstr(ip + 8, "\"index\":");
        char *limit = next ? next : buf + strlen(buf);
        if (idx >= 1 && idx <= 9) {
            char *act = strstr(ip, "\"is_active\":");
            if (act && act < limit)
                parsed[idx - 1].active = strncmp(act + 12, "true", 4) == 0;
            char *urg = strstr(ip, "\"is_urgent\":");
            if (urg && urg < limit)
                parsed[idx - 1].urgent = strncmp(urg + 12, "true", 4) == 0;
            char *cc = strstr(ip, "\"client_count\":");
            if (cc && cc < limit)
                parsed[idx - 1].clients = atoi(cc + 15);
            any = true;
        }
        if (!next)
            break;
        p = next;
    }
    if (any) {
        g_workspaces.valid = true;
        for (int i = 0; i < 9; i++) {
            g_workspaces.tag[i].active = parsed[i].active;
            g_workspaces.tag[i].urgent = parsed[i].urgent;
            g_workspaces.tag[i].clients = parsed[i].clients;
        }
    }
}

static void parse_github(const char *out, size_t len)
{
    char buf[256];
    snprintf(buf, sizeof(buf), "%.*s", (int)(len < sizeof(buf) - 1 ? len : sizeof(buf) - 1), out);
    int levels[28] = { 0 };
    int n = 0;
    for (const char *p = buf; *p && n < 28; p++) {
        if (*p >= '0' && *p <= '4')
            levels[n++] = *p - '0';
    }
    if (n > 0) {
        g_github.valid = true;
        for (int i = 0; i < 28; i++)
            g_github.level[i] = i < n ? levels[i] : 0;
    }
}

static void parse_updates(const char *out, size_t len)
{
    char buf[128];
    snprintf(buf, sizeof(buf), "%.*s", (int)(len < sizeof(buf) - 1 ? len : sizeof(buf) - 1), out);
    trim(buf);
    char *end = NULL;
    long v = strtol(buf, &end, 10);
    if (end != buf) {
        g_updates.valid = true;
        g_updates.count = (int)(v < 0 ? 0 : v);
    }
}

static void job_parse(JobId id)
{
    Job *j = &g_jobs[id];
    switch (id) {
    case JOB_MUSIC: parse_music(j->buf, j->len); break;
    case JOB_VOLUME: parse_volume(j->buf, j->len); break;
    case JOB_UPDATES: parse_updates(j->buf, j->len); break;
    case JOB_WORKSPACES: parse_workspaces(j->buf, j->len); break;
    case JOB_GITHUB: parse_github(j->buf, j->len); break;
    default: break;
    }
}

static void job_read(JobId id)
{
    Job *j = &g_jobs[id];
    if (!j->running || j->fd < 0)
        return;
    char tmp[1024];
    bool eof = false;
    for (;;) {
        ssize_t n = read(j->fd, tmp, sizeof(tmp));
        if (n > 0) {
            if (j->len < sizeof(j->buf) - 1) {
                size_t room = sizeof(j->buf) - 1 - j->len;
                size_t take = (size_t)n < room ? (size_t)n : room;
                memcpy(j->buf + j->len, tmp, take);
                j->len += take;
                j->buf[j->len] = '\0';
            }
        } else if (n == 0) {
            eof = true;
            break;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;
            if (errno == EINTR)
                continue;
            eof = true;
            break;
        }
    }
    if (eof) {
        close(j->fd);
        j->fd = -1;
        j->running = false;
        job_parse(id);
        int64_t nr = g_now_ms + (int64_t)job_interval(id) * 1000;
        if (j->next_run_ms > g_now_ms && j->next_run_ms < nr)
            nr = j->next_run_ms;
        j->next_run_ms = nr;
        g_redraw = true;
    }
}

static void jobs_poll_tick(void)
{
    for (int i = 0; i < JOB_COUNT; i++) {
        Job *j = &g_jobs[i];
        if (j->running) {
            if (time(NULL) - j->start > 20) {
                kill(j->pid, SIGTERM);
                close(j->fd);
                j->fd = -1;
                j->running = false;
                j->next_run_ms = g_now_ms + 5000;
            }
        } else if (g_now_ms >= j->next_run_ms) {
            job_spawn((JobId)i);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Cava child process                                                 */
/* ------------------------------------------------------------------ */

static void cava_parse_frame(const char *line)
{
    int n = 0;
    const char *p = line;
    while (*p && n < g_cava.nbars) {
        while (*p && (*p == ' ' || *p == '\t'))
            p++;
        if (!*p)
            break;
        char *end = NULL;
        long v = strtol(p, &end, 10);
        if (end == p)
            break;
        g_cava.target[n++] = CLAMP((double)v / 8.0, 0.0, 1.0);
        p = end;
        if (*p == ';')
            p++;
        else if (*p && *p != ' ')
            p++;
    }
    if (n > 0) {
        for (int i = n; i < g_cava.nbars; i++)
            g_cava.target[i] = g_cava.target[0];
        g_cava.got_data = true;
        g_cava.last_data_ms = g_now_ms;
        g_anim_active = true;
        g_next_anim_ms = g_now_ms;
    }
}

static void cava_spawn(void)
{
    if (!g_cfg.cava_cmd[0])
        return;
    if (g_cava.running)
        return;
    int p[2];
    if (pipe2(p, O_CLOEXEC) < 0)
        return;
    pid_t pid = fork();
    if (pid == 0) {
        setsid();
        dup2(p[1], STDOUT_FILENO);
        int dn = open("/dev/null", O_RDWR);
        if (dn >= 0) {
            dup2(dn, STDIN_FILENO);
            dup2(dn, STDERR_FILENO);
        }
        close(p[0]);
        close(p[1]);
        execl("/bin/sh", "sh", "-c", g_cfg.cava_cmd, (char *)NULL);
        _exit(127);
    }
    close(p[1]);
    if (pid < 0) {
        close(p[0]);
        return;
    }
    g_cava.pid = pid;
    g_cava.fd = p[0];
    g_cava.running = true;
    g_cava.len = 0;
    g_cava.got_data = false;
    int fl = fcntl(g_cava.fd, F_GETFL);
    if (fl >= 0)
        fcntl(g_cava.fd, F_SETFL, fl | O_NONBLOCK);
}

static void cava_read(void)
{
    if (!g_cava.running)
        return;
    for (;;) {
        ssize_t n = read(g_cava.fd, g_cava.buf + g_cava.len, sizeof(g_cava.buf) - 1 - g_cava.len);
        if (n > 0) {
            g_cava.len += (size_t)n;
            g_cava.buf[g_cava.len] = '\0';
            char *start = g_cava.buf;
            char *nl;
            while ((nl = strchr(start, '\n'))) {
                *nl = '\0';
                cava_parse_frame(start);
                start = nl + 1;
            }
            size_t remain = strlen(start);
            if (remain < sizeof(g_cava.buf) - 1)
                memmove(g_cava.buf, start, remain + 1);
            else
                g_cava.len = 0;
            g_cava.len = remain;
        } else if (n == 0) {
            close(g_cava.fd);
            g_cava.fd = -1;
            g_cava.running = false;
            g_cava.got_data = false;
            g_cava.next_spawn_ms = g_now_ms + 10000;
            break;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;
            if (errno == EINTR)
                continue;
            close(g_cava.fd);
            g_cava.fd = -1;
            g_cava.running = false;
            g_cava.next_spawn_ms = g_now_ms + 10000;
            break;
        }
    }
}

static void cava_animation_tick(void)
{
    bool moving = false;
    for (int i = 0; i < g_cava.nbars; i++) {
        double target = g_cava.target[i];
        double diff = target - g_cava.cur[i];
        if (fabs(diff) > 0.005) {
            g_cava.cur[i] += diff * 0.45;
            moving = true;
        } else {
            g_cava.cur[i] = target;
        }
    }
    if (moving)
        g_redraw = true;
    bool has_data = g_cava.running && (g_now_ms - g_cava.last_data_ms < 3500);
    g_anim_active = moving || has_data;
}

/* ------------------------------------------------------------------ */
/* Module style & drawing                                             */
/* ------------------------------------------------------------------ */

static Color g_dark_fg;

static int compute_style_sig(void)
{
    int sig = 0;
    if (g_updates.valid && g_updates.count > 0)
        sig |= 1;
    if (g_battery.has) {
        if (!g_battery.charging && g_battery.pct <= 10)
            sig |= 2;
        else if (!g_battery.charging && g_battery.pct <= 20)
            sig |= 4;
    }
    return sig;
}

static void module_style(ModuleId id, Color *accent, Color *accent2, Color *fg)
{
    Color a = col_primary();
    *fg = col_text();
    switch (id) {
    case MOD_LAUNCHER: a = col_primary(); break;
    case MOD_CLOCK: a = col_primary(); break;
    case MOD_WORKSPACES: a = col_primary(); break;
    case MOD_MUSIC: a = col_secondary(); break;
    case MOD_CAVA: a = col_secondary(); break;
    case MOD_CPU: a = col_secondary(); break;
    case MOD_RAM: a = col_ok(); break;
    case MOD_UPDATES: a = col_focus(); break;
    case MOD_NET: a = col_primary(); break;
    case MOD_GITHUB: a = col_ok(); break;
    case MOD_VOLUME: a = col_secondary(); break;
    case MOD_BACKLIGHT: a = col_ok(); break;
    case MOD_BATTERY:
        a = col_ok();
        if (!g_battery.charging && g_battery.pct <= 10)
            a = col_crit();
        else if (!g_battery.charging && g_battery.pct <= 20)
            a = col_focus();
        break;
    default: break;
    }
    *accent = a;
    *accent2 = a;
}

static void update_availability(void)
{
    g_module_avail[MOD_LAUNCHER] = true;
    g_module_avail[MOD_CLOCK] = true;
    g_module_avail[MOD_CAVA] = g_cfg.cava_cmd[0] != '\0';
    g_module_avail[MOD_MUSIC] = true;
    g_module_avail[MOD_CPU] = true;
    g_module_avail[MOD_RAM] = true;
    g_module_avail[MOD_UPDATES] = true;
    g_module_avail[MOD_NET] = true;
    g_module_avail[MOD_VOLUME] = true;
    g_module_avail[MOD_BACKLIGHT] = g_backlight.has;
    g_module_avail[MOD_BATTERY] = g_battery.has;
    g_module_avail[MOD_WORKSPACES] = true;
    g_module_avail[MOD_GITHUB] = true;
    g_cava.nbars = CLAMP(g_cfg.cava_bars, 1, MAX_CAVA_BARS);
}

static void sync_availability(void)
{
    bool before[MOD_COUNT];
    memcpy(before, g_module_avail, sizeof(before));
    update_availability();
    if (memcmp(before, g_module_avail, sizeof(before)) != 0) {
        g_bg_dirty = true;
        g_redraw = true;
        if (g_bar_width > 0 && g_bar_height > 0)
            layout_modules();
    }
}

static void rebuild_bg(void)
{
    if (g_bg_cache) {
        pixman_image_unref(g_bg_cache);
        g_bg_cache = NULL;
    }
    if (g_bar_width <= 0 || g_bar_height <= 0)
        return;
    int S = g_bar_scale;
    int bw = g_bar_width * S;
    int bh = g_bar_height * S;
    g_bg_cache = pixman_image_create_bits(PIXMAN_a8r8g8b8, bw, bh, NULL, bw * 4);
    if (!g_bg_cache)
        return;
    g_bg_w = bw;
    g_bg_h = bh;
    fill_rect_op(g_bg_cache, 0, 0, bw, bh, (Color){ 0, 0, 0, 0 }, PIXMAN_OP_SRC);

    int R = g_cfg.radius * S;
    Color border = with_alpha(col_primary(), 0.24f);
    Color bg = col_bg();
    fill_round_rect(g_bg_cache, 0, 0, bw, bh, R, R, R, R, border, PIXMAN_OP_OVER);
    int bs = 1 * S;
    int ir = R - bs;
    if (ir < 0) ir = 0;
    fill_round_rect(g_bg_cache, bs, bs, bw - 2 * bs, bh - 2 * bs, ir, ir, ir, ir, bg, PIXMAN_OP_OVER);

    layout_modules();
    g_bg_dirty = false;
    g_style_sig = compute_style_sig();
}

/* Draw helpers in buffer pixels */
static int baseline_for(struct fcft_font *f, int top, int height)
{
    return top + (height + f->ascent - f->descent) / 2;
}

static void draw_centered_line(pixman_image_t *dst, struct fcft_font *f, int r_x, int r_w,
                               int baseline, const char *text, Color col)
{
    int w = text_width(f, text);
    int x = r_x + (r_w - w) / 2;
    draw_text(dst, f, x, baseline, text, col, 0, false);
}

static void draw_multiline(pixman_image_t *dst, struct fcft_font *f, int r_x, int r_y,
                           int r_w, int r_h, const char *const *lines, int n, Color col, int gap)
{
    int lh = f->height + gap;
    int total = n * f->height + (n - 1) * gap;
    int top = r_y + (r_h - total) / 2;
    for (int i = 0; i < n; i++) {
        int baseline = top + i * lh + (f->height + f->ascent - f->descent) / 2;
        draw_centered_line(dst, f, r_x, r_w, baseline, lines[i], col);
    }
}

#define BTN_W 22

static void draw_glass_pill(pixman_image_t *dst, int x, int y, int w, int h,
                            Color border, Color fill, int bw)
{
    if (w <= 0 || h <= 0)
        return;
    int r = h / 2;
    fill_round_rect(dst, x, y, w, h, r, r, r, r, border, PIXMAN_OP_OVER);
    int iw = w - 2 * bw, ih = h - 2 * bw;
    if (iw > 0 && ih > 0) {
        int ir = ih / 2;
        fill_round_rect(dst, x + bw, y + bw, iw, ih, ir, ir, ir, ir, fill, PIXMAN_OP_OVER);
    }
}

static void draw_progress_bar(pixman_image_t *dst, int x, int y, int w, int h,
                              float ratio, Color accent)
{
    if (w <= 0 || h <= 0)
        return;
    int r = h / 2;
    fill_round_rect(dst, x, y, w, h, r, r, r, r, with_alpha(col_surface(), 0.60f), PIXMAN_OP_OVER);
    ratio = ratio < 0.f ? 0.f : (ratio > 1.f ? 1.f : ratio);
    if (ratio <= 0.001f)
        return;
    int fw = (int)(w * ratio + 0.5f);
    if (fw < h) fw = h;
    if (fw > w) fw = w;
    fill_round_rect(dst, x, y, fw, h, r, r, r, r, with_alpha(accent, 0.92f), PIXMAN_OP_OVER);
}

static void draw_btn_minus(pixman_image_t *dst, int cx, int cy, Color fg)
{
    int S = g_bar_scale;
    int len = 9 * S, th = 2 * S, r = S;
    fill_round_rect(dst, cx - len / 2, cy - th / 2, len, th, r, r, r, r,
                    with_alpha(fg, 0.78f), PIXMAN_OP_OVER);
}

static void draw_btn_plus(pixman_image_t *dst, int cx, int cy, Color fg)
{
    int S = g_bar_scale;
    int len = 9 * S, th = 2 * S, r = S;
    Color c = with_alpha(fg, 0.78f);
    fill_round_rect(dst, cx - len / 2, cy - th / 2, len, th, r, r, r, r, c, PIXMAN_OP_OVER);
    fill_round_rect(dst, cx - th / 2, cy - len / 2, th, len, r, r, r, r, c, PIXMAN_OP_OVER);
}

static int module_part(ModuleId id, int lx, int ly)
{
    Rect *r = &g_rects[id];
    if (id == MOD_CLOCK) {
        if (!r->visible || !g_font_small || !g_font_big)
            return 0;
        int gap = 5 * g_bar_scale;
        int total = g_font_small->height + gap + g_font_big->height;
        int top = r->y + (r->h - total) / 2;
        return ly <= top + g_font_small->height ? -1 : 1;
    }
    if (id != MOD_VOLUME && id != MOD_BACKLIGHT)
        return 0;
    if (!r->visible)
        return 0;
    if (lx < r->x + BTN_W)
        return -1;
    if (lx >= r->x + r->w - BTN_W)
        return 1;
    return 0;
}

static void draw_metric_module(pixman_image_t *dst, Rect *r, const char *label,
                               double pct, Color accent, Color fg)
{
    int S = g_bar_scale;
    int x = r->x * S, y = r->y * S, w = r->w * S, h = r->h * S;
    int pad_x = 10 * S;
    int ix = x + pad_x, iw = w - 2 * pad_x;
    struct fcft_font *fs = g_font_small ? g_font_small : g_font_med;
    int bar_h = 3 * S, gap = 5 * S;
    int total = fs->height + gap + bar_h;
    int top = y + (h - total) / 2;
    int baseline = top + (fs->height + fs->ascent - fs->descent) / 2;
    char val[32];
    snprintf(val, sizeof(val), "%.0f%%", pct);
    int vw = text_width(fs, val);
    draw_text(dst, fs, ix, baseline, label, with_alpha(col_subtext(), 0.92f), 0, false);
    draw_text(dst, fs, ix + iw - vw, baseline, val, fg, 0, false);
    draw_progress_bar(dst, ix, top + fs->height + gap, iw, bar_h,
                      (float)(pct / 100.0), accent);
}

static void draw_control_module(pixman_image_t *dst, ModuleId id, Rect *r, Color accent,
                                bool valid, bool muted, int pct)
{
    int S = g_bar_scale;
    int x = r->x * S, y = r->y * S, w = r->w * S, h = r->h * S;
    int btn_w = BTN_W * S;
    int cy = y + h / 2;
    Color icon = with_alpha(col_subtext(), 0.85f);
    if (g_hover == (int)id && g_hover_part != 0) {
        int bx = g_hover_part < 0 ? x : x + w - btn_w;
        int pad = 4 * S;
        fill_round_rect(dst, bx + pad, y + 5 * S, btn_w - 2 * pad, h - 10 * S,
                        8 * S, 8 * S, 8 * S, 8 * S, (Color){ 1, 1, 1, 0.12f }, PIXMAN_OP_OVER);
    }
    draw_btn_minus(dst, x + btn_w / 2, cy, icon);
    draw_btn_plus(dst, x + w - btn_w / 2, cy, icon);

    int tx = x + btn_w + 4 * S;
    int tw = w - 2 * btn_w - 8 * S;
    if (tw < 10 * S) {
        tx = x + btn_w;
        tw = w - 2 * btn_w;
    }
    int th = 2 * S;
    int ty = cy - th / 2;
    float ratio = 0.f;
    Color fill = with_alpha(accent, 0.35f);
    if (valid && !muted) {
        ratio = (float)pct / 100.0f;
        if (ratio > 1.f) ratio = 1.f;
        if (ratio < 0.f) ratio = 0.f;
        fill = accent;
    }
    int rr = th / 2;
    fill_round_rect(dst, tx, ty, tw, th, rr, rr, rr, rr, with_alpha(col_surface(), 0.65f), PIXMAN_OP_OVER);
    if (ratio > 0.001f) {
        int fw = (int)(tw * ratio + 0.5f);
        if (fw < th) fw = th;
        if (fw > tw) fw = tw;
        fill_round_rect(dst, tx, ty, fw, th, rr, rr, rr, rr, with_alpha(fill, 0.92f), PIXMAN_OP_OVER);
    }
    int kx = tx + (int)(tw * ratio + 0.5f);
    if (kx < tx) kx = tx;
    if (kx > tx + tw) kx = tx + tw;
    int glow = 5 * S, ring = 4 * S, inner = 2 * S;
    fill_round_rect(dst, kx - glow, cy - glow, 2 * glow, 2 * glow,
                    glow, glow, glow, glow, with_alpha(fill, 0.16f), PIXMAN_OP_OVER);
    fill_round_rect(dst, kx - ring, cy - ring, 2 * ring, 2 * ring,
                    ring, ring, ring, ring, with_alpha(fill, 0.95f), PIXMAN_OP_OVER);
    fill_round_rect(dst, kx - inner, cy - inner, 2 * inner, 2 * inner,
                    inner, inner, inner, inner, with_alpha(col_bg(), 0.92f), PIXMAN_OP_OVER);
}

static void draw_symmetric_bars(pixman_image_t *dst, int x, int y, int w, int h,
                                int nbars, const double *vals, Color accent)
{
    if (nbars < 1)
        return;
    int S = g_bar_scale;
    int pad_x = 10 * S;
    int avail_w = w - 2 * pad_x;
    int gap = 4 * S;
    int bw = (avail_w - (nbars - 1) * gap) / nbars;
    if (bw < 1) bw = 1;
    int total_w = nbars * bw + (nbars - 1) * gap;
    int bx = x + (w - total_w) / 2;
    int cy = y + (h - 4 * S) / 2;
    int max_h = h - 10 * S;
    if (max_h < 2 * S) max_h = 2 * S;
    int min_h = 4 * S;
    if (min_h > max_h) min_h = max_h;
    int rad = (bw + 1) / 2;
    for (int i = 0; i < nbars; i++) {
        int px = bx + i * (bw + gap);
        fill_round_rect(dst, px, cy - max_h / 2, bw, max_h, rad, rad, rad, rad,
                        with_alpha(accent, 0.07f), PIXMAN_OP_OVER);
        double v = vals ? vals[i] : 0.0;
        v = CLAMP(v, 0.0, 1.0);
        int bh = min_h + (int)(v * (max_h - min_h) + 0.5);
        if (bh > max_h) bh = max_h;
        fill_round_rect(dst, px, cy - bh / 2, bw, bh, rad, rad, rad, rad,
                        with_alpha(accent, 0.86f), PIXMAN_OP_OVER);
    }
    int gy = y + h - 2 * S;
    fill_round_rect(dst, x + pad_x, gy, avail_w, 1 * S, S, S, S, S,
                    with_alpha(accent, 0.24f), PIXMAN_OP_OVER);
}

static void draw_sparkline(pixman_image_t *dst, int x, int y, int w, int h,
                           const double *hist, int head, Color color)
{
    if (w <= 1 || h <= 1)
        return;
    int S = g_bar_scale;
    for (int px = 0; px < w; px++) {
        double pos = (double)px / (double)(w - 1) * (double)(SPARK_LEN - 1);
        int i0 = (int)pos;
        if (i0 >= SPARK_LEN - 1) {
            i0 = SPARK_LEN - 1;
        }
        double frac = pos - i0;
        int idx0 = (head + i0) % SPARK_LEN;
        int idx1 = (head + i0 + 1) % SPARK_LEN;
        double v0 = hist[idx0];
        double v1 = i0 + 1 < SPARK_LEN ? hist[idx1] : v0;
        double v = v0 + (v1 - v0) * frac;
        v = CLAMP(v, 0.0, 100.0);
        int py = y + h - 1 - (int)((v / 100.0) * (double)(h - 1) + 0.5);
        if (py < y) py = y;
        if (py >= y + h) py = y + h - 1;
        fill_rect_op(dst, x + px, py - S, 1, 2 * S, with_alpha(color, 0.88f), PIXMAN_OP_OVER);
    }
}

static void draw_module_content(pixman_image_t *dst, ModuleId id, Rect *r)
{
    int S = g_bar_scale;
    int x = r->x * S, y = r->y * S, w = r->w * S, h = r->h * S;
    Color c1, c2, fg;
    module_style(id, &c1, &c2, &fg);
    struct fcft_font *fs = g_font_small;
    struct fcft_font *fm = g_font_med;
    struct fcft_font *fb = g_font_big;
    if (!fs || !fm || !fb)
        return;

    switch (id) {
    case MOD_LAUNCHER: {
        int pad_x = 10 * S;
        int ix = x + pad_x;
        int rx = x + w - pad_x;
        int bw1 = 14 * S, bw2 = 9 * S, bh = 2 * S, gap = 4 * S;
        int total = 3 * bh + 2 * gap;
        int top = y + (h - total) / 2;
        int rr = bh / 2;
        Color lc = with_alpha(col_subtext(), 0.82f);
        fill_round_rect(dst, ix, top, bw1, bh, rr, rr, rr, rr, lc, PIXMAN_OP_OVER);
        fill_round_rect(dst, ix, top + bh + gap, bw2, bh, rr, rr, rr, rr, lc, PIXMAN_OP_OVER);
        fill_round_rect(dst, ix, top + 2 * (bh + gap), bw1, bh, rr, rr, rr, rr, lc, PIXMAN_OP_OVER);
        int cy = y + h / 2;
        int gr = 5 * S, dr = 2 * S;
        fill_round_rect(dst, rx - gr, cy - gr, 2 * gr, 2 * gr, gr, gr, gr, gr,
                        with_alpha(c1, 0.12f), PIXMAN_OP_OVER);
        fill_round_rect(dst, rx - dr, cy - dr, 2 * dr, 2 * dr, dr, dr, dr, dr,
                        with_alpha(c1, 0.80f), PIXMAN_OP_OVER);
        break;
    }
    case MOD_CLOCK: {
        time_t t = time(NULL);
        struct tm tmv;
        localtime_r(&t, &tmv);
        char date[64], hm[32];
        strftime(date, sizeof(date), "%A, %d %b", &tmv);
        strftime(hm, sizeof(hm), "%H:%M", &tmv);
        int dtw = text_width(fs, date);
        int gap = 5 * S;
        int total = fs->height + gap + fb->height;
        int top = y + (h - total) / 2;
        int b1 = top + (fs->height + fs->ascent - fs->descent) / 2;
        int b2 = top + fs->height + gap + (fb->height + fb->ascent - fb->descent) / 2;
        draw_text(dst, fs, x + (w - dtw) / 2, b1, date,
                  with_alpha(col_primary(), 0.90f), 0, false);
        int tw = text_width(fb, hm);
        int tx = x + (w - tw) / 2;
        Color halo = with_alpha(col_primary(), 0.09f);
        draw_text(dst, fb, tx - S, b2, hm, halo, 0, false);
        draw_text(dst, fb, tx + S, b2, hm, halo, 0, false);
        draw_text(dst, fb, tx, b2 - S, hm, halo, 0, false);
        draw_text(dst, fb, tx, b2 + S, hm, halo, 0, false);
        draw_text(dst, fb, tx, b2, hm, col_bright(), 0, false);
        break;
    }
    case MOD_WORKSPACES: {
        int pad_x = 10 * S;
        int ix = x + pad_x, iw = w - 2 * pad_x;
        int cell_w = iw / 5;
        int baseline = baseline_for(fs, y, h);
        for (int i = 0; i < 5; i++) {
            bool active = g_workspaces.valid ? g_workspaces.tag[i].active : (i == 0);
            bool urgent = g_workspaces.valid && g_workspaces.tag[i].urgent;
            int clients = g_workspaces.valid ? g_workspaces.tag[i].clients : 0;
            int cx = ix + i * cell_w + cell_w / 2;
            if (active) {
                int pw = 26 * S, ph = 20 * S;
                int px = cx - pw / 2, py = y + (h - ph) / 2;
                fill_round_rect(dst, px - 2 * S, py - 2 * S, pw + 4 * S, ph + 4 * S,
                                (ph + 4 * S) / 2, (ph + 4 * S) / 2,
                                (ph + 4 * S) / 2, (ph + 4 * S) / 2,
                                with_alpha(c1, 0.10f), PIXMAN_OP_OVER);
                draw_glass_pill(dst, px, py, pw, ph, with_alpha(c1, 0.88f),
                                with_alpha(col_bg(), 0.78f), 1 * S);
            }
            char num[8];
            snprintf(num, sizeof(num), "%d", i + 1);
            Color tc;
            if (active)
                tc = col_bright();
            else if (urgent)
                tc = with_alpha(col_focus(), 0.92f);
            else
                tc = with_alpha(col_subtext(), clients > 0 ? 0.55f : 0.32f);
            int nw = text_width(fs, num);
            draw_text(dst, fs, cx - nw / 2, baseline, num, tc, 0, false);
        }
        break;
    }
    case MOD_MUSIC: {
        int cpx = x + 10 * S, cpw = w - 20 * S;
        int cph = h - 6 * S, cpy = y + (h - cph) / 2;
        bool show_text = g_music.valid;
        Color border = with_alpha(c1, show_text ? 0.32f : 0.15f);
        Color fill = show_text ? with_alpha(col_bg(), 0.50f) : with_alpha(col_bg(), 0.32f);
        draw_glass_pill(dst, cpx, cpy, cpw, cph, border, fill, 1 * S);
        int pad = 9 * S;
        int baseline = baseline_for(fs, cpy, cph);
        const char *note = "♫";
        int icon_w = text_width(fs, note);
        int icon_x = cpx + pad;
        draw_text(dst, fs, icon_x, baseline, note,
                  with_alpha(c1, show_text ? 0.95f : 0.30f), 0, false);
        if (!show_text)
            break;
        int text_x = icon_x + icon_w + 4 * S;
        int text_right = cpx + cpw - pad;
        int avail = text_right - text_x;
        if (avail <= 0)
            break;
        const char *text = g_music.display;
        int tw = text_width(fs, text);
        Color tcol = with_alpha(col_text(), 0.96f);
        pixman_region32_t clip;
        pixman_region32_init_rect(&clip, text_x, cpy, avail, cph);
        pixman_image_set_clip_region32(dst, &clip);
        if (tw <= avail) {
            draw_text(dst, fs, text_x, baseline, text, tcol, 0, false);
        } else {
            int cycle = tw + 24 * S;
            int64_t elapsed = g_now_ms - g_music.scroll_t0_ms;
            if (elapsed < 0) elapsed = 0;
            int offset = (int)((elapsed * 24 * S / 1000) % cycle);
            draw_text(dst, fs, text_x - offset, baseline, text, tcol, 0, false);
            g_marquee_active = true;
            g_next_marquee_ms = g_now_ms + 50;
        }
        pixman_image_set_clip_region32(dst, NULL);
        pixman_region32_fini(&clip);
        break;
    }
    case MOD_CAVA: {
        int n = CLAMP(g_cava.nbars, 1, MAX_CAVA_BARS);
        draw_symmetric_bars(dst, x, y, w, h, n, g_cava.cur, c1);
        break;
    }
    case MOD_CPU:
        draw_metric_module(dst, r, "CPU", g_cpu.value, c1, fg);
        break;
    case MOD_RAM:
        draw_metric_module(dst, r, "RAM", g_ram.value, c1, fg);
        break;
    case MOD_UPDATES: {
        struct fcft_font *ufs = g_font_tiny ? g_font_tiny : fs;
        int pad_x = 6 * S;
        int ix = x + pad_x, iw = w - 2 * pad_x;
        int baseline = baseline_for(ufs, y, h);
        draw_text(dst, ufs, ix, baseline, "Actualizaciones",
                  with_alpha(col_subtext(), 0.92f), 0, false);
        char txt[16];
        if (!g_updates.valid)
            snprintf(txt, sizeof(txt), "…");
        else if (g_updates.count > 99)
            snprintf(txt, sizeof(txt), "99+");
        else if (g_updates.count > 0)
            snprintf(txt, sizeof(txt), "%d", g_updates.count);
        else
            snprintf(txt, sizeof(txt), "Al día");
        int tw = text_width(ufs, txt);
        int ph = 18 * S;
        int pw = tw + 8 * S;
        if (pw < 24 * S) pw = 24 * S;
        int px = ix + iw - pw;
        int py = y + (h - ph) / 2;
        int rr = ph / 2;
        fill_round_rect(dst, px, py, pw, ph, rr, rr, rr, rr,
                        with_alpha(c1, 0.95f), PIXMAN_OP_OVER);
        int pb = py + (ph + ufs->ascent - ufs->descent) / 2;
        draw_text(dst, ufs, px + (pw - tw) / 2, pb, txt, rgb((int)g_cfg.color_bg), 0, false);
        break;
    }
    case MOD_NET: {
        char rxs[32], txs[32];
        fmt_rate(g_net.rx_bps, rxs, sizeof(rxs));
        fmt_rate(g_net.tx_bps, txs, sizeof(txs));
        int pad_x = 10 * S;
        int ix = x + pad_x, iw = w - 2 * pad_x;
        int row_h = 18 * S;
        int top = y + (h - 2 * row_h) / 2;
        const char *labels[2] = { "RX", "TX" };
        const char *rates[2] = { rxs, txs };
        const double *hists[2] = { g_net.hist_rx, g_net.hist_tx };
        Color cols[2] = { col_secondary(), col_primary() };
        for (int i = 0; i < 2; i++) {
            int ry = top + i * row_h;
            int baseline = baseline_for(fs, ry, row_h);
            draw_text(dst, fs, ix, baseline, labels[i],
                      with_alpha(col_subtext(), 0.78f), 0, false);
            draw_text(dst, fs, ix + 26 * S, baseline, rates[i],
                      with_alpha(col_text(), 0.86f), 0, false);
            int sx = ix + iw - 46 * S;
            int sy = ry + (row_h - 12 * S) / 2;
            draw_sparkline(dst, sx, sy, 46 * S, 12 * S, hists[i], g_net.head, cols[i]);
        }
        break;
    }
    case MOD_GITHUB: {
        int pad_x = 10 * S, pad_y = 4 * S;
        int aw = w - 2 * pad_x, ah = h - 2 * pad_y;
        if (aw < 7 || ah < 4)
            break;
        int cw = aw / 7, ch = ah / 4;
        int m = cw < ch ? cw : ch;
        int dot = m * 55 / 100;
        dot = CLAMP(dot, 3 * S, 8 * S);
        int ox = x + pad_x + (aw - cw * 7) / 2;
        int oy = y + pad_y + (ah - ch * 4) / 2;
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 7; col++) {
                int idx = row * 7 + col;
                int lvl = (g_github.valid && idx < 28) ? g_github.level[idx] : 0;
                Color dc;
                switch (lvl) {
                case 0: dc = with_alpha(col_surface(), 0.58f); break;
                case 1: dc = with_alpha(col_secondary(), 0.52f); break;
                case 2: dc = with_alpha(col_primary(), 0.78f); break;
                case 3: dc = with_alpha(col_ok(), 0.86f); break;
                default: dc = with_alpha(col_ok(), 0.98f); break;
                }
                int dx = ox + col * cw + (cw - dot) / 2;
                int dy = oy + row * ch + (ch - dot) / 2;
                fill_round_rect(dst, dx, dy, dot, dot, dot / 2, dot / 2, dot / 2, dot / 2,
                                dc, PIXMAN_OP_OVER);
            }
        }
        break;
    }
    case MOD_VOLUME:
        draw_control_module(dst, MOD_VOLUME, r, c1, g_volume.valid, g_volume.muted, g_volume.pct);
        break;
    case MOD_BACKLIGHT:
        draw_control_module(dst, MOD_BACKLIGHT, r, c1, g_backlight.has, false, g_backlight.pct);
        break;
    case MOD_BATTERY:
        draw_metric_module(dst, r, g_battery.charging ? "Cargando" : "Batería",
                           g_battery.pct, c1, fg);
        break;
    default: break;
    }
}

/* ------------------------------------------------------------------ */
/* Wayland buffers & rendering                                        */
/* ------------------------------------------------------------------ */

static void buffer_release(void *data, struct wl_buffer *wl_buffer)
{
    (void)wl_buffer;
    Buffer *b = data;
    b->busy = false;
}

static const struct wl_buffer_listener buffer_listener = {
    .release = buffer_release,
};

static void buffer_free(Buffer *b)
{
    if (!b)
        return;
    if (b->wl)
        wl_buffer_destroy(b->wl);
    if (b->data && b->data != MAP_FAILED)
        munmap(b->data, b->size);
    free(b);
}

static void buffers_gc(void)
{
    Buffer **pp = &g_buffers;
    while (*pp) {
        Buffer *b = *pp;
        if (b->retired && !b->busy) {
            *pp = b->next;
            buffer_free(b);
        } else {
            pp = &b->next;
        }
    }
}

static void buffers_retire(void)
{
    for (Buffer *b = g_buffers; b; b = b->next) {
        b->retired = true;
        if (!b->busy) {
            /* will be freed below */
        }
    }
    Buffer **pp = &g_buffers;
    while (*pp) {
        Buffer *b = *pp;
        if (b->retired && !b->busy) {
            *pp = b->next;
            buffer_free(b);
        } else {
            pp = &b->next;
        }
    }
    g_bg_dirty = true;
}

static Buffer *buffer_get(int bw, int bh)
{
    int count = 0;
    Buffer *freeb = NULL;
    for (Buffer *b = g_buffers; b; b = b->next) {
        count++;
        if (b->retired || b->bw != bw || b->bh != bh)
            continue;
        if (!b->busy)
            freeb = b;
    }
    if (freeb)
        return freeb;
    if (count >= 4)
        return NULL; /* both busy, skip frame */

    Buffer *b = calloc(1, sizeof(*b));
    if (!b)
        return NULL;
    size_t stride = (size_t)bw * 4;
    b->size = stride * (size_t)bh;
    int fd = memfd_create("vitbar", MFD_CLOEXEC);
    if (fd < 0) {
        free(b);
        return NULL;
    }
    if (ftruncate(fd, (off_t)b->size) < 0) {
        close(fd);
        free(b);
        return NULL;
    }
    b->data = mmap(NULL, b->size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (b->data == MAP_FAILED) {
        close(fd);
        free(b);
        return NULL;
    }
    struct wl_shm_pool *pool = wl_shm_create_pool(g_shm, fd, (int)b->size);
    b->wl = wl_shm_pool_create_buffer(pool, 0, bw, bh, (int)stride, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
    if (!b->wl) {
        munmap(b->data, b->size);
        free(b);
        return NULL;
    }
    b->bw = bw;
    b->bh = bh;
    wl_buffer_add_listener(b->wl, &buffer_listener, b);
    b->next = g_buffers;
    g_buffers = b;
    return b;
}

static void draw_bar(void)
{
    if (!g_configured || g_bar_width <= 0 || g_bar_height <= 0)
        return;
    int S = g_bar_scale;
    int bw = g_bar_width * S;
    int bh = g_bar_height * S;
    if (compute_style_sig() != g_style_sig)
        g_bg_dirty = true;
    if (g_bg_dirty || !g_bg_cache || g_bg_w != bw || g_bg_h != bh)
        rebuild_bg();
    if (!g_bg_cache)
        return;

    Buffer *b = buffer_get(bw, bh);
    if (!b) {
        g_redraw = true;
        return;
    }
    pixman_image_t *frame = pixman_image_create_bits(PIXMAN_a8r8g8b8, bw, bh, b->data, bw * 4);
    if (!frame)
        return;
    pixman_image_composite32(PIXMAN_OP_SRC, g_bg_cache, NULL, frame, 0, 0, 0, 0, 0, 0, bw, bh);

    if (g_hover >= 0 && g_hover < MOD_COUNT && g_rects[g_hover].visible) {
        Rect *r = &g_rects[g_hover];
        fill_round_rect(frame, r->x * S, r->y * S, r->w * S, r->h * S,
                        r->rtl * S, r->rtr * S, r->rbr * S, r->rbl * S,
                        (Color){ 1, 1, 1, 0.07f }, PIXMAN_OP_OVER);
    }

    g_marquee_active = false;
    for (int id = 0; id < MOD_COUNT; id++) {
        if (!g_rects[id].visible)
            continue;
        draw_module_content(frame, (ModuleId)id, &g_rects[id]);
    }

    b->busy = true;
    wl_surface_attach(g_surface, b->wl, 0, 0);
    wl_surface_damage_buffer(g_surface, 0, 0, bw, bh);
    wl_surface_commit(g_surface);
    pixman_image_unref(frame);

    g_redraw = false;
}

/* ------------------------------------------------------------------ */
/* Actions                                                            */
/* ------------------------------------------------------------------ */

static void spawn_detached(const char *cmd)
{
    if (!cmd || !cmd[0])
        return;
    pid_t pid = fork();
    if (pid == 0) {
        setsid();
        int dn = open("/dev/null", O_RDWR);
        if (dn >= 0) {
            dup2(dn, STDIN_FILENO);
            dup2(dn, STDOUT_FILENO);
            dup2(dn, STDERR_FILENO);
        }
        execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
        _exit(127);
    }
}

static void run_action(int module, Action act)
{
    if (module < 0 || module >= MOD_COUNT)
        return;
    if (module == MOD_BACKLIGHT && (act == ACT_SCROLL_UP || act == ACT_SCROLL_DOWN)) {
        if (backlight_adjust(act == ACT_SCROLL_UP ? 5 : -5))
            return;
    }
    const char *cmd = g_cfg.cmd[module][act];
    if (!cmd[0]) {
        if (module == MOD_VOLUME) {
            Job *j = &g_jobs[JOB_VOLUME];
            j->next_run_ms = g_now_ms;
            job_spawn(JOB_VOLUME);
        }
        return;
    }
    spawn_detached(cmd);
    if (module == MOD_VOLUME) {
        Job *j = &g_jobs[JOB_VOLUME];
        if (!j->running) {
            j->next_run_ms = g_now_ms;
            job_spawn(JOB_VOLUME);
        } else {
            j->next_run_ms = g_now_ms + 150;
        }
    } else if (module == MOD_BACKLIGHT) {
        read_backlight();
        g_redraw = true;
    } else if (module == MOD_MUSIC) {
        g_jobs[JOB_MUSIC].next_run_ms = g_now_ms + 300;
    }
}

static int module_at(int lx, int ly)
{
    for (int id = 0; id < MOD_COUNT; id++) {
        Rect *r = &g_rects[id];
        if (!r->visible)
            continue;
        if (lx >= r->x && lx < r->x + r->w && ly >= r->y && ly < r->y + r->h)
            return id;
    }
    return -1;
}

/* ------------------------------------------------------------------ */
/* Wayland listeners                                                  */
/* ------------------------------------------------------------------ */

static void xdg_output_name(void *data, struct zxdg_output_v1 *xdg_output, const char *name)
{
    (void)xdg_output;
    Output *o = data;
    set_str(o->name, sizeof(o->name), name);
    if (g_bar_xdg_output && xdg_output == g_bar_xdg_output)
        set_str(g_bar_output_name, sizeof(g_bar_output_name), name);
}
static void xdg_output_logical_position(void *d, struct zxdg_output_v1 *x, int32_t px, int32_t py)
{ (void)d; (void)x; (void)px; (void)py; }
static void xdg_output_logical_size(void *d, struct zxdg_output_v1 *x, int32_t w, int32_t h)
{ (void)d; (void)x; (void)w; (void)h; }
static void xdg_output_done(void *d, struct zxdg_output_v1 *x) { (void)d; (void)x; }
static void xdg_output_description(void *d, struct zxdg_output_v1 *x, const char *desc)
{ (void)d; (void)x; (void)desc; }

static const struct zxdg_output_v1_listener xdg_output_listener = {
    .name = xdg_output_name,
    .description = xdg_output_description,
    .logical_position = xdg_output_logical_position,
    .logical_size = xdg_output_logical_size,
    .done = xdg_output_done,
};

static void output_geometry(void *d, struct wl_output *o, int32_t x, int32_t y,
                            int32_t pw, int32_t ph, int32_t subpixel,
                            const char *make, const char *model, int32_t transform)
{ (void)d; (void)o; (void)x; (void)y; (void)pw; (void)ph; (void)subpixel; (void)make; (void)model; (void)transform; }
static void output_mode(void *d, struct wl_output *o, uint32_t flags, int32_t w, int32_t h, int32_t refresh)
{ (void)d; (void)o; (void)flags; (void)w; (void)h; (void)refresh; }
static void output_done(void *d, struct wl_output *o) { (void)d; (void)o; }
static void output_scale(void *d, struct wl_output *o, int32_t factor)
{
    (void)o;
    Output *out = d;
    out->scale = factor > 0 ? factor : 1;
}
static void output_name(void *d, struct wl_output *o, const char *name)
{ (void)d; (void)o; (void)name; }
static void output_description(void *d, struct wl_output *o, const char *desc)
{ (void)d; (void)o; (void)desc; }

static const struct wl_output_listener output_listener = {
    .geometry = output_geometry,
    .mode = output_mode,
    .done = output_done,
    .scale = output_scale,
    .name = output_name,
    .description = output_description,
};

static void layer_surface_configure(void *data, struct zwlr_layer_surface_v1 *ls,
                                    uint32_t serial, uint32_t w, uint32_t h)
{
    (void)data;
    zwlr_layer_surface_v1_ack_configure(ls, serial);
    if (w == 0)
        w = (uint32_t)g_cfg.width;
    if (g_configured && (int)w == g_bar_width && (int)h == g_bar_height)
        return;
    g_bar_width = (int)w;
    g_bar_height = (int)h;
    g_configured = true;
    buffers_retire();
    g_bg_dirty = true;
    g_redraw = true;
}

static void layer_surface_closed(void *data, struct zwlr_layer_surface_v1 *ls)
{
    (void)data;
    (void)ls;
    g_quit = 1;
}

static const struct zwlr_layer_surface_v1_listener layer_surface_listener = {
    .configure = layer_surface_configure,
    .closed = layer_surface_closed,
};

static void ensure_cursor_theme(void)
{
    if (g_cursor_theme)
        return;
    int scale = g_bar_scale > 1 ? g_bar_scale : 1;
    const char *theme = getenv("XCURSOR_THEME");
    g_cursor_theme = wl_cursor_theme_load(theme && theme[0] ? theme : "Adwaita", 24 * scale, g_shm);
    if (!g_cursor_theme)
        g_cursor_theme = wl_cursor_theme_load(NULL, 24 * scale, g_shm);
    if (!g_cursor_theme)
        return;
    g_cursor_surface = wl_compositor_create_surface(g_compositor);
    if (g_cursor_surface && scale > 1)
        wl_surface_set_buffer_scale(g_cursor_surface, scale);
}

static void set_cursor_shape(const char *name, uint32_t serial)
{
    if (!g_pointer || !serial)
        return;
    ensure_cursor_theme();
    if (!g_cursor_theme || !g_cursor_surface)
        return;
    struct wl_cursor *cur = wl_cursor_theme_get_cursor(g_cursor_theme, name);
    if (!cur || cur->image_count == 0)
        cur = wl_cursor_theme_get_cursor(g_cursor_theme, "left_ptr");
    if (!cur || cur->image_count == 0)
        return;
    struct wl_cursor_image *img = cur->images[0];
    int scale = g_bar_scale > 1 ? g_bar_scale : 1;
    wl_pointer_set_cursor(g_pointer, serial, g_cursor_surface,
                          img->hotspot_x / scale, img->hotspot_y / scale);
    wl_surface_attach(g_cursor_surface, wl_cursor_image_get_buffer(img), 0, 0);
    wl_surface_damage_buffer(g_cursor_surface, 0, 0, img->width, img->height);
    wl_surface_commit(g_cursor_surface);
}

static void pointer_enter(void *data, struct wl_pointer *p, uint32_t serial,
                          struct wl_surface *surface, wl_fixed_t sx, wl_fixed_t sy)
{
    (void)data; (void)p; (void)surface;
    g_pointer_enter_serial = serial;
    int lx = wl_fixed_to_int(sx), ly = wl_fixed_to_int(sy);
    int h = module_at(lx, ly);
    int part = h >= 0 ? module_part((ModuleId)h, lx, ly) : 0;
    if (h != g_hover || part != g_hover_part) {
        g_hover = h;
        g_hover_part = part;
        g_redraw = true;
    }
    set_cursor_shape(h >= 0 ? "pointer" : "left_ptr", serial);
}
static void pointer_leave(void *data, struct wl_pointer *p, uint32_t serial,
                          struct wl_surface *surface)
{
    (void)data; (void)p; (void)serial; (void)surface;
    if (g_hover != -1 || g_hover_part != 0) {
        g_hover = -1;
        g_hover_part = 0;
        g_redraw = true;
    }
}
static void pointer_motion(void *data, struct wl_pointer *p, uint32_t time,
                           wl_fixed_t sx, wl_fixed_t sy)
{
    (void)data; (void)p; (void)time;
    int lx = wl_fixed_to_int(sx);
    int ly = wl_fixed_to_int(sy);
    int h = module_at(lx, ly);
    int part = h >= 0 ? module_part((ModuleId)h, lx, ly) : 0;
    if (h != g_hover || part != g_hover_part) {
        g_hover = h;
        g_hover_part = part;
        g_redraw = true;
        set_cursor_shape(h >= 0 ? "pointer" : "left_ptr", g_pointer_enter_serial);
    }
}
static void pointer_button(void *data, struct wl_pointer *p, uint32_t serial,
                           uint32_t time, uint32_t button, uint32_t state)
{
    (void)data; (void)p; (void)serial; (void)time;
    if (state != WL_POINTER_BUTTON_STATE_PRESSED)
        return;
    if (g_hover < 0)
        return;
    if (button == BTN_LEFT) {
        if (g_hover == MOD_CLOCK && g_hover_part != 0)
            run_action(g_hover, g_hover_part < 0 ? ACT_RIGHT : ACT_CLICK);
        else if ((g_hover == MOD_VOLUME || g_hover == MOD_BACKLIGHT) && g_hover_part != 0)
            run_action(g_hover, g_hover_part < 0 ? ACT_SCROLL_DOWN : ACT_SCROLL_UP);
        else
            run_action(g_hover, ACT_CLICK);
    } else if (button == BTN_RIGHT) {
        run_action(g_hover, ACT_RIGHT);
    }
}
static void pointer_axis(void *data, struct wl_pointer *p, uint32_t time,
                         uint32_t axis, wl_fixed_t value)
{
    (void)data; (void)p; (void)time; (void)axis; (void)value;
}
static void pointer_frame(void *data, struct wl_pointer *p) { (void)data; (void)p; }
static void pointer_axis_source(void *data, struct wl_pointer *p, uint32_t s)
{ (void)data; (void)p; (void)s; }
static void pointer_axis_stop(void *data, struct wl_pointer *p, uint32_t t, uint32_t a)
{ (void)data; (void)p; (void)t; (void)a; }
static void pointer_axis_discrete(void *data, struct wl_pointer *p, uint32_t axis, int32_t discrete)
{
    (void)data; (void)p;
    if (axis != WL_POINTER_AXIS_VERTICAL_SCROLL || discrete == 0 || g_hover < 0)
        return;
    if (discrete < 0)
        run_action(g_hover, ACT_SCROLL_UP);
    else
        run_action(g_hover, ACT_SCROLL_DOWN);
}
static void pointer_axis_value120(void *data, struct wl_pointer *p, uint32_t axis, int32_t value)
{
    (void)data; (void)p;
    if (axis != WL_POINTER_AXIS_VERTICAL_SCROLL || value == 0 || g_hover < 0)
        return;
    if (value > 0)
        run_action(g_hover, ACT_SCROLL_UP);
    else
        run_action(g_hover, ACT_SCROLL_DOWN);
}

static const struct wl_pointer_listener pointer_listener = {
    .enter = pointer_enter,
    .leave = pointer_leave,
    .motion = pointer_motion,
    .button = pointer_button,
    .axis = pointer_axis,
    .frame = pointer_frame,
    .axis_source = pointer_axis_source,
    .axis_stop = pointer_axis_stop,
    .axis_discrete = pointer_axis_discrete,
    .axis_value120 = pointer_axis_value120,
};

static void seat_capabilities(void *data, struct wl_seat *seat, uint32_t caps)
{
    (void)data;
    bool has_pointer = (caps & WL_SEAT_CAPABILITY_POINTER) != 0;
    if (has_pointer && !g_pointer) {
        g_pointer = wl_seat_get_pointer(seat);
        wl_pointer_add_listener(g_pointer, &pointer_listener, NULL);
    } else if (!has_pointer && g_pointer) {
        wl_pointer_destroy(g_pointer);
        g_pointer = NULL;
    }
}
static void seat_name(void *data, struct wl_seat *seat, const char *name)
{ (void)data; (void)seat; (void)name; }

static const struct wl_seat_listener seat_listener = {
    .capabilities = seat_capabilities,
    .name = seat_name,
};

static void registry_global(void *data, struct wl_registry *reg, uint32_t name,
                            const char *iface, uint32_t version)
{
    (void)data;
    if (!strcmp(iface, wl_compositor_interface.name)) {
        g_compositor = wl_registry_bind(reg, name, &wl_compositor_interface, CLAMP(version, 1, 4));
    } else if (!strcmp(iface, wl_shm_interface.name)) {
        g_shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
    } else if (!strcmp(iface, zwlr_layer_shell_v1_interface.name)) {
        g_layer_shell = wl_registry_bind(reg, name, &zwlr_layer_shell_v1_interface, CLAMP(version, 1, 4));
    } else if (!strcmp(iface, zxdg_output_manager_v1_interface.name)) {
        g_output_manager = wl_registry_bind(reg, name, &zxdg_output_manager_v1_interface, CLAMP(version, 1, 3));
    } else if (!strcmp(iface, wl_seat_interface.name)) {
        if (!g_seat) {
            g_seat = wl_registry_bind(reg, name, &wl_seat_interface, CLAMP(version, 1, 7));
            wl_seat_add_listener(g_seat, &seat_listener, NULL);
        }
    } else if (!strcmp(iface, wl_output_interface.name)) {
        if (g_output_count < (int)(sizeof(g_outputs) / sizeof(g_outputs[0]))) {
            Output *o = &g_outputs[g_output_count++];
            memset(o, 0, sizeof(*o));
            o->global_name = name;
            o->scale = 1;
            o->output = wl_registry_bind(reg, name, &wl_output_interface, CLAMP(version, 1, 2));
            wl_output_add_listener(o->output, &output_listener, o);
        }
    }
}

static void registry_global_remove(void *data, struct wl_registry *reg, uint32_t name)
{
    (void)data; (void)reg; (void)name;
}

static const struct wl_registry_listener registry_listener = {
    .global = registry_global,
    .global_remove = registry_global_remove,
};

static struct wl_output *pick_output(Output **out)
{
    const char *want = g_output_override[0] ? g_output_override : g_cfg.output;
    if (want[0]) {
        for (int i = 0; i < g_output_count; i++) {
            if (!strcmp(g_outputs[i].name, want)) {
                *out = &g_outputs[i];
                return g_outputs[i].output;
            }
        }
    }
    if (g_output_count > 0) {
        *out = &g_outputs[0];
        return g_outputs[0].output;
    }
    *out = NULL;
    return NULL;
}

static void create_bar_surface(struct wl_output *output)
{
    g_bar_output = output;
    g_bar_scale = 1;
    for (int i = 0; i < g_output_count; i++) {
        if (g_outputs[i].output == output && g_outputs[i].scale > 1)
            g_bar_scale = g_outputs[i].scale;
    }
    g_surface = wl_compositor_create_surface(g_compositor);
    g_layer_surface = zwlr_layer_shell_v1_get_layer_surface(
        g_layer_shell, g_surface, output, ZWLR_LAYER_SHELL_V1_LAYER_TOP, "vitbar");
    zwlr_layer_surface_v1_add_listener(g_layer_surface, &layer_surface_listener, NULL);
    zwlr_layer_surface_v1_set_size(g_layer_surface, (uint32_t)g_cfg.width, 0);
    zwlr_layer_surface_v1_set_anchor(g_layer_surface,
        ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP | ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT);
    zwlr_layer_surface_v1_set_margin(g_layer_surface,
        (int32_t)g_cfg.margin_top, (int32_t)g_cfg.margin_right,
        (int32_t)g_cfg.margin_bottom, (int32_t)g_cfg.margin_left);
    uint32_t zone = 0;
    if (g_cfg.reserve_space)
        zone = (uint32_t)g_cfg.width;
    zwlr_layer_surface_v1_set_exclusive_zone(g_layer_surface, (int32_t)zone);
    zwlr_layer_surface_v1_set_keyboard_interactivity(g_layer_surface,
        ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);
    wl_surface_commit(g_surface);
}

/* ------------------------------------------------------------------ */
/* Init / reload                                                      */
/* ------------------------------------------------------------------ */

static void init_metrics(void)
{
    read_cpu();
    read_ram();
    read_net(false);
    init_backlight();
    read_backlight();
    init_battery();
    read_battery();
    g_cava.nbars = CLAMP(g_cfg.cava_bars, 1, MAX_CAVA_BARS);
    for (int i = 0; i < JOB_COUNT; i++) {
        g_jobs[i].fd = -1;
        g_jobs[i].pid = -1;
        g_jobs[i].next_run_ms = 0;
    }
    g_jobs[JOB_UPDATES].next_run_ms = 1000;
    g_cava.fd = -1;
    g_cava.pid = -1;
    g_cava.next_spawn_ms = 0;
}

static void bar_hide(void)
{
    if (g_hidden)
        return;
    g_hidden = true;
    if (g_layer_surface) {
        zwlr_layer_surface_v1_destroy(g_layer_surface);
        g_layer_surface = NULL;
    }
    if (g_surface) {
        wl_surface_destroy(g_surface);
        g_surface = NULL;
    }
    g_configured = false;
    g_hover = -1;
    g_hover_part = 0;
    buffers_retire();
    if (g_display)
        wl_display_flush(g_display);
}

static void bar_show(void)
{
    if (!g_hidden)
        return;
    g_hidden = false;
    g_configured = false;
    if (g_bar_output)
        create_bar_surface(g_bar_output);
}

static void reload_config(void)
{
    config_load(&g_cfg, g_config_path);
    if (g_output_override[0])
        set_str(g_cfg.output, sizeof(g_cfg.output), g_output_override);
    update_availability();
    fonts_reload();
    g_bg_dirty = true;
    g_redraw = true;
    g_last_minute = -1;
    g_style_sig = -1;
    for (int i = 0; i < JOB_COUNT; i++)
        g_jobs[i].next_run_ms = g_now_ms + 200;
    if (g_cava.running && g_cava.pid > 0) {
        kill(-g_cava.pid, SIGTERM);
        kill(g_cava.pid, SIGTERM);
        if (g_cava.fd >= 0)
            close(g_cava.fd);
        g_cava.fd = -1;
        g_cava.running = false;
        g_cava.next_spawn_ms = g_now_ms;
    }
}

static void signal_handler(int sig)
{
    if (sig == SIGHUP)
        g_reload = 1;
    else if (sig == SIGUSR1)
        g_toggle = 1;
    else
        g_quit = 1;
}

static void usage(const char *argv0)
{
    fprintf(stderr,
        "usage: %s [OPTIONS]\n"
        "  -c CONFIG   path to config file (default ~/.config/vitbar/config)\n"
        "  -o OUTPUT   output name (overrides config)\n"
        "  -v          version\n"
        "  -h          this help\n",
        argv0);
}

static void resolve_default_paths(void)
{
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    char base[400];
    if (xdg && xdg[0])
        snprintf(base, sizeof(base), "%s", xdg);
    else
        snprintf(base, sizeof(base), "%s/.config", home ? home : ".");
    snprintf(g_config_path, sizeof(g_config_path), "%s/vitbar/config", base);
    snprintf(g_cava_config_path, sizeof(g_cava_config_path), "%s/vitbar/cava.conf", base);
}

static void cleanup(void)
{
    if (g_cava.running && g_cava.pid > 0) {
        kill(-g_cava.pid, SIGTERM);
        kill(g_cava.pid, SIGTERM);
        if (g_cava.fd >= 0)
            close(g_cava.fd);
    }
    for (int i = 0; i < JOB_COUNT; i++) {
        if (g_jobs[i].running && g_jobs[i].pid > 0) {
            kill(g_jobs[i].pid, SIGTERM);
            if (g_jobs[i].fd >= 0)
                close(g_jobs[i].fd);
        }
    }
    Buffer *b = g_buffers;
    while (b) {
        Buffer *next = b->next;
        buffer_free(b);
        b = next;
    }
    g_buffers = NULL;
    if (g_cava.running && g_cava.pid > 0) {
        kill(-g_cava.pid, SIGKILL);
        kill(g_cava.pid, SIGKILL);
    }
    if (g_bg_cache) {
        pixman_image_unref(g_bg_cache);
        g_bg_cache = NULL;
    }
    if (g_font_small) fcft_destroy(g_font_small);
    if (g_font_med) fcft_destroy(g_font_med);
    if (g_font_big) fcft_destroy(g_font_big);
    if (g_font_tiny) fcft_destroy(g_font_tiny);
    if (g_layer_surface) zwlr_layer_surface_v1_destroy(g_layer_surface);
    if (g_surface) wl_surface_destroy(g_surface);
    if (g_pointer) wl_pointer_destroy(g_pointer);
    if (g_cursor_surface) wl_surface_destroy(g_cursor_surface);
    if (g_cursor_theme) wl_cursor_theme_destroy(g_cursor_theme);
    if (g_seat) wl_seat_destroy(g_seat);
    for (int i = 0; i < g_output_count; i++) {
        if (g_outputs[i].xdg_output)
            zxdg_output_v1_destroy(g_outputs[i].xdg_output);
        if (g_outputs[i].output)
            wl_output_destroy(g_outputs[i].output);
    }
    if (g_output_manager) zxdg_output_manager_v1_destroy(g_output_manager);
    if (g_layer_shell) zwlr_layer_shell_v1_destroy(g_layer_shell);
    if (g_shm) wl_shm_destroy(g_shm);
    if (g_compositor) wl_compositor_destroy(g_compositor);
    if (g_display) wl_display_disconnect(g_display);
    fcft_fini();
}

/* ------------------------------------------------------------------ */
/* Main loop                                                          */
/* ------------------------------------------------------------------ */

int main(int argc, char **argv)
{
    resolve_default_paths();
    config_load(&g_cfg, g_config_path);

    int opt;
    while ((opt = getopt(argc, argv, "c:o:vh")) != -1) {
        switch (opt) {
        case 'c':
            set_str(g_config_path, sizeof(g_config_path), optarg);
            config_load(&g_cfg, g_config_path);
            break;
        case 'o':
            set_str(g_output_override, sizeof(g_output_override), optarg);
            set_str(g_cfg.output, sizeof(g_cfg.output), optarg);
            break;
        case 'v':
            fprintf(stderr, "vitbar %s\n", VERSION);
            return 0;
        case 'h':
            usage(argv[0]);
            return 0;
        default:
            usage(argv[0]);
            return 1;
        }
    }

    setlocale(LC_ALL, "");
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGHUP, signal_handler);
    signal(SIGUSR1, signal_handler);
    signal(SIGCHLD, SIG_IGN);
    signal(SIGPIPE, SIG_IGN);

    if (!fcft_init(FCFT_LOG_COLORIZE_AUTO, false, FCFT_LOG_CLASS_ERROR)) {
        fprintf(stderr, "vitbar: fcft_init failed\n");
        return 1;
    }

    g_display = wl_display_connect(NULL);
    if (!g_display) {
        fprintf(stderr, "vitbar: cannot connect to Wayland display\n");
        return 1;
    }
    struct wl_registry *registry = wl_display_get_registry(g_display);
    wl_registry_add_listener(registry, &registry_listener, NULL);
    wl_display_roundtrip(g_display);

    if (!g_compositor || !g_shm || !g_layer_shell) {
        fprintf(stderr, "vitbar: compositor missing wl_shm/layer-shell\n");
        return 1;
    }
    if (g_output_count == 0) {
        fprintf(stderr, "vitbar: no outputs found\n");
        return 1;
    }
    if (g_output_manager) {
        for (int i = 0; i < g_output_count; i++) {
            Output *o = &g_outputs[i];
            o->xdg_output = zxdg_output_manager_v1_get_xdg_output(g_output_manager, o->output);
            zxdg_output_v1_add_listener(o->xdg_output, &xdg_output_listener, o);
        }
        wl_display_roundtrip(g_display);
    }

    Output *out = NULL;
    struct wl_output *wl_out = pick_output(&out);
    if (!wl_out) {
        fprintf(stderr, "vitbar: no usable output\n");
        return 1;
    }

    init_metrics();
    update_availability();
    fonts_reload();

    create_bar_surface(wl_out);
    /* extra roundtrip so configure and output scale arrive */
    wl_display_roundtrip(g_display);

    g_now_ms = mono_ms();
    g_next_tick_ms = g_now_ms;

    wl_registry_destroy(registry);

    int wl_fd = wl_display_get_fd(g_display);
    while (!g_quit) {
        if (g_toggle) {
            g_toggle = 0;
            if (g_hidden)
                bar_show();
            else
                bar_hide();
        }
        if (g_reload) {
            g_reload = 0;
            reload_config();
        }
        g_now_ms = mono_ms();
        if (g_now_ms >= g_next_tick_ms) {
            g_next_tick_ms = g_now_ms + 1000;
            read_cpu();
            read_ram();
            read_net(true);
            read_backlight();
            read_battery();
            jobs_poll_tick();

            if (!g_cava.running && g_now_ms >= g_cava.next_spawn_ms && g_cfg.cava_cmd[0])
                cava_spawn();

            /* move cava toward zero when there is no fresh audio */
            if (g_now_ms - g_cava.last_data_ms > 3500) {
                bool any = false;
                for (int i = 0; i < g_cava.nbars; i++) {
                    if (g_cava.target[i] != 0) {
                        g_cava.target[i] = 0;
                        any = true;
                    }
                }
                if (any)
                    g_anim_active = true;
            }

            int sig = compute_style_sig();
            if (sig != g_style_sig)
                g_bg_dirty = true;

            time_t t = time(NULL);
            struct tm tmv;
            localtime_r(&t, &tmv);
            if (tmv.tm_min != g_last_minute) {
                g_last_minute = tmv.tm_min;
                g_redraw = true;
            }
            if (g_rects[MOD_CPU].visible || g_rects[MOD_RAM].visible ||
                g_rects[MOD_NET].visible || g_rects[MOD_BACKLIGHT].visible ||
                g_rects[MOD_BATTERY].visible)
                g_redraw = true;
        }
        if (g_anim_active && g_now_ms >= g_next_anim_ms) {
            g_next_anim_ms = g_now_ms + 33;
            cava_animation_tick();
        }
        if (g_marquee_active && g_now_ms >= g_next_marquee_ms) {
            g_redraw = true;
            g_next_marquee_ms = g_now_ms + 50;
        }

        struct pollfd fds[2 + JOB_COUNT];
        int nfds = 0;
        fds[nfds].fd = wl_fd;
        fds[nfds].events = POLLIN;
        nfds++;
        if (g_cava.running && g_cava.fd >= 0) {
            fds[nfds].fd = g_cava.fd;
            fds[nfds].events = POLLIN;
            nfds++;
        }
        for (int i = 0; i < JOB_COUNT; i++) {
            if (g_jobs[i].running && g_jobs[i].fd >= 0) {
                fds[nfds].fd = g_jobs[i].fd;
                fds[nfds].events = POLLIN;
                nfds++;
            }
        }

        int timeout = (int)(g_next_tick_ms - g_now_ms);
        if (timeout < 0)
            timeout = 0;
        if (g_anim_active) {
            int t2 = (int)(g_next_anim_ms - g_now_ms);
            if (t2 < timeout)
                timeout = t2 < 0 ? 0 : t2;
        }
        if (g_marquee_active) {
            int t3 = (int)(g_next_marquee_ms - g_now_ms);
            if (t3 < timeout)
                timeout = t3 < 0 ? 0 : t3;
        }

        while (wl_display_prepare_read(g_display) != 0)
            wl_display_dispatch_pending(g_display);
        wl_display_flush(g_display);

        int pr = poll(fds, (nfds_t)nfds, timeout);
        if (pr < 0) {
            wl_display_cancel_read(g_display);
            if (errno == EINTR)
                continue;
            break;
        }
        if (fds[0].revents & POLLIN) {
            wl_display_read_events(g_display);
        } else {
            wl_display_cancel_read(g_display);
        }
        wl_display_dispatch_pending(g_display);
        buffers_gc();

        int idx = 1;
        if (g_cava.running && g_cava.fd >= 0) {
            if (idx < nfds && (fds[idx].revents & (POLLIN | POLLHUP | POLLERR)))
                cava_read();
            idx++;
        }
        for (int i = 0; i < JOB_COUNT; i++) {
            if (g_jobs[i].running && g_jobs[i].fd >= 0) {
                if (idx < nfds && (fds[idx].revents & (POLLIN | POLLHUP | POLLERR)))
                    job_read((JobId)i);
                idx++;
            }
        }

        sync_availability();

        /* process any pending redraw requests */
        wl_display_dispatch_pending(g_display);
        if (g_redraw && g_configured)
            draw_bar();
    }

    cleanup();
    return 0;
}
