#include <iostream>
#include "Bitmap.h"

static void printPixel(const char* name, const Pixel& pixel) {
    std::cout << name << " R: " << static_cast<int>(pixel.r)
                      << " G: " << static_cast<int>(pixel.g)
                      << " B: " << static_cast<int>(pixel.b) << std::endl;
}

int main(const int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "lena.bmp";

    Bitmap bmp;
    if (!bmp.load(path)) {
        std::cerr << bmp.error() << std::endl;
        return 1;
    }

    bmp.printHeaders();

    const int w = bmp.width();
    const int h = bmp.height();
    printPixel("Bottom-left: ", bmp.getPixel(0,     0));
    printPixel("Bottom-right:", bmp.getPixel(w - 1, 0));
    printPixel("Top-left:    ", bmp.getPixel(0,     h - 1));
    printPixel("Top-right:   ", bmp.getPixel(w - 1, h - 1));
    return 0;
}