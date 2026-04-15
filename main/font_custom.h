#pragma once
#include <stdint.h>

/*
 * Fuente custom 8x12 pixels — estilo orgánico/redondeado
 * Cada carácter: 12 bytes (1 byte por fila, 8 cols)
 * Los bits 1 = pixel encendido en fuente normal.
 * En modo "karaoke" se invierte: letra = pixel apagado sobre fondo blanco.
 *
 * Caracteres soportados: A-Z, a-z, á é í ó ú ü ñ Á É Í Ó Ú Ü Ñ
 * espacio, , . ! ? ¿ ¡ ' -
 */

#define FONT_W  8
#define FONT_H  12

// Retorna puntero a bitmap de 12 bytes para el carácter dado.
// Si no se encuentra, devuelve el bitmap de '?'
const uint8_t *font_get_char(uint32_t codepoint);

// Dibuja un string en el framebuffer con la fuente custom.
// x, y: posición superior izquierda
// max_w: ancho máximo disponible (para no salirse)
// chars_to_show: cuántos caracteres mostrar (para efecto karaoke)
// Retorna el ancho total del string en pixels
int font_draw_string(const char *utf8_str, int x, int y, int max_w, int chars_to_show);

// Cuenta cuántos "caracteres visuales" tiene un string UTF-8
int font_count_chars(const char *utf8_str);
