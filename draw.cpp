// Roll number: BSCS26078
#include "draw.h"
#include "helper.h"
#include <cmath>
#include <cstdlib>
#include <vector>
#include <algorithm>

static const double PI = 3.14159265358979323846;

// 5x7 font, ASCII 32..126. Each glyph = 5 columns, bit 0 of a column = top row.
static const unsigned char FONT[95][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00}, {0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62}, {0x36,0x49,0x56,0x20,0x50}, {0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00}, {0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14}, {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E}, {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01}, {0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40}, {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63}, {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x02,0x04}, {0x40,0x40,0x40,0x40,0x40},
    {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78}, {0x7F,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20},
    {0x38,0x44,0x44,0x48,0x7F}, {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02}, {0x0C,0x52,0x52,0x52,0x3E},
    {0x7F,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00}, {0x7F,0x10,0x28,0x44,0x00},
    {0x00,0x41,0x7F,0x40,0x00}, {0x7C,0x04,0x18,0x04,0x78}, {0x7C,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38},
    {0x7C,0x14,0x14,0x14,0x08}, {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3F,0x44,0x40,0x20}, {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C}, {0x3C,0x40,0x30,0x40,0x3C},
    {0x44,0x28,0x10,0x28,0x44}, {0x0C,0x50,0x50,0x50,0x3C}, {0x44,0x64,0x54,0x4C,0x44}, {0x00,0x08,0x36,0x41,0x00},
    {0x00,0x00,0x7F,0x00,0x00}, {0x00,0x41,0x36,0x08,0x00}, {0x10,0x08,0x08,0x10,0x08}
};

// ---------------------------------------------------------------------------
// basic pixels
// ---------------------------------------------------------------------------

void put_pixel(Picture& img, int x, int y, RGB c) {
    if (x < 0 || y < 0 || x >= img.W || y >= img.H) return;
    img.pic[y][x][0] = c.r;
    img.pic[y][x][1] = c.g;
    img.pic[y][x][2] = c.b;
}

RGB get_pixel(const Picture& img, int x, int y) {
    RGB c = {0, 0, 0};
    if (x < 0 || y < 0 || x >= img.W || y >= img.H) return c;
    c.r = img.pic[y][x][0];
    c.g = img.pic[y][x][1];
    c.b = img.pic[y][x][2];
    return c;
}

void fill_rect(Picture& img, int x1, int y1, int x2, int y2, RGB c) {
    if (x1 > x2) std::swap(x1, x2);
    if (y1 > y2) std::swap(y1, y2);
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 > img.W - 1) x2 = img.W - 1;
    if (y2 > img.H - 1) y2 = img.H - 1;
    int y = y1;
    while (y <= y2) {
        int x = x1;
        while (x <= x2) {
            img.pic[y][x][0] = c.r;
            img.pic[y][x][1] = c.g;
            img.pic[y][x][2] = c.b;
            x++;
        }
        y++;
    }
}

void shade_rect(Picture& img, int x1, int y1, int x2, int y2, double darkness) {
    if (x1 > x2) std::swap(x1, x2);
    if (y1 > y2) std::swap(y1, y2);
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 > img.W - 1) x2 = img.W - 1;
    if (y2 > img.H - 1) y2 = img.H - 1;
    double keep = 1.0 - darkness;
    int y = y1;
    while (y <= y2) {
        int x = x1;
        while (x <= x2) {
            int k = 0;
            while (k < 3) {
                img.pic[y][x][k] = (unsigned char)(img.pic[y][x][k] * keep);
                k++;
            }
            x++;
        }
        y++;
    }
}

// ---------------------------------------------------------------------------
// line
// ---------------------------------------------------------------------------

// a round "brush dot" of the given thickness centred on (x, y)
static void brush(Picture& img, int x, int y, int thickness, RGB c) {
    if (thickness <= 1) {
        put_pixel(img, x, y, c);
        return;
    }
    int r = thickness / 2;
    int limit = (thickness * thickness) / 4;
    int dy = -r;
    while (dy <= r) {
        int dx = -r;
        while (dx <= r) {
            if (dx * dx + dy * dy <= limit) put_pixel(img, x + dx, y + dy, c);
            dx++;
        }
        dy++;
    }
}

void line(Picture& img, int x1, int y1, int x2, int y2, int thickness, RGB c) {
    // Bresenham's line algorithm
    int dx = std::abs(x2 - x1);
    int dy = -std::abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx + dy;

    while (true) {
        brush(img, x1, y1, thickness, c);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x1 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y1 += sy;
        }
    }
}

// ---------------------------------------------------------------------------
// rectangle
// ---------------------------------------------------------------------------

