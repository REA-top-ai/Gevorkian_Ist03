#pragma once

struct BitmapHeaders {
    int file_size {0};
    int data_offset {0};
    int info_header_size {0};
    int width {0};
    int height {0};
    short planes {0};
    short bits_per_pixel {0};
    int compression {0};
    int image_size {0};
    int x_pixels_per_m {0};
    int y_pixels_per_m {0};
    int colors_used {0};
    int colors_important {0};
};
