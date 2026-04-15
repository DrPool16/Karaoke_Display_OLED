/*
 * karaoke.c — Coqueta · Fuerza Regida & Grupo Frontera
 *
 * Cambios vs versión anterior:
 *  - Timing ABSOLUTO basado en onsets reales del audio (librosa)
 *  - Letra CORRECTA de la canción
 *  - SHOW_WORDS: palabras aparecen al ritmo exacto de la canción
 *  - SHOW_INSTANT: aparece todo de golpe (frases "punch")
 *  - Variedad: 1, 2 ó 3 renglones según la frase
 *  - Centrado vertical automático
 */

#include "karaoke.h"
#include "sh1106.h"
#include "font_custom.h"
#include "esp_timer.h"
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

/* ── Layout ──────────────────────────────────────────────── */
#define TEXT_AREA_W  92
#define FACE_X       96
#define FACE_W       32
#define LINE_H       (FONT_H + 2)
#define MAX_LINES    3

/* ── Modos de aparición ──────────────────────────────────── */
#define SHOW_INSTANT 0   /* todo de golpe en el beat */
#define SHOW_WORDS   1   /* palabra por palabra */

/* ── Cue ─────────────────────────────────────────────────── */
typedef struct {
    uint32_t    show_ms;
    uint8_t     mode;
    uint16_t    word_ms;
    const char *lines[MAX_LINES];
} LyricCue;

/* ══════════════════════════════════════════════════════════
   LETRA — Coqueta · Fuerza Regida & Grupo Frontera
   Tiempos en ms derivados del análisis onset de la pista.
   Máx ~10 chars visuales por línea (92px @ 9px/char).
   ══════════════════════════════════════════════════════════ */
static const LyricCue cues[] = {

    /* — INTRO SPOKEN — */
    /* onset 0 = 348 ms */
    {  348, SHOW_WORDS,  250, {"Otra más",  "de las",    "cumbias"   } },
    /* "originales" — punchline solo en pantalla */
    { 1455, SHOW_INSTANT,  0, {"originales", NULL,        NULL        } },

    /* onset 8 = 1718 ms */
    { 1950, SHOW_WORDS,  220, {"Sus compas","de Fuerza", "Regida"    } },
    /* onset 14 = 2716 ms */
    { 3100, SHOW_WORDS,  340, {"y Grupo",   "Frontera",   NULL        } },

    /* onset 22 = 4504 ms */
    { 5100, SHOW_WORDS,  300, {"Vuélvale",  "a marcar,",  NULL        } },
    { 6000, SHOW_INSTANT,  0, {"Compa",     "Carlos",NULL        } },

    /* — VERSO — */
    /* onset 27 = 5758 ms */
    { 5758+4000, SHOW_WORDS,  200, {"Pensando",  "y viendo",   NULL        } },
    /* onset 34 = 6849 ms — "las estrellas" juntas */
    { 6849+3900, SHOW_INSTANT,  0, {"las",       "estrellas,", NULL        } },
    /* onset 41 = 8057 ms — "pregunté" solo, suspenso */
    { 8057+3000, SHOW_INSTANT,  0, {"pregunté",  NULL,         NULL        } },

    /* onset 43 = 9566 ms */
    { 9566+2500, SHOW_INSTANT,  0, {"Si en",     "algún",     "lugar esto"} },
    /* onset 48 = 10588 ms */
    {10588+2500, SHOW_WORDS,  260, {"se estaría","repitiendo", NULL        } },

    /* onset 61 = 12794 ms */
    {12794+2600, SHOW_INSTANT,  0, {"Si es que", "en otro",   "mundo" } },
    /* onset 65 = 13885 ms */
    {13885+2650, SHOW_WORDS,  220, {"tal vez",   "nos ganó",   "el Deseo"     } },

    /* onset 78 = 16393 ms */
    {16393+1800, SHOW_WORDS,  300, {"O si solo", "fuimos un", "error del" } },
    /* onset 86 = 18390 ms — "universo" solo, contundente */
    {18390+1800, SHOW_INSTANT,  0, {"universo",  NULL,         NULL        } },

    /* — GAP INSTRUMENTAL ~19-21 s — sólo carita — */

    /* — CORO — */
    /* onset 94 = 21083 ms */
    {21083+600, SHOW_WORDS,  460, {"Baby,",     "bésame",     NULL        } },

    /* onset 100 = 22244 ms */
    {22244+1100, SHOW_WORDS,  240, {"Quiero que","vuelvas a", "mis brazos"} },
    /* onset 103 = 23893 ms */
    {23893+1300, SHOW_WORDS,  450, {"pa",        "sentirnos", "eternos"   } },

    /* onset 115 = 26261 ms — 2 renglones */
    {26261+500, SHOW_WORDS,  320, {"Como la",   "última vez", NULL        } },

    /* onset 131 = 29303 ms */
    {29303+500, SHOW_WORDS,  300, {"Quiero",    "confesarte","te extraño" } },
    /* onset 136 = 30394 ms */
    {30394+500, SHOW_WORDS,  355, {"como un",   "loco te",   "pienso"    } },

    /* onset 144 = 31950 ms */
    {31950+1100, SHOW_WORDS,  270, {"Yo sé",     "que tú",    "también"   } },

    /* onset 149 = 33018 ms */
    {33018+2300, SHOW_WORDS,  205, {"Porfa, ma,","ya vuelve", "conmigo,"  } },
    /* onset 155 = 33994 ms */
    {33994+2800, SHOW_WORDS,  220, {"pero no",   "como",      "amigos"    } },

    /* — GAP INSTRUMENTAL ~35-38 s — */

    /* — CORO REPEAT — */
    /* onset 171 = 38057 ms */
    {38057+1000, SHOW_WORDS,  400, {"Como la",   "última vez", NULL        } },

    /* onset 181 = 39520 ms */
    {39520+2500, SHOW_WORDS,  280, {"Quiero",    "confesarte","te extraño" } },
    /* onset 186 = 40472 ms */
    {40472+2500, SHOW_WORDS,  350, {"como un",   "loco te",   "pienso"    } },

    /* onset 189 = 41795 ms */
    {41795+2500, SHOW_WORDS,  370, {"Yo sé",     "que tú",    "también"   } },

    /* — SENTINEL — */
    {44100+2500, SHOW_INSTANT,  0, {NULL,         NULL,         NULL        } },
};

