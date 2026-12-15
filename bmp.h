// Roll number: BSCS26078
#ifndef BMP_H
#define BMP_H

#include "picture.h"

// Loads a 24-bit uncompressed .bmp into img. Returns false (and prints why) on failure.
bool load_bmp(Picture& img, const char* filename);

// Saves img as a 24-bit .bmp. Returns false on failure.
bool save_bmp(const Picture& img, const char* filename);

#endif // BMP_H
