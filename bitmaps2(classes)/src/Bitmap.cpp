#include "Bitmap.h"

#include <cstring>
#include <fstream>
#include <iostream>

int Bitmap::readInt(const unsigned char* bytes) {
    int value;
    std::memcpy(&value, bytes, sizeof(value));
    return value;
}

short Bitmap::readShort(const unsigned char* bytes) {
    short value;
    std::memcpy(&value, bytes, sizeof(value));
    return value;
}

bool Bitmap::readBytes(const std::string& path, unsigned char* dest, const int size, const int pos) const {
    std::ifstream file(path, std::ios::binary);
    if (!file) { return false; }
    file.seekg(pos);
    file.read(reinterpret_cast<char*>(dest), size);
    return file.gcount() == size;
}

bool Bitmap::checkSignature(const unsigned char* sign) const {
    return sign[0] == 'B' && sign[1] == 'M';
}

void Bitmap::mapHeader(const unsigned char* source) {
    headers_.file_size =         readInt(source + 2);
    headers_.data_offset =       readInt(source + 10);
    headers_.info_header_size =  readInt(source + 14);
    headers_.width =             readInt(source + 18);
    headers_.height =            readInt(source + 22);
    headers_.planes =            readShort(source + 26);
    headers_.bits_per_pixel =    readShort(source + 28);
    headers_.compression =       readInt(source + 30);
    headers_.image_size =        readInt(source + 34);
    headers_.x_pixels_per_m =    readInt(source + 38);
    headers_.y_pixels_per_m =    readInt(source + 42);
    headers_.colors_used =       readInt(source + 46);
    headers_.colors_important =  readInt(source + 50);
}

bool Bitmap::load(const std::string& path) {
    unsigned char headers_raw[HEADER_SIZE];
    if (!readBytes(path, headers_raw, HEADER_SIZE, 0)) {
        error_ = "couldnt open a file";
        return false;
    }
    if (!checkSignature(headers_raw)) {
        error_ = "not a .bmp file";
        return false;
    }
    mapHeader(headers_raw);

    if (headers_.bits_per_pixel != 24 || headers_.height <= 0) {
        error_ = "Only 24-bit bottom-up BMP is supported";
        return false;
    }

    row_size_ = (headers_.width * 3 + 3) / 4 * 4;
    const int data_size = row_size_ * headers_.height;

    data_.resize(data_size);   // vector сам освободит память, delete[] не нужен
    if (!readBytes(path, data_.data(), data_size, headers_.data_offset)) {
        error_ = "Cannot read pixel data";
        return false;
    }
    return true;
}

Pixel Bitmap::getPixel(const int x, const int y) const {
    const unsigned char* p = data_.data() + y * row_size_ + x * 3;
    Pixel pixel;
    pixel.b = p[0];
    pixel.g = p[1];
    pixel.r = p[2];
    return pixel;
}

void Bitmap::printHeaders() const {
    const BitmapHeaders& h = headers_;
    std::cout << "File size: " << h.file_size << std::endl;
    std::cout << "Data offset: " << h.data_offset << std::endl;
    std::cout << "Info header size: " << h.info_header_size << std::endl;
    std::cout << "Width: " << h.width << std::endl;
    std::cout << "Height: " << h.height << std::endl;
    std::cout << "Planes: " << h.planes << std::endl;
    std::cout << "Bits per pixel: " << h.bits_per_pixel << std::endl;
    std::cout << "Compression: " << h.compression << std::endl;
    std::cout << "Image size: " << h.image_size << std::endl;
    std::cout << "X pixels per m: " << h.x_pixels_per_m << std::endl;
    std::cout << "Y pixels per m: " << h.y_pixels_per_m << std::endl;
    std::cout << "Colors used: " << h.colors_used << std::endl;
    std::cout << "Colors important: " << h.colors_important << std::endl;
}