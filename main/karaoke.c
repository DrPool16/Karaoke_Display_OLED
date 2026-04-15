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
   REPERTORIO DE 10 EXPRESIONES: "COQUETA" EDITION
   Estilo: Pincelada gruesa, cara redonda y expresiva.
   ══════════════════════════════════════════════════════════ */
// Dibuja una línea horizontal negra
static void draw_hline(int x, int y, int w) {
    for (int i = 0; i < w; i++) sh1106_draw_pixel(x + i, y, 0); // Usamos 0 para negro
}

// Dibuja un bloque sólido negro
static void fill_block(int x, int y, int w, int h) {
    for (int i = 0; i < w; i++) {
        for (int j = 0; j < h; j++) sh1106_draw_pixel(x + i, y + j, 0);
    }
}

// Dibuja el contorno de la cara (0 = Negro)
static void draw_face_outline(int cx, int cy, int r) {
    for (int i = -r; i <= r; i++) {
        for (int j = -r; j <= r; j++) {
            int dist = i*i + j*j;
            if (dist >= (r-2)*(r-2) && dist <= r*r) {
                sh1106_draw_pixel(cx + i, cy + j, 0);
            }
        }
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

/* ══════════════════════════════════════════════════════════
   1. FUNCIONES DE APOYO (CEJAS) - DEBEN IR ARRIBA
   ══════════════════════════════════════════════════════════ */

// Cejas tristes / \ (Inclinadas al centro)
static void draw_brows_sad(int cx, int cy) {
    sh1106_draw_pixel(cx-8, cy-7, 0); sh1106_draw_pixel(cx-7, cy-8, 0); sh1106_draw_pixel(cx-6, cy-9, 0); 
    sh1106_draw_pixel(cx+8, cy-7, 0); sh1106_draw_pixel(cx+7, cy-8, 0); sh1106_draw_pixel(cx+6, cy-9, 0);
}

// Cejas de preocupación (Elevadas y rectas)
static void draw_brows_worried(int cx, int cy) {
    draw_hline(cx-8, cy-8, 4); 
    draw_hline(cx+4, cy-8, 4);
}

// Ceja irónica (Una normal, una muy alzada)
static void draw_brows_ironic(int cx, int cy) {
    draw_hline(cx-8, cy-7, 4);  // Normal (Izquierda)
    draw_hline(cx+4, cy-10, 4); // Alzada (Derecha - Burla)
}

void face_draw(int mood, int tick) {
    // 1. Limpiar la zona de la cara
    sh1106_fill_rect(FACE_X, 0, FACE_W, 64, 1);

    int base_cx = FACE_X + 16;
    int base_cy = 32;
    int offset_x = 0;
    int offset_y = 0;

    // --- LÓGICA DE DESPLAZAMIENTO ESPACIAL ---
    // De 6 miradas laterales, 4 desplazan toda la cara (el círculo y los rasgos)
    switch (mood) {
        case 2:  offset_x = 2; break;               // Mirada a la derecha
        case 4:  offset_x = -2; break;              // Mirada a la izquierda
        case 6:  offset_y = -2; break;              // Mirada arriba (a las estrellas)
        case 8:  offset_x = 2; offset_y = -1; break; // Arriba a la derecha (Irónico)
        case 11: offset_x = -2; offset_y = 1; break; // Abajo a la izquierda (Derrota)
        // Los moods 12 y 13 miran de lado pero SIN desplazar la cara (gesto más sutil)
    }

    int cx = base_cx + offset_x;
    int cy = base_cy + offset_y;

    // Dibujar el círculo de la cara en su nueva posición
    draw_face_outline(cx, cy, 14);

    // Lip-sync: 0 cerrado, 1 medio, 2 abierto
    int cycle = (tick / 4) % 4; 
    int aperture = (cycle == 3) ? 1 : cycle; 
    //int jitter = (tick % 2); // Temblor de voz quebrada
    int jitter = 0; // Temblor de voz quebrada

    // --- CAPA 1: OJOS Y CEJAS (16 ESTADOS DE DESPECHO) ---
    switch (mood) {
        case 0: // Suspiro nostálgico
            draw_brows_sad(cx, cy); fill_block(cx-7, cy-3, 3, 2); fill_block(cx+4, cy-3, 3, 2); break; 
        case 1: // Ojos cerrados con fuerza (aguantando el llanto)
            draw_brows_sad(cx, cy); draw_hline(cx-7, cy-2, 4); draw_hline(cx+3, cy-2, 4); break;
        case 2: // Mirando a la derecha (CON desplazamiento)
            draw_brows_sad(cx, cy); fill_block(cx-5, cy-3, 2, 3); fill_block(cx+6, cy-3, 2, 3); break;
        case 3: // Dolor profundo (> <)
            draw_brows_sad(cx, cy); 
            sh1106_draw_pixel(cx-6, cy-3, 0); sh1106_draw_pixel(cx-5, cy-2, 0); sh1106_draw_pixel(cx-6, cy-1, 0);
            sh1106_draw_pixel(cx+6, cy-3, 0); sh1106_draw_pixel(cx+5, cy-2, 0); sh1106_draw_pixel(cx+6, cy-1, 0); break;
        case 4: // Mirando a la izquierda (CON desplazamiento)
            draw_brows_sad(cx, cy); fill_block(cx-8, cy-3, 2, 3); fill_block(cx+3, cy-3, 2, 3); break;
        case 5: // Vacío existencial (Ojos muy abiertos)
            draw_brows_worried(cx, cy); fill_block(cx-7, cy-4, 3, 4); fill_block(cx+4, cy-4, 3, 4); break;
        case 6: // Buscando las estrellas (Mirando arriba CON desplazamiento)
            draw_brows_sad(cx, cy); fill_block(cx-6, cy-6, 3, 2); fill_block(cx+3, cy-6, 3, 2); break;
        case 7: // Lágrimas a punto de caer
            draw_brows_sad(cx, cy); fill_block(cx-7, cy-2, 3, 2); fill_block(cx+4, cy-2, 3, 2); 
            sh1106_draw_pixel(cx-6, cy+1, 0); sh1106_draw_pixel(cx+5, cy+1, 0); break; // Lagrimita
        case 8: // Recuerdo irónico mirando arriba derecha (CON desplazamiento)
            draw_brows_ironic(cx, cy); fill_block(cx-5, cy-4, 2, 3); fill_block(cx+6, cy-4, 2, 3); break;
        case 9: // Súplica total (Ojos gigantes brillantes)
            draw_brows_sad(cx, cy); fill_block(cx-8, cy-4, 4, 4); fill_block(cx+4, cy-4, 4, 4); 
            sh1106_draw_pixel(cx-8, cy-4, 1); sh1106_draw_pixel(cx+4, cy-4, 1); break; // Brillo (borrando un pixel negro)
        case 10: // Sonrisa triste / sarcasmo
            draw_brows_ironic(cx, cy); draw_hline(cx-7, cy-2, 4); draw_hline(cx+3, cy-2, 4); break;
        case 11: // Derrotado mirando abajo izquierda (CON desplazamiento)
            draw_brows_sad(cx, cy); fill_block(cx-8, cy, 2, 2); fill_block(cx+3, cy, 2, 2); break;
        case 12: // Mirada sutil a la derecha (SIN desplazamiento de cara)
            draw_brows_worried(cx, cy); fill_block(cx-5, cy-3, 2, 3); fill_block(cx+6, cy-3, 2, 3); break;
        case 13: // Mirada sutil a la izquierda (SIN desplazamiento de cara)
            draw_brows_sad(cx, cy); fill_block(cx-8, cy-3, 2, 3); fill_block(cx+3, cy-3, 2, 3); break;
        case 14: // Ojos caídos por completo
            draw_brows_sad(cx, cy); fill_block(cx-7, cy-1, 3, 2); fill_block(cx+4, cy-1, 3, 2); break;
        case 15: // Shock sentimental final
            draw_brows_worried(cx, cy); fill_block(cx-7, cy-3, 3, 5); fill_block(cx+4, cy-3, 3, 5); break;
    }

    // --- CAPA 2: BOCA ROTA CANTANDO ---
    int my = cy + 4;
    
    // Si la expresión es irónica (8, 10)
    if (mood == 8 || mood == 10) { 
        if (aperture == 0) {
            sh1106_draw_pixel(cx-2, my+1, 0); draw_hline(cx-1, my, 5); sh1106_draw_pixel(cx+4, my-1, 0);
        } else {
            fill_block(cx - 2, my - aperture, 5, aperture * 2);
            sh1106_draw_pixel(cx + 3, my - aperture - 1, 0); 
        }
    } else { // El resto es tristeza, dolor y súplica
        if (aperture == 0) {
            draw_hline(cx - 3, my + 1 + jitter, 7); // Boca curva hacia abajo que tiembla
            sh1106_draw_pixel(cx - 4, my + 2 + jitter, 0); sh1106_draw_pixel(cx + 4, my + 2 + jitter, 0);
        } else {
            // Canto con voz quebrada: Óvalo vertical, tenso
            int h = 2 + (aperture * 1);
            int w = 4 + jitter; 
            fill_block(cx - (w/2), my - (h/2), w, h);
        }
    }
    
    face_notes(tick);
}

/* ══════════════════════════════════════════════════════════
   KARAOKE TASK - VERSIÓN CORREGIDA
   ══════════════════════════════════════════════════════════ */
void karaoke_task(void *pvParam) {
    g_start_us = esp_timer_get_time();
    int ci = 0;
    int anim_tick = 0; // Este contador NUNCA se reinicia dentro del while

    while (1) {
        uint32_t t = now_ms();
        anim_tick++; // Incrementa cada 20ms de forma infinita

        // 1. Avanzar la letra
        while (ci < N_CUES - 1 && t >= cues[ci + 1].show_ms) ci++;
        const LyricCue *cue = &cues[ci];

        // 2. Limpiar pantalla (Fondo Blanco)
        sh1106_fill(0xFF); 

        // 3. Dibujar Letras (Usando tu función render_cue)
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

        // 4. Calcular el "Mood" (Cambia cada 1.5 segundos)
        // 1.5 seg = 1500 ms. Si cada tick es de 20ms, 1500 / 20 = 75 ticks.
        int current_mood = (anim_tick / 75) % 16;

        // 5. Dibujar cara cantando y desplazándose
        face_draw(current_mood, anim_tick);

        // 6. Refresh físico
        sh1106_flush(); 
        
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}