// Roll number: BSCS26078
#ifndef GFX_H
#define GFX_H

#include "picture.h"

struct RGB {
    unsigned char r, g, b;
};

void put_pixel(Picture& img, int x, int y, RGB c);                       // ignores points outside the picture
void fill_rect(Picture& img, int x1, int y1, int x2, int y2, RGB c);    // both corners included
void blend_rect(Picture& img, int x1, int y1, int x2, int y2, RGB c, double alpha); // alpha 0..1
void rect_outline(Picture& img, int x1, int y1, int x2, int y2, int thickness, RGB c);
void vertical_gradient(Picture& img, RGB top, RGB bottom);              // fills the whole picture

// Built-in 5x7 font. Capital letters, digits and punctuation (lower case is shown as capitals).
void text(Picture& img, const char* s, int x, int y, int scale, RGB c);
int  text_width(const char* s, int scale);

#endif // GFX_H