#define N_CUES ((int)(sizeof(cues) / sizeof(cues[0])))

/* ── Tiempo absoluto desde inicio de tarea ───────────────── */
static int64_t g_start_us = 0;

static inline uint32_t now_ms(void) {
    return (uint32_t)((esp_timer_get_time() - g_start_us) / 1000LL);
}

/* ── UTF-8 mínimo (local) ───────────────────────────────── */
static int utf8_adv(const char *s, int *cp) {
    uint8_t c = (uint8_t)*s;
    if (!c) return 0;
    if (c < 0x80)           { *cp = c; return 1; }
    if ((c & 0xE0) == 0xC0) { *cp = ((c & 0x1F) << 6) | ((uint8_t)s[1] & 0x3F); return 2; }
    if ((c & 0xF0) == 0xE0) { *cp = ((c & 0x0F) << 12) | (((uint8_t)s[1] & 0x3F) << 6) | ((uint8_t)s[2] & 0x3F); return 3; }
    *cp = '?'; return 1;
}

static int count_words(const char *s) {
    if (!s || !*s) return 0;
    int words = 0, cp, adv;
    bool in_word = false;
    while (*s) {
        adv = utf8_adv(s, &cp);
        if (!adv) break;
        if (cp == ' ') { if (in_word) words++; in_word = false; }
        else             { in_word = true; }
        s += adv;
    }
    if (in_word) words++;
    return words;
}

/*
 * Cuántos codepoints necesita font_draw_string para mostrar
 * exactamente n palabras. Retorna número grande si n >= total.
 */
static int chars_for_n_words(const char *s, int n) {
    if (!s || n <= 0) return 0;
    int words = 0, chars = 0, cp, adv;
    bool in_word = false;
    while (*s) {
        adv = utf8_adv(s, &cp);
        if (!adv) break;
        if (cp == ' ') {
            if (in_word) {
                words++;
                chars++; /* contar el espacio también */
                if (words >= n) return chars;
                in_word = false;
                s += adv;
                continue;
            }
            in_word = false;
        } else {
            in_word = true;
        }
        chars++;
        s += adv;
    }
    return chars + 9999; /* mostrar todo */
}

static int cue_word_count(const LyricCue *cue) {
    int t = 0;
    for (int i = 0; i < MAX_LINES; i++)
        if (cue->lines[i]) t += count_words(cue->lines[i]);
    return t;
}

/*
 * Dibuja 'visible_words' palabras del cue, centrado verticalmente.
 */