void rectangle(Picture& img, int x1, int y1, int x2, int y2, int thickness, RGB c, bool filled) {
    if (x1 > x2) std::swap(x1, x2);
    if (y1 > y2) std::swap(y1, y2);
    if (thickness < 1) thickness = 1;

    int w = x2 - x1 + 1;
    int h = y2 - y1 + 1;
    if (filled || thickness * 2 >= w || thickness * 2 >= h) {
        fill_rect(img, x1, y1, x2, y2, c);
        return;
    }
    fill_rect(img, x1, y1, x2, y1 + thickness - 1, c);   // top
    fill_rect(img, x1, y2 - thickness + 1, x2, y2, c);   // bottom
    fill_rect(img, x1, y1, x1 + thickness - 1, y2, c);   // left
    fill_rect(img, x2 - thickness + 1, y1, x2, y2, c);   // right
}

// ---------------------------------------------------------------------------
// circle and arc (both test every pixel in the bounding box against the radius)
// ---------------------------------------------------------------------------

static void ring(Picture& img, int cx, int cy, int radius, int thickness, RGB c,
                 bool filled, bool use_angle, double start, double sweep) {
    if (radius < 0) radius = -radius;
    double half = thickness / 2.0;
    if (half < 0.5) half = 0.5;
    int reach = radius + (int)std::ceil(half) + 1;

    int y0 = std::max(0, cy - reach);
    int y1 = std::min(img.H - 1, cy + reach);
    int x0 = std::max(0, cx - reach);
    int x1 = std::min(img.W - 1, cx + reach);

    int y = y0;
    while (y <= y1) {
        int x = x0;
        while (x <= x1) {
            double dx = x - cx;
            double dy = y - cy;
            double d = std::sqrt(dx * dx + dy * dy);

            bool hit;
            if (filled) hit = (d <= radius + 0.5);
            else hit = (std::fabs(d - radius) <= half);

            if (hit && use_angle) {
                double ang = std::atan2(dy, dx) * 180.0 / PI;   // -180..180
                if (ang < 0) ang += 360.0;
                double diff = ang - start;
                if (diff < 0) diff += 360.0;
                if (diff > sweep) hit = false;
            }
            if (hit) put_pixel(img, x, y, c);
            x++;
        }
        y++;
    }
}

void circle(Picture& img, int cx, int cy, int radius, int thickness, RGB c, bool filled) {
    ring(img, cx, cy, radius, thickness, c, filled, false, 0, 360);
}

void arc(Picture& img, int cx, int cy, int radius, double start_deg, double sweep_deg, int thickness, RGB c) {
    if (sweep_deg < 0) {                 // negative sweep = go the other way round
        start_deg += sweep_deg;
        sweep_deg = -sweep_deg;
    }
    if (sweep_deg >= 360.0) {
        ring(img, cx, cy, radius, thickness, c, false, false, 0, 360);
        return;
    }
    start_deg = std::fmod(start_deg, 360.0);
    if (start_deg < 0) start_deg += 360.0;
    ring(img, cx, cy, radius, thickness, c, false, true, start_deg, sweep_deg);
}

// ---------------------------------------------------------------------------
// triangle and polygon
// ---------------------------------------------------------------------------

