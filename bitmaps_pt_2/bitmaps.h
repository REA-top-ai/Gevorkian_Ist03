#pragma once
#include <vector>

// Один пиксель. Яркость Y вычисляем по формуле со слайда 3.
struct Pixel {
    unsigned char R, G, B;
    double Y;

    Pixel(unsigned char red = 0, unsigned char green = 0, unsigned char blue = 0) {
        R = red;
        G = green;
        B = blue;
        Y = 0.2126 * R + 0.7152 * G + 0.0722 * B;
    }
};

// Например, histogram[100] хранит число пикселей со значением 100.
struct Channel {
    long long histogram[256] = {};
    double mean = 0;
    double median = 0;
};

struct Statistics {
    Channel Y, R, G, B;
};

struct Balance {
    double target = 0;
    double Kr = 1;
    double Kg = 1;
    double Kb = 1;
};

class Bitmap {
private:
    int width, height;
    std::vector<Pixel> pixels;
    std::size_t Index(int x, int y) const;

public:
    Bitmap(int w, int h);
    int Width() const { return width; }
    int Height() const { return height; }
    Pixel GetPixel(int x, int y) const;
    void SetPixel(int x, int y, Pixel p);

    Statistics Histograms() const;
    Channel Exposure() const;
    Balance WhiteBalance(const Statistics& stats) const;
    Bitmap CorrectWhiteBalance(const Balance& gains) const;
    Bitmap FocusMap() const;
    Bitmap FalseColor() const;
};
