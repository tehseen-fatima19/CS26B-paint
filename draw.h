// Roll number: BSCS26078
#ifndef DRAW_H
#define DRAW_H

#include "picture.h"
#include <string>

struct RGB {
    unsigned char r, g, b;
};

// kinds understood by shape()
enum ShapeKind {
    SHAPE_LINE,
    SHAPE_RECT,
    SHAPE_CIRCLE,
    SHAPE_TRIANGLE,
    SHAPE_ARC,
    SHAPE_POLYGON
};

// ---- basic pixels ----
void put_pixel(Picture& img, int x, int y, RGB c);      // ignores points outside the picture
RGB  get_pixel(const Picture& img, int x, int y);
void fill_rect(Picture& img, int x1, int y1, int x2, int y2, RGB c);
void shade_rect(Picture& img, int x1, int y1, int x2, int y2, double darkness); // 0 = nothing, 1 = black

// ---- required drawing functions ----
void line(Picture& img, int x1, int y1, int x2, int y2, int thickness, RGB c);
void rectangle(Picture& img, int x1, int y1, int x2, int y2, int thickness, RGB c, bool filled);
void circle(Picture& img, int cx, int cy, int radius, int thickness, RGB c, bool filled);
void triangle(Picture& img, int x1, int y1, int x2, int y2, int x3, int y3, int thickness, RGB c, bool filled);
// angles in degrees: 0 = right, 90 = down (screen coordinates), sweep goes clockwise
void arc(Picture& img, int cx, int cy, int radius, double start_deg, double sweep_deg, int thickness, RGB c);
// regular polygon (extra feature, used by shape())
void polygon(Picture& img, int cx, int cy, int radius, int sides, double rotation_deg, int thickness, RGB c, bool filled);
// One entry point for every shape. The shape is defined by a mouse drag from (x1,y1) to (x2,y2):
//   LINE: the segment | RECT: opposite corners | CIRCLE: centre + point on the edge
//   TRIANGLE: isosceles, inside the box | ARC: centre + radius/start direction, 'extra' = sweep in degrees
//   POLYGON: centre + radius/rotation, 'extra' = number of sides
void shape(Picture& img, int kind, int x1, int y1, int x2, int y2, int thickness, RGB c, bool filled, double extra);

void flood_fill(Picture& img, int x, int y, RGB c, int tolerance);

// ---- text (built-in 5x7 font) ----
void text(Picture& img, const char* s, int x, int y, int scale, RGB c);
int  text_width(const char* s, int scale);

// ---- keyboard input drawn inside the picture (never blocks the window) ----
// Shows prompt in a banner at the top. Enter = accept, Esc = cancel (returns false).
// Enter on an empty line keeps the incoming value of 'value'.
bool read_number(Picture& img, const char* prompt, double& value);
bool read_text(Picture& img, const char* prompt, std::string& out);

#endif // DRAW_H