static double edge(double ax, double ay, double bx, double by, double px, double py) {
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

void triangle(Picture& img, int x1, int y1, int x2, int y2, int x3, int y3, int thickness, RGB c, bool filled) {
    if (filled) {
        int minx = std::max(0, std::min(x1, std::min(x2, x3)));
        int maxx = std::min(img.W - 1, std::max(x1, std::max(x2, x3)));
        int miny = std::max(0, std::min(y1, std::min(y2, y3)));
        int maxy = std::min(img.H - 1, std::max(y1, std::max(y2, y3)));
        int y = miny;
        while (y <= maxy) {
            int x = minx;
            while (x <= maxx) {
                double e1 = edge(x1, y1, x2, y2, x, y);
                double e2 = edge(x2, y2, x3, y3, x, y);
                double e3 = edge(x3, y3, x1, y1, x, y);
                bool all_pos = (e1 >= 0 && e2 >= 0 && e3 >= 0);
                bool all_neg = (e1 <= 0 && e2 <= 0 && e3 <= 0);
                if (all_pos || all_neg) put_pixel(img, x, y, c);
                x++;
            }
            y++;
        }
    }
    line(img, x1, y1, x2, y2, thickness, c);
    line(img, x2, y2, x3, y3, thickness, c);
    line(img, x3, y3, x1, y1, thickness, c);
}

void polygon(Picture& img, int cx, int cy, int radius, int sides, double rotation_deg, int thickness, RGB c, bool filled) {
    if (sides < 3) sides = 3;
    if (sides > 60) sides = 60;
    if (radius < 0) radius = -radius;

    int vx[60];
    int vy[60];
    int i = 0;
    while (i < sides) {
        double a = (rotation_deg + 360.0 * i / sides) * PI / 180.0;
        vx[i] = cx + (int)std::lround(radius * std::cos(a));
        vy[i] = cy + (int)std::lround(radius * std::sin(a));
        i++;
    }

    if (filled) {
        // a regular polygon is convex: a pixel is inside when it is on the same side of every edge
        int y0 = std::max(0, cy - radius - 1);
        int y1 = std::min(img.H - 1, cy + radius + 1);
        int x0 = std::max(0, cx - radius - 1);
        int x1 = std::min(img.W - 1, cx + radius + 1);
        int y = y0;
        while (y <= y1) {
            int x = x0;
            while (x <= x1) {
                bool pos = true;
                bool neg = true;
                int k = 0;
                while (k < sides) {
                    int n = (k + 1) % sides;
                    double e = edge(vx[k], vy[k], vx[n], vy[n], x, y);
                    if (e < 0) pos = false;
                    if (e > 0) neg = false;
                    k++;
                }
                if (pos || neg) put_pixel(img, x, y, c);
                x++;
            }
            y++;
        }
    }

    i = 0;
    while (i < sides) {
        int n = (i + 1) % sides;
        line(img, vx[i], vy[i], vx[n], vy[n], thickness, c);
        i++;
    }
}

// ---------------------------------------------------------------------------
// shape: one function for all shapes, driven by a mouse drag
// ---------------------------------------------------------------------------

void shape(Picture& img, int kind, int x1, int y1, int x2, int y2, int thickness, RGB c, bool filled, double extra) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    int dist = (int)(std::sqrt(dx * dx + dy * dy) + 0.5);
    double angle = std::atan2(dy, dx) * 180.0 / PI;

    if (kind == SHAPE_LINE) {
        line(img, x1, y1, x2, y2, thickness, c);
    }
    else if (kind == SHAPE_RECT) {
        rectangle(img, x1, y1, x2, y2, thickness, c, filled);
    }
    else if (kind == SHAPE_CIRCLE) {
        circle(img, x1, y1, dist, thickness, c, filled);
    }
    else if (kind == SHAPE_TRIANGLE) {
        triangle(img, (x1 + x2) / 2, y1, x1, y2, x2, y2, thickness, c, filled);
    }
    else if (kind == SHAPE_ARC) {
        arc(img, x1, y1, dist, angle, extra, thickness, c);
    }
    else if (kind == SHAPE_POLYGON) {
        polygon(img, x1, y1, dist, (int)extra, angle, thickness, c, filled);
    }
}

// ---------------------------------------------------------------------------
// flood fill
// ---------------------------------------------------------------------------

static unsigned char visited[1000 * 1000];

void flood_fill(Picture& img, int sx, int sy, RGB c, int tolerance) {
    if (sx < 0 || sy < 0 || sx >= img.W || sy >= img.H) return;
    RGB target = get_pixel(img, sx, sy);
    if (target.r == c.r && target.g == c.g && target.b == c.b) return;

    int W = img.W;
    int H = img.H;
    std::fill(visited, visited + (size_t)W * H, (unsigned char)0);

    std::vector<int> stack;
    stack.push_back(sy * W + sx);
    visited[sy * W + sx] = 1;

    while (!stack.empty()) {
        int idx = stack.back();
        stack.pop_back();
        int x = idx % W;
        int y = idx / W;
        put_pixel(img, x, y, c);

        int nx[4] = { x + 1, x - 1, x, x };
        int ny[4] = { y, y, y + 1, y - 1 };
        int k = 0;
        while (k < 4) {
            if (nx[k] >= 0 && nx[k] < W && ny[k] >= 0 && ny[k] < H && !visited[ny[k] * W + nx[k]]) {
                RGB p = get_pixel(img, nx[k], ny[k]);
                int diff = std::abs((int)p.r - target.r) + std::abs((int)p.g - target.g) + std::abs((int)p.b - target.b);
                if (diff <= tolerance) {
                    visited[ny[k] * W + nx[k]] = 1;
                    stack.push_back(ny[k] * W + nx[k]);
                }
            }
            k++;
        }
    }
}

// ---------------------------------------------------------------------------
// text
// ---------------------------------------------------------------------------

int text_width(const char* s, int scale) {
    int widest = 0;
    int cur = 0;
    int i = 0;
    while (s[i] != '\0') {
        if (s[i] == '\n') cur = 0;
        else cur += 6 * scale;
        if (cur > widest) widest = cur;
        i++;
    }
    return widest;
}

