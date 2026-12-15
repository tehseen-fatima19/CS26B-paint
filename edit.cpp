// Roll number: BSCS26078
#include "edit.h"
#include <cmath>
#include <cstring>
#include <algorithm>

static Picture tmp;   // scratch copy, static so it does not live on the (small) stack

void copy_picture(Picture& dst, const Picture& src) {
    std::memcpy(dst.pic, src.pic, (size_t)src.H * 1000 * 3);
    dst.W = src.W;
    dst.H = src.H;
}

// bilinear resize, used by stretch() and scale()
static void resize_to(Picture& img, int new_w, int new_h) {
    new_w = std::max(1, std::min(1000, new_w));
    new_h = std::max(1, std::min(1000, new_h));

    copy_picture(tmp, img);
    double step_x = (double)tmp.W / new_w;
    double step_y = (double)tmp.H / new_h;

    int y = 0;
    while (y < new_h) {
        double fy = (y + 0.5) * step_y - 0.5;
        int y0 = (int)std::floor(fy);
        double wy = fy - y0;
        int y1 = y0 + 1;
        y0 = std::max(0, std::min(tmp.H - 1, y0));
        y1 = std::max(0, std::min(tmp.H - 1, y1));

        int x = 0;
        while (x < new_w) {
            double fx = (x + 0.5) * step_x - 0.5;
            int x0 = (int)std::floor(fx);
            double wx = fx - x0;
            int x1 = x0 + 1;
            x0 = std::max(0, std::min(tmp.W - 1, x0));
            x1 = std::max(0, std::min(tmp.W - 1, x1));

            int k = 0;
            while (k < 3) {
                double top = tmp.pic[y0][x0][k] * (1 - wx) + tmp.pic[y0][x1][k] * wx;
                double bottom = tmp.pic[y1][x0][k] * (1 - wx) + tmp.pic[y1][x1][k] * wx;
                double v = top * (1 - wy) + bottom * wy;
                img.pic[y][x][k] = (unsigned char)(v + 0.5);
                k++;
            }
            x++;
        }
        y++;
    }
    img.W = new_w;
    img.H = new_h;
}

void stretch(Picture& img, int new_w, int new_h) {
    resize_to(img, new_w, new_h);
}

void scale(Picture& img, double factor) {
    if (factor <= 0) return;
    double biggest = std::max(img.W, img.H) * factor;
    if (biggest > 1000) factor = 1000.0 / std::max(img.W, img.H);   // never exceed 1000 pixels
    int new_w = (int)std::lround(img.W * factor);
    int new_h = (int)std::lround(img.H * factor);
    resize_to(img, new_w, new_h);
}

bool crop(Picture& img, int x1, int y1, int x2, int y2) {
    if (x1 > x2) std::swap(x1, x2);
    if (y1 > y2) std::swap(y1, y2);
    x1 = std::max(0, x1);
    y1 = std::max(0, y1);
    x2 = std::min(img.W - 1, x2);
    y2 = std::min(img.H - 1, y2);

    int new_w = x2 - x1 + 1;
    int new_h = y2 - y1 + 1;
    if (new_w < 4 || new_h < 4) return false;   // too small, probably an accidental click

    copy_picture(tmp, img);
    int y = 0;
    while (y < new_h) {
        int x = 0;
        while (x < new_w) {
            img.pic[y][x][0] = tmp.pic[y1 + y][x1 + x][0];
            img.pic[y][x][1] = tmp.pic[y1 + y][x1 + x][1];
            img.pic[y][x][2] = tmp.pic[y1 + y][x1 + x][2];
            x++;
        }
        y++;
    }
    img.W = new_w;
    img.H = new_h;
    return true;
}

void border(Picture& img, int thickness, RGB c) {
    rectangle(img, 0, 0, img.W - 1, img.H - 1, thickness, c, false);
}

bool frame(Picture& img, int thickness, RGB c) {
    int room = std::min((1000 - img.W) / 2, (1000 - img.H) / 2);
    if (thickness < 1 || room < 1) return false;
    if (thickness > room) thickness = room;

    copy_picture(tmp, img);
    int new_w = tmp.W + 2 * thickness;
    int new_h = tmp.H + 2 * thickness;
    img.W = new_w;
    img.H = new_h;

    fill_rect(img, 0, 0, new_w - 1, new_h - 1, c);
    if (thickness >= 4) {
        // thin darker line right next to the picture, like a real picture frame
        RGB dark = { (unsigned char)(c.r / 2), (unsigned char)(c.g / 2), (unsigned char)(c.b / 2) };
        rectangle(img, thickness - 2, thickness - 2, thickness + tmp.W + 1, thickness + tmp.H + 1, 2, dark, false);
    }

    int y = 0;
    while (y < tmp.H) {
        int x = 0;
        while (x < tmp.W) {
            img.pic[y + thickness][x + thickness][0] = tmp.pic[y][x][0];
            img.pic[y + thickness][x + thickness][1] = tmp.pic[y][x][1];
            img.pic[y + thickness][x + thickness][2] = tmp.pic[y][x][2];
            x++;
        }
        y++;
    }
    return true;
}

void mirror(Picture& img, bool horizontal) {
    if (horizontal) {
        int y = 0;
        while (y < img.H) {
            int left = 0;
            int right = img.W - 1;
            while (left < right) {
                int k = 0;
                while (k < 3) {
                    std::swap(img.pic[y][left][k], img.pic[y][right][k]);
                    k++;
                }
                left++;
                right--;
            }
            y++;
        }
    }
    else {
        int top = 0;
        int bottom = img.H - 1;
        while (top < bottom) {
            int x = 0;
            while (x < img.W) {
                int k = 0;
                while (k < 3) {
                    std::swap(img.pic[top][x][k], img.pic[bottom][x][k]);
                    k++;
                }
                x++;
            }
            top++;
            bottom--;
        }
    }
}

void tint(Picture& img, RGB c, double strength) {
    if (strength < 0) strength = 0;
    if (strength > 1) strength = 1;
    int s = (int)(strength * 256);
    int target[3] = { c.r, c.g, c.b };

    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            int k = 0;
            while (k < 3) {
                img.pic[y][x][k] = (unsigned char)((img.pic[y][x][k] * (256 - s) + target[k] * s) / 256);
                k++;
            }
            x++;
        }
        y++;
    }
}

void grey(Picture& img) {
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            int r = img.pic[y][x][0];
            int g = img.pic[y][x][1];
            int b = img.pic[y][x][2];
            unsigned char v = (unsigned char)((299 * r + 587 * g + 114 * b) / 1000);
            img.pic[y][x][0] = v;
            img.pic[y][x][1] = v;
            img.pic[y][x][2] = v;
            x++;
        }
        y++;
    }
}

void red(Picture& img) {
    int y = 0;
    while (y < img.H) {
        int x = 0;
        while (x < img.W) {
            img.pic[y][x][1] = 0;
            img.pic[y][x][2] = 0;
            x++;
        }
        y++;
    }
}