static void render_cue(const LyricCue *cue, int visible_words) {
    /* Contar líneas activas */
    int n_lines = 0;
    for (int i = 0; i < MAX_LINES; i++)
        if (cue->lines[i]) n_lines++;
    if (n_lines == 0) return;

    /* Centrado vertical */
    int total_h = n_lines * LINE_H;
    int y0 = (OLED_HEIGHT - total_h) / 2;
    if (y0 < 3) y0 = 3;

    int remaining  = visible_words;
    int drawn_line = 0;

    for (int li = 0; li < MAX_LINES; li++) {
        if (!cue->lines[li]) continue;
        int wc     = count_words(cue->lines[li]);
        int show_w = (remaining >= wc) ? wc : remaining;
        remaining -= show_w;
        if (show_w > 0) {
            int chars = chars_for_n_words(cue->lines[li], show_w);
            font_draw_string(cue->lines[li], 2, y0 + drawn_line * LINE_H,
                             TEXT_AREA_W, chars);
        }
        drawn_line++;
    }
}

/* ── Separador vertical punteado ─────────────────────────── */
/*
static void draw_divider(void) {
    for (int y = 5; y < 59; y += 3) {
        sh1106_draw_pixel(93, y,     0);
        sh1106_draw_pixel(93, y + 1, 0);
    }
}
*/
/* ══════════════════════════════════════════════════════════
   ANIMACIÓN CARITA
   ══════════════════════════════════════════════════════════ */

static void face_circle_outline(int cx, int cy, int r) {
    int x = 0, y = r, d = 3 - 2 * r;
    while (y >= x) {
        sh1106_draw_pixel(FACE_X + cx + x, cy + y, 0);
        sh1106_draw_pixel(FACE_X + cx - x, cy + y, 0);
        sh1106_draw_pixel(FACE_X + cx + x, cy - y, 0);
        sh1106_draw_pixel(FACE_X + cx - x, cy - y, 0);
        sh1106_draw_pixel(FACE_X + cx + y, cy + x, 0);
        sh1106_draw_pixel(FACE_X + cx - y, cy + x, 0);
        sh1106_draw_pixel(FACE_X + cx + y, cy - x, 0);
        sh1106_draw_pixel(FACE_X + cx - y, cy - x, 0);
        if (d < 0) d += 4 * x + 6;
        else { d += 4 * (x - y) + 10; y--; }
        x++;
    }
}

static void face_filled_circle(int cx, int cy, int r) {
    for (int dy = -r; dy <= r; dy++) {
        int dx_max = 0;
        while ((dx_max + 1) * (dx_max + 1) + dy * dy <= r * r) dx_max++;
        for (int dx = -dx_max; dx <= dx_max; dx++)
            sh1106_draw_pixel(FACE_X + cx + dx, cy + dy, 0);
    }
}

static void face_mouth(int cx, int cy, int open) {
    int fx = FACE_X + cx;
    switch (open) {
        case 0: /* cerrada — sonrisa suave */
            for (int dx = -6; dx <= 6; dx++) {
                int dy = (dx * dx) / 18;
                sh1106_draw_pixel(fx + dx, cy + dy,     0);
                sh1106_draw_pixel(fx + dx, cy + dy + 1, 0);
            }
            break;
        case 1: /* semiabierta */
            for (int dx = -4; dx <= 4; dx++) {
                sh1106_draw_pixel(fx + dx, cy,     0);
                sh1106_draw_pixel(fx + dx, cy + 3, 0);
            }
            sh1106_draw_pixel(fx - 4, cy + 1, 0);
            sh1106_draw_pixel(fx - 4, cy + 2, 0);
            sh1106_draw_pixel(fx + 4, cy + 1, 0);
            sh1106_draw_pixel(fx + 4, cy + 2, 0);
            break;
        case 2: /* abierta */
            for (int dx = -5; dx <= 5; dx++) {
                sh1106_draw_pixel(fx + dx, cy,     0);
                sh1106_draw_pixel(fx + dx, cy + 5, 0);
            }
            for (int dy = 1; dy <= 4; dy++) {
                sh1106_draw_pixel(fx - 5, cy + dy, 0);
                sh1106_draw_pixel(fx + 5, cy + dy, 0);
            }
            for (int dx = -3; dx <= 3; dx++) {
                sh1106_draw_pixel(fx + dx, cy + 2, 0);
                sh1106_draw_pixel(fx + dx, cy + 3, 0);
            }
            break;
        case 3: /* muy abierta — canto fuerte */
            for (int dx = -6; dx <= 6; dx++) {
                sh1106_draw_pixel(fx + dx, cy - 1, 0);
                sh1106_draw_pixel(fx + dx, cy + 7, 0);
            }
            for (int dy = 0; dy <= 6; dy++) {
                sh1106_draw_pixel(fx - 6, cy + dy, 0);
                sh1106_draw_pixel(fx + 6, cy + dy, 0);
            }
            for (int dx = -4; dx <= 4; dx++)
                for (int dy = 1; dy <= 5; dy++)
                    sh1106_draw_pixel(fx + dx, cy + dy, 0);
            break;
    }
}

