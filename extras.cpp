// Roll number: BSCS26078
#include "extras.h"
#include "edit.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>

static Picture spare;   // scratch copy (static so it is not on the stack)

static unsigned char clamp255(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return (unsigned char)v;
}

void invert(Picture& img) {
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            int k = 0;
            while (k < 3) {
                img.pic[y][x][k] = (unsigned char)(255 - img.pic[y][x][k]);
                k++;
            }
            x++;
        }
        y++;
    }
}

void sepia(Picture& img) {
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            double r = img.pic[y][x][0];
            double g = img.pic[y][x][1];
            double b = img.pic[y][x][2];
            img.pic[y][x][0] = clamp255((int)(0.393 * r + 0.769 * g + 0.189 * b));
            img.pic[y][x][1] = clamp255((int)(0.349 * r + 0.686 * g + 0.168 * b));
            img.pic[y][x][2] = clamp255((int)(0.272 * r + 0.534 * g + 0.131 * b));
            x++;
        }
        y++;
    }
}

void brightness(Picture& img, int amount) {
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            int k = 0;
            while (k < 3) {
                img.pic[y][x][k] = clamp255(img.pic[y][x][k] + amount);
                k++;
            }
            x++;
        }
        y++;
    }
}

void blur(Picture& img, int passes) {
    int p = 0;
    while (p < passes) {
        copy_picture(spare, img);
        int y = 0;
        while (y < img.H) {
            int x = 0;
            while (x < img.W) {
                int sum[3] = {0, 0, 0};
                int count = 0;
                int dy = -1;
                while (dy <= 1) {
                    int dx = -1;
                    while (dx <= 1) {
                        int nx = x + dx;
                        int ny = y + dy;
                        if (nx >= 0 && nx < img.W && ny >= 0 && ny < img.H) {
                            sum[0] += spare.pic[ny][nx][0];
                            sum[1] += spare.pic[ny][nx][1];
                            sum[2] += spare.pic[ny][nx][2];
                            count++;
                        }
                        dx++;
                    }
                    dy++;
                }
                img.pic[y][x][0] = (unsigned char)(sum[0] / count);
                img.pic[y][x][1] = (unsigned char)(sum[1] / count);
                img.pic[y][x][2] = (unsigned char)(sum[2] / count);
                x++;
            }
            y++;
        }
        p++;
    }
}

void pixelate(Picture& img, int block) {
    if (block < 2) return;
    int by = 0;
    while (by < img.H) {
        int bx = 0;
        while (bx < img.W) {
            int x_end = std::min(bx + block, img.W);
            int y_end = std::min(by + block, img.H);
            long sum[3] = {0, 0, 0};
            long count = 0;
            int y = by;
            while (y < y_end) {
                int x = bx;
                while (x < x_end) {
                    sum[0] += img.pic[y][x][0];
                    sum[1] += img.pic[y][x][1];
                    sum[2] += img.pic[y][x][2];
                    count++;
                    x++;
                }
                y++;
            }
            y = by;
            while (y < y_end) {
                int x = bx;
                while (x < x_end) {
                    img.pic[y][x][0] = (unsigned char)(sum[0] / count);
                    img.pic[y][x][1] = (unsigned char)(sum[1] / count);
                    img.pic[y][x][2] = (unsigned char)(sum[2] / count);
                    x++;
                }
                y++;
            }
            bx += block;
        }
        by += block;
    }
}

bool rotate90(Picture& img) {
    copy_picture(spare, img);
    int old_w = spare.W;
    int old_h = spare.H;
    img.W = old_h;      // width and height swap
    img.H = old_w;
    int y = 0;
    while (y < old_h) {
        int x = 0;
        while (x < old_w) {
            // clockwise: the old pixel (x, y) moves to column (old_h-1-y), row x
            img.pic[x][old_h - 1 - y][0] = spare.pic[y][x][0];
            img.pic[x][old_h - 1 - y][1] = spare.pic[y][x][1];
            img.pic[x][old_h - 1 - y][2] = spare.pic[y][x][2];
            x++;
        }
        y++;
    }
    return true;
}

void spray(Picture& img, int cx, int cy, int radius, RGB c) {
    if (radius < 1) radius = 1;
    int dots = radius * 3;
    int i = 0;
    while (i < dots) {
        double r = radius * std::sqrt(std::rand() / (double)RAND_MAX);   // sqrt = even spread
        double a = 2.0 * 3.14159265358979 * (std::rand() / (double)RAND_MAX);
        put_pixel(img, cx + (int)std::lround(r * std::cos(a)), cy + (int)std::lround(r * std::sin(a)), c);
        i++;
    }
}

void gradient(Picture& img, int x1, int y1, int x2, int y2, RGB a, RGB b) {
    bool horizontal = std::abs(x2 - x1) >= std::abs(y2 - y1);
    int left = std::min(x1, x2);
    int right = std::max(x1, x2);
    int top = std::min(y1, y2);
    int bottom = std::max(y1, y2);
    // the colour 'a' sits at the point where the drag started
    bool reversed;
    if (horizontal) reversed = (x2 < x1);
    else reversed = (y2 < y1);

    int y = std::max(0, top);
    while (y <= std::min(img.H - 1, bottom)) {
        int x = std::max(0, left);
        while (x <= std::min(img.W - 1, right)) {
            double t;
            if (horizontal) t = (right > left) ? (double)(x - left) / (right - left) : 0.0;
            else t = (bottom > top) ? (double)(y - top) / (bottom - top) : 0.0;
            if (reversed) t = 1.0 - t;
            img.pic[y][x][0] = (unsigned char)(a.r + (b.r - a.r) * t);
            img.pic[y][x][1] = (unsigned char)(a.g + (b.g - a.g) * t);
            img.pic[y][x][2] = (unsigned char)(a.b + (b.b - a.b) * t);
            x++;
        }
        y++;
    }
}
