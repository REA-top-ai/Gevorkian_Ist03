#pragma once

#include <string>
#include <vector>
#include "BitmapHeaders.h"
#include "Pixel.h"

class Bitmap {
public:
    
    bool load(const std::string& path);

    Pixel getPixel(int x, int y) const;
    void printHeaders() const;

    const std::string& error() const { return error_; }
    int width() const { return headers_.width; }
    int height() const { return headers_.height; }

private:
    static constexpr int HEADER_SIZE = 54;

    bool readBytes(const std::string& path, unsigned char* dest, int size, int pos) const;
    bool checkSignature(const unsigned char* sign) const;
    void mapHeader(const unsigned char* source);

    static int readInt(const unsigned char* bytes);
    static short readShort(const unsigned char* bytes);

    BitmapHeaders headers_;
    std::vector<unsigned char> data_;
    int row_size_ {0};
    std::string error_;
};