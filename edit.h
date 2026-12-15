// Roll number: BSCS26078
#ifndef EDIT_H
#define EDIT_H

#include "picture.h"
#include "draw.h"

// Copies only the used W x H part (much faster than copying the whole 3 MB struct).
void copy_picture(Picture& dst, const Picture& src);

void stretch(Picture& img, int new_w, int new_h);   // resize to any width/height (shape may change)
void scale(Picture& img, double factor);            // resize keeping the shape (2.0 = twice as big)
bool crop(Picture& img, int x1, int y1, int x2, int y2);   // keep only the rectangle
void border(Picture& img, int thickness, RGB c);    // coloured edge drawn on the picture (size unchanged)
bool frame(Picture& img, int thickness, RGB c);     // adds a frame AROUND the picture (picture gets bigger)
void mirror(Picture& img, bool horizontal);         // true = left/right flip, false = top/bottom flip
void tint(Picture& img, RGB c, double strength);    // blend towards colour c, strength 0.0 .. 1.0
void grey(Picture& img);                            // black and white
void red(Picture& img);                             // red filter: keeps only the red channel

#endif // EDIT_H
