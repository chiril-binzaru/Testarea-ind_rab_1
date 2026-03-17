#include <stdio.h>
#include "drawing.h"

int main(void)
{
    int W = 400, H = 400;
    Canvas *canvas = canvas_create(W, H, COLOR_WHITE);
    if (!canvas) {
        fprintf(stderr, "Error: failed to create canvas\n");
        return 1;
    }

    printf("=== Drawing Library Demo ===\n\n");

    /* 1. Points */
    printf("Drawing points...\n");
    draw_point(canvas, 50,  50, COLOR_RED);
    draw_point(canvas, 70,  50, COLOR_GREEN);
    draw_point(canvas, 90,  50, COLOR_BLUE);
    draw_point(canvas, 110, 50, COLOR_YELLOW);

    /* 2. Lines */
    printf("Drawing lines...\n");
    draw_line(canvas, 20, 80, 380, 80, COLOR_BLACK);         /* horizontal */
    draw_line(canvas, 20, 90, 380, 130, COLOR_RED);           /* diagonal */
    draw_line(canvas, 20, 150, 20, 250, COLOR_BLUE);          /* vertical */
    draw_line(canvas, 50, 250, 200, 150, COLOR_GREEN);        /* arbitrary */

    /* 3. Squares */
    printf("Drawing squares...\n");
    draw_square(canvas, 220, 150, 60, COLOR_MAGENTA);         /* outline */
    draw_square_filled(canvas, 300, 150, 50, COLOR_CYAN);     /* filled */
    draw_square(canvas, 230, 160, 40, COLOR_RED);             /* nested */

    /* 4. Circles */
    printf("Drawing circles...\n");
    draw_circle(canvas, 100, 320, 50, COLOR_BLUE);            /* outline */
    draw_circle_filled(canvas, 250, 310, 40, COLOR_GREEN);    /* filled */
    draw_circle(canvas, 250, 310, 40, COLOR_BLACK);           /* outline on top */
    draw_circle(canvas, 350, 320, 30, COLOR_RED);             /* small */

    /* 5. Composition: house */
    printf("Drawing a house...\n");
    draw_square_filled(canvas, 140, 200, 80, COLOR_YELLOW);   /* wall */
    draw_square(canvas, 140, 200, 80, COLOR_BLACK);           /* wall outline */
    draw_line(canvas, 135, 200, 180, 170, COLOR_RED);         /* roof left */
    draw_line(canvas, 180, 170, 225, 200, COLOR_RED);         /* roof right */
    draw_square_filled(canvas, 165, 240, 25, COLOR_CYAN);     /* door */

    /* Save result */
    printf("\n");
    canvas_save_bmp(canvas, "output.bmp");
    canvas_free(canvas);

    printf("Done!\n");
    return 0;
}