static void face_notes(int tick) {
    int n1y = 3  + (tick % 5);
    sh1106_draw_pixel(FACE_X + 28, n1y,     0);
    sh1106_draw_pixel(FACE_X + 28, n1y + 1, 0);
    sh1106_draw_pixel(FACE_X + 28, n1y + 2, 0);
    sh1106_draw_pixel(FACE_X + 30, n1y - 2, 0);
    sh1106_draw_pixel(FACE_X + 30, n1y - 1, 0);
    sh1106_draw_pixel(FACE_X + 28, n1y + 3, 0);
    sh1106_draw_pixel(FACE_X + 29, n1y + 3, 0);
    sh1106_draw_pixel(FACE_X + 30, n1y + 3, 0);
    sh1106_draw_pixel(FACE_X + 30, n1y + 4, 0);

    int n2y = 16 + ((tick + 3) % 5);
    sh1106_draw_pixel(FACE_X + 29, n2y,     0);
    sh1106_draw_pixel(FACE_X + 29, n2y + 1, 0);
    sh1106_draw_pixel(FACE_X + 29, n2y + 2, 0);
    sh1106_draw_pixel(FACE_X + 29, n2y + 3, 0);
    sh1106_draw_pixel(FACE_X + 29, n2y + 4, 0);
    sh1106_draw_pixel(FACE_X + 27, n2y + 4, 0);
    sh1106_draw_pixel(FACE_X + 28, n2y + 4, 0);
}

void face_draw(int frame) {
    sh1106_fill_rect(FACE_X, 0, FACE_W, OLED_HEIGHT, 1);

    int cx = 14, cy = 32;
    face_circle_outline(cx, cy, 13);
    face_filled_circle(cx - 5, cy - 4, 2);
    face_filled_circle(cx + 5, cy - 4, 2);

    int brow_y = (frame >= 2) ? cy - 9 : cy - 8;
    for (int dx = -4; dx <= -1; dx++)
        sh1106_draw_pixel(FACE_X + cx + dx, brow_y + (dx == -4), 0);
    for (int dx =  1; dx <=  4; dx++)
        sh1106_draw_pixel(FACE_X + cx + dx, brow_y + (dx ==  4), 0);

    sh1106_draw_pixel(FACE_X + cx - 9,  cy - 1, 0);
    sh1106_draw_pixel(FACE_X + cx - 10, cy - 1, 0);
    sh1106_draw_pixel(FACE_X + cx + 9,  cy - 1, 0);
    sh1106_draw_pixel(FACE_X + cx + 10, cy - 1, 0);

    static const int mouth_map[4] = {0, 1, 3, 2};
    face_mouth(cx, cy + 5, mouth_map[frame]);

    static int note_tick = 0;
    note_tick = (note_tick + 1) % 20;
    face_notes(note_tick);
}

/* ══════════════════════════════════════════════════════════
   KARAOKE TASK
   ══════════════════════════════════════════════════════════ */
void karaoke_task(void *pvParam) {
    g_start_us = esp_timer_get_time();

    int face_frame = 0;
    int face_tick  = 0;
    int ci         = 0;

    /*
     * Loop a 50 fps (tick = 20 ms).
     * Cada tick:
     *  1. Tiempo absoluto desde inicio.
     *  2. Avanza ci al cue con show_ms más reciente ≤ t.
     *  3. Calcula palabras visibles.
     *  4. sh1106_fill(0xFF) → fondo blanco total.
     *  5. Texto + carita + flush.
     */
    while (1) {
        uint32_t t = now_ms();

        /* Avanzar al cue correcto */
        while (ci < N_CUES - 1 && t >= cues[ci + 1].show_ms)
            ci++;

        const LyricCue *cue = &cues[ci];

        /* Fondo blanco */
        sh1106_fill(0xFF);

        /* Texto */
        if (cue->lines[0] && t >= cue->show_ms) {
            int visible;
            if (cue->mode == SHOW_INSTANT) {
                visible = 9999;
            } else {
                uint32_t elapsed = t - cue->show_ms;
                visible = (int)(elapsed / cue->word_ms) + 1;
                int max_w = cue_word_count(cue);
                if (visible > max_w) visible = max_w;
            }
            render_cue(cue, visible);
        }

        /* Carita: frame cambia cada 200 ms (10 ticks × 20 ms) */
        face_tick++;
        if (face_tick >= 10) {
            face_tick  = 0;
            face_frame = (face_frame + 1) % 4;
        }
        face_draw(face_frame);
        //draw_divider();
        sh1106_flush();

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
