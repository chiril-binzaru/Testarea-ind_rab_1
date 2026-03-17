#include "drawing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* --------------------------------------------------------
 *  Canvas lifecycle
 * -------------------------------------------------------- */

Canvas *canvas_create(int width, int height, Color bg)
{
    Canvas *c = (Canvas *)malloc(sizeof(Canvas));
    if (!c) return NULL;

    c->width  = width;
    c->height = height;
    c->pixels = (uint8_t *)malloc((size_t)width * height * 3);
    if (!c->pixels) {
        free(c);
        return NULL;
    }

    /* Fill with background color */
    for (int i = 0; i < width * height; i++) {
        c->pixels[i * 3 + 0] = bg.r;
        c->pixels[i * 3 + 1] = bg.g;
        c->pixels[i * 3 + 2] = bg.b;
    }
    return c;
}

void canvas_free(Canvas *c)
{
    if (c) {
        free(c->pixels);
        free(c);
    }
}

/* --------------------------------------------------------
 *  BMP export (24-bit, no compression)
 * -------------------------------------------------------- */

static void write_le16(FILE *f, uint16_t v)
{
    fputc(v & 0xFF, f);
    fputc((v >> 8) & 0xFF, f);
}

static void write_le32(FILE *f, uint32_t v)
{
    fputc(v & 0xFF, f);
    fputc((v >> 8) & 0xFF, f);
    fputc((v >> 16) & 0xFF, f);
    fputc((v >> 24) & 0xFF, f);
}

int canvas_save_bmp(const Canvas *c, const char *filename)
{
    FILE *f = fopen(filename, "wb");
    if (!f) return -1;

    int row_bytes = c->width * 3;
    int padding   = (4 - (row_bytes % 4)) % 4;
    uint32_t data_size = (uint32_t)(row_bytes + padding) * c->height;
    uint32_t file_size = 54 + data_size;

    /* BMP file header (14 bytes) */
    fputc('B', f); fputc('M', f);
    write_le32(f, file_size);
    write_le16(f, 0);       /* reserved */
    write_le16(f, 0);       /* reserved */
    write_le32(f, 54);      /* pixel data offset */

    /* DIB header - BITMAPINFOHEADER (40 bytes) */
    write_le32(f, 40);
    write_le32(f, (uint32_t)c->width);
    write_le32(f, (uint32_t)c->height);
    write_le16(f, 1);       /* color planes */
    write_le16(f, 24);      /* bits per pixel */
    write_le32(f, 0);       /* no compression */
    write_le32(f, data_size);
    write_le32(f, 2835);    /* h resolution (72 DPI) */
    write_le32(f, 2835);    /* v resolution (72 DPI) */
    write_le32(f, 0);       /* colors in palette */
    write_le32(f, 0);       /* important colors */

    /* Pixel data (BMP is bottom-up, BGR order) */
    uint8_t pad_bytes[3] = {0, 0, 0};
    for (int y = c->height - 1; y >= 0; y--) {
        for (int x = 0; x < c->width; x++) {
            int idx = (y * c->width + x) * 3;
            /* BMP stores BGR */
            fputc(c->pixels[idx + 2], f); /* B */
            fputc(c->pixels[idx + 1], f); /* G */
            fputc(c->pixels[idx + 0], f); /* R */
        }
        if (padding > 0) fwrite(pad_bytes, 1, padding, f);
    }

    fclose(f);
    printf("Saved: %s (%dx%d)\n", filename, c->width, c->height);
    return 0;
}

/* --------------------------------------------------------
 *  Helpers
 * -------------------------------------------------------- */

static void put_pixel_safe(Canvas *c, int x, int y, Color col)
{
    if (x >= 0 && x < c->width && y >= 0 && y < c->height) {
        int idx = (y * c->width + x) * 3;
        c->pixels[idx + 0] = col.r;
        c->pixels[idx + 1] = col.g;
        c->pixels[idx + 2] = col.b;
    }
}

/* --------------------------------------------------------
 *  Drawing primitives
 * -------------------------------------------------------- */

void draw_point(Canvas *c, int x, int y, Color col)
{
    /* Draw a 3x3 point for visibility */
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++)
            put_pixel_safe(c, x + dx, y + dy, col);
}

void draw_line(Canvas *c, int x1, int y1, int x2, int y2, Color col)
{
    /* Bresenham's line algorithm */
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (1) {
        put_pixel_safe(c, x1, y1, col);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 <  dx) { err += dx; y1 += sy; }
    }
}

void draw_square(Canvas *c, int x, int y, int side, Color col)
{
    /* Outline: four lines */
    draw_line(c, x, y, x + side - 1, y, col);                 /* top */
    draw_line(c, x, y + side - 1, x + side - 1, y + side - 1, col); /* bottom */
    draw_line(c, x, y, x, y + side - 1, col);                 /* left */
    draw_line(c, x + side - 1, y, x + side - 1, y + side - 1, col); /* right */
}

void draw_square_filled(Canvas *c, int x, int y, int side, Color col)
{
    for (int row = y; row < y + side; row++)
        for (int px = x; px < x + side; px++)
            put_pixel_safe(c, px, row, col);
}

void draw_circle(Canvas *c, int cx, int cy, int radius, Color col)
{
    /* Midpoint circle algorithm (Bresenham) */
    int x = radius;
    int y = 0;
    int err = 1 - radius;

    while (x >= y) {
        put_pixel_safe(c, cx + x, cy + y, col);
        put_pixel_safe(c, cx - x, cy + y, col);
        put_pixel_safe(c, cx + x, cy - y, col);
        put_pixel_safe(c, cx - x, cy - y, col);
        put_pixel_safe(c, cx + y, cy + x, col);
        put_pixel_safe(c, cx - y, cy + x, col);
        put_pixel_safe(c, cx + y, cy - x, col);
        put_pixel_safe(c, cx - y, cy - x, col);
        y++;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

void draw_circle_filled(Canvas *c, int cx, int cy, int radius, Color col)
{
    int r2 = radius * radius;
    for (int dy = -radius; dy <= radius; dy++)
        for (int dx = -radius; dx <= radius; dx++)
            if (dx * dx + dy * dy <= r2)
                put_pixel_safe(c, cx + dx, cy + dy, col);
}