void text(Picture& img, const char* s, int x, int y, int scale, RGB c) {
    if (scale < 1) scale = 1;
    int cx = x;
    int cy = y;
    int i = 0;
    while (s[i] != '\0') {
        char ch = s[i];
        if (ch == '\n') {
            cx = x;
            cy += 9 * scale;
        }
        else {
            int index = ch - 32;
            if (index < 0 || index > 94) index = '?' - 32;
            int col = 0;
            while (col < 5) {
                unsigned char bits = FONT[index][col];
                int row = 0;
                while (row < 7) {
                    if (bits & (1 << row)) {
                        int px = cx + col * scale;
                        int py = cy + row * scale;
                        fill_rect(img, px, py, px + scale - 1, py + scale - 1, c);
                    }
                    row++;
                }
                col++;
            }
            cx += 6 * scale;
        }
        i++;
    }
}

// ---------------------------------------------------------------------------
// keyboard input shown inside the picture
// ---------------------------------------------------------------------------

static const int BANNER_H = 30;
static unsigned char saved_rows[BANNER_H][1000][3];

static char key_to_char(bool shift) {
    int k = 'A';
    while (k <= 'Z') {
        if (is_key_pressed(k)) return shift ? (char)k : (char)(k + 32);
        k++;
    }
    k = '0';
    while (k <= '9') {
        if (is_key_pressed(k)) return shift ? ")!@#$%^&*("[k - '0'] : (char)k;
        k++;
    }
    k = 320;                               // keypad 0..9
    while (k <= 329) {
        if (is_key_pressed(k)) return (char)('0' + (k - 320));
        k++;
    }
    if (is_key_pressed(330)) return '.';
    if (is_key_pressed(32)) return ' ';

    // key code, normal character, shifted character
    static const int codes[]    = { 39,  44,  45,  46,  47,  59,  61,  91,  92,  93,  96 };
    static const char plain[]   = { '\'', ',', '-', '.', '/', ';', '=', '[', '\\', ']', '`' };
    static const char shifted[] = { '"', '<', '_', '>', '?', ':', '+', '{', '|', '}', '~' };
    int i = 0;
    while (i < 11) {
        if (is_key_pressed(codes[i])) return shift ? shifted[i] : plain[i];
        i++;
    }
    return 0;
}

static bool modal_input(Picture& img, const char* prompt, std::string& buf, bool numeric) {
    // remember the rows we are going to cover with the banner
    int rows = std::min(BANNER_H, img.H);
    int y = 0;
    while (y < rows) {
        int x = 0;
        while (x < img.W) {
            saved_rows[y][x][0] = img.pic[y][x][0];
            saved_rows[y][x][1] = img.pic[y][x][1];
            saved_rows[y][x][2] = img.pic[y][x][2];
            x++;
        }
        y++;
    }

    RGB black = {0, 0, 0};
    RGB white = {255, 255, 255};
    RGB grey_text = {170, 170, 170};
    bool accepted = false;
    bool window_open = true;
    bool done = false;

    buf = "";
    while (!done) {
        fill_rect(img, 0, 0, img.W - 1, BANNER_H - 1, black);
        std::string shown = std::string(prompt) + " " + buf;
        if (std::fmod(get_time(), 1.0) < 0.5) shown += "_";
        text(img, shown.c_str(), 4, 3, 2, white);
        text(img, "Enter = OK    Esc = cancel    Backspace = delete", 4, 20, 1, grey_text);

        if (!display(img, 60)) {
            window_open = false;
            break;
        }

        if (is_key_pressed(256)) {                                  // Esc
            done = true;
        }
        else if (is_key_pressed(257) || is_key_pressed(335)) {      // Enter
            accepted = true;
            done = true;
        }
        else if (is_key_pressed(259)) {                             // Backspace
            if (!buf.empty()) buf.erase(buf.size() - 1);
        }
        else if (buf.size() < 60) {
            bool shift = is_key_down(340) || is_key_down(344);
            char ch = key_to_char(shift);
            if (ch != 0) {
                if (!numeric) {
                    buf += ch;
                }
                else if (ch >= '0' && ch <= '9') {
                    buf += ch;
                }
                else if (ch == '-' && buf.empty()) {
                    buf += ch;
                }
                else if (ch == '.' && buf.find('.') == std::string::npos) {
                    buf += ch;
                }
            }
        }
    }

    if (window_open) {
        y = 0;
        while (y < rows) {
            int x = 0;
            while (x < img.W) {
                img.pic[y][x][0] = saved_rows[y][x][0];
                img.pic[y][x][1] = saved_rows[y][x][1];
                img.pic[y][x][2] = saved_rows[y][x][2];
                x++;
            }
            y++;
        }
    }
    return accepted && window_open;
}

bool read_number(Picture& img, const char* prompt, double& value) {
    std::string buf;
    if (!modal_input(img, prompt, buf, true)) return false;
    if (buf.empty() || buf == "-" || buf == ".") return true;   // keep the old value
    value = std::atof(buf.c_str());
    return true;
}

bool read_text(Picture& img, const char* prompt, std::string& out) {
    return modal_input(img, prompt, out, false);
}
