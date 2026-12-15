// Roll number: BSCS26078
#include "bmp.h"
#include <cstdio>

static unsigned int read16(const unsigned char* p) {
    return p[0] | (p[1] << 8);
}

static unsigned int read32(const unsigned char* p) {
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8) |
           ((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}

static void write16(unsigned char* p, unsigned int v) {
    p[0] = v & 255;
    p[1] = (v >> 8) & 255;
}

static void write32(unsigned char* p, unsigned int v) {
    p[0] = v & 255;
    p[1] = (v >> 8) & 255;
    p[2] = (v >> 16) & 255;
    p[3] = (v >> 24) & 255;
}

bool load_bmp(Picture& img, const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (f == NULL) {
        printf("BMP: cannot open '%s'\n", filename);
        return false;
    }

    // 14 byte file header + first 40 bytes of the info header
    unsigned char head[54];
    if (fread(head, 1, 54, f) != 54 || head[0] != 'B' || head[1] != 'M') {
        printf("BMP: '%s' is not a BMP file\n", filename);
        fclose(f);
        return false;
    }

    unsigned int data_offset = read32(head + 10);
    unsigned int info_size = read32(head + 14);
    int width = (int)read32(head + 18);
    int height = (int)read32(head + 22);
    int bits = (int)read16(head + 28);
    unsigned int compression = read32(head + 30);

    if (info_size < 40 || bits != 24 || compression != 0) {
        printf("BMP: only 24-bit uncompressed BMP files are supported\n");
        fclose(f);
        return false;
    }

    bool top_down = false;
    if (height < 0) {          // negative height = rows stored top to bottom
        top_down = true;
        height = -height;
    }
    if (width <= 0 || height <= 0) {
        printf("BMP: bad image size\n");
        fclose(f);
        return false;
    }
    if (width > 1000 || height > 1000) {
        printf("BMP: image is %dx%d, the maximum is 1000x1000\n", width, height);
        fclose(f);
        return false;
    }

    fseek(f, (long)data_offset, SEEK_SET);

    int row_bytes = ((width * 3 + 3) / 4) * 4;   // rows are padded to a multiple of 4
    unsigned char row[3008];

    int i = 0;
    while (i < height) {
        if (fread(row, 1, row_bytes, f) != (size_t)row_bytes) {
            printf("BMP: file ended early\n");
            fclose(f);
            return false;
        }
        int y;
        if (top_down) y = i;
        else y = height - 1 - i;   // BMP stores the bottom row first

        int x = 0;
        while (x < width) {
            img.pic[y][x][0] = row[x * 3 + 2];   // file order is B, G, R
            img.pic[y][x][1] = row[x * 3 + 1];
            img.pic[y][x][2] = row[x * 3 + 0];
            x++;
        }
        i++;
    }
    fclose(f);

    img.W = width;
    img.H = height;
    return true;
}

bool save_bmp(const Picture& img, const char* filename) {
    FILE* f = fopen(filename, "wb");
    if (f == NULL) return false;

    int row_bytes = ((img.W * 3 + 3) / 4) * 4;
    unsigned int data_size = (unsigned int)row_bytes * (unsigned int)img.H;

    unsigned char head[54] = {0};
    head[0] = 'B';
    head[1] = 'M';
    write32(head + 2, 54 + data_size);   // file size
    write32(head + 10, 54);              // where pixel data starts
    write32(head + 14, 40);              // info header size
    write32(head + 18, (unsigned int)img.W);
    write32(head + 22, (unsigned int)img.H);
    write16(head + 26, 1);               // planes
    write16(head + 28, 24);              // bits per pixel
    write32(head + 34, data_size);
    write32(head + 38, 2835);            // ~72 dpi
    write32(head + 42, 2835);
    fwrite(head, 1, 54, f);

    unsigned char row[3008] = {0};
    int y = img.H - 1;                   // bottom row first
    while (y >= 0) {
        int x = 0;
        while (x < img.W) {
            row[x * 3 + 0] = img.pic[y][x][2];
            row[x * 3 + 1] = img.pic[y][x][1];
            row[x * 3 + 2] = img.pic[y][x][0];
            x++;
        }
        // padding bytes stay 0
        fwrite(row, 1, row_bytes, f);
        y--;
    }
    fclose(f);
    return true;
}
