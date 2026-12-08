/* Tall procedural battery digits for nice!view (see tall_digits.c). */
#pragma once
#include <stdint.h>
#include <lvgl.h>
#include "util.h"

struct tall_glyph {
    uint8_t w, h;
    const uint8_t *bits;
};

extern const struct tall_glyph tall_big[10];   /* 31 x 128, right half screen      */
extern const struct tall_glyph tall_big_s[2];  /* 20 x 128, '0','1' for "100"      */
extern const struct tall_glyph tall_mid[11];   /* 20 x 66, digits + '-'            */
extern const struct tall_glyph tall_mid_s[2];  /* 13 x 66, '0','1' for "100"       */
extern const struct tall_glyph tall_lbl[2];    /* 9 x 14, 'L','R'                  */

void tall_clear(lv_color_t *buf, int buf_w);
void tall_blit(lv_color_t *buf, int buf_w, const struct tall_glyph *g, int px, int py);
void tall_number(lv_color_t *buf, int buf_w, int v, const struct tall_glyph *two,
                 const struct tall_glyph *three, int x, int box_w, int y, int gap);
