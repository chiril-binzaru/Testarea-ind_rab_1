#ifndef DRAWING_H
#define DRAWING_H

#include <stdint.h>

/* RGB color */
typedef struct {
    uint8_t r, g, b;
} Color;

/* Canvas (bitmap in memory) */
typedef struct {
    int width;
    int height;
    uint8_t *pixels; /* RGB, row-major, bottom-up for BMP */
} Canvas;

/* Predefined colors */
#define COLOR_BLACK   (Color){0, 0, 0}
#define COLOR_WHITE   (Color){255, 255, 255}
#define COLOR_RED     (Color){255, 0, 0}
#define COLOR_GREEN   (Color){0, 200, 0}
#define COLOR_BLUE    (Color){0, 0, 255}
#define COLOR_YELLOW  (Color){255, 220, 0}
#define COLOR_CYAN    (Color){0, 200, 200}
#define COLOR_MAGENTA (Color){200, 0, 200}
#define COLOR_GRAY    (Color){128, 128, 128}

/* Canvas lifecycle */
Canvas *canvas_create(int width, int height, Color bg);
void    canvas_free(Canvas *c);
int     canvas_save_bmp(const Canvas *c, const char *filename);

/* Drawing primitives */
void draw_point(Canvas *c, int x, int y, Color col);
void draw_line(Canvas *c, int x1, int y1, int x2, int y2, Color col);
void draw_square(Canvas *c, int x, int y, int side, Color col);
void draw_square_filled(Canvas *c, int x, int y, int side, Color col);
void draw_circle(Canvas *c, int cx, int cy, int radius, Color col);
void draw_circle_filled(Canvas *c, int cx, int cy, int radius, Color col);

#endif /* DRAWING_H */
