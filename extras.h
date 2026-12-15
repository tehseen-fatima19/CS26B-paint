// Roll number: BSCS26078
#ifndef EXTRAS_H
#define EXTRAS_H

#include "picture.h"
#include "draw.h"

void invert(Picture& img);                      // negative: every colour becomes its opposite
void sepia(Picture& img);                       // warm brown "old photo" look
void brightness(Picture& img, int amount);      // add amount (-255..255) to every colour value
void blur(Picture& img, int passes);            // soften the picture (3x3 average, repeated)
void pixelate(Picture& img, int block);         // big square pixels, block = size in pixels
bool rotate90(Picture& img);                    // turn the picture 90 degrees clockwise
void spray(Picture& img, int cx, int cy, int radius, RGB c);   // random dots, like a spray can
void gradient(Picture& img, int x1, int y1, int x2, int y2, RGB a, RGB b);  // smooth blend a -> b

#endif // EXTRAS_H
