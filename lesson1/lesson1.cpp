#include "tgaimage.h"
#include <cstdlib>
#include <iostream>
#include <utility>

const TGAColor red   = {0, 0, 255, 255};
const TGAColor white = {255, 255, 255, 255};
const TGAColor green = {0, 255, 0, 255};

void line_attempt_1(int x0, int y0, int x1, int y1, TGAImage& image,
                    TGAColor color) {
    // step size of 0.1
    for (float t = 0.f; t < 1.f; t += .01f) {
        int x = x0 + (x1 - x0) * t;
        int y = y0 + (y1 - y0) * t;
        image.set(x, y, color);
    }
}

// second attempt
void line_attempt_2(int x0, int y0, int x1, int y1, TGAImage& image,
                    TGAColor color) {
    for (int x = x0; x <= x1; x++) {
        float t = (x - x0) / static_cast<float>(x1 - x0);
        int y   = y0 * (1.f - t) + y1 * t;
        image.set(x, y, color);
    }
}

void line_attempt_3(int x0, int y0, int x1, int y1, TGAImage& image,
                    TGAColor color) {
    bool steep = false;
    if (std::abs(x0 - x1) < std::abs(y0 - y1)) {
        std::swap(x0, y0);
        std::swap(x1, y1);
        steep = true;
    }
    if (x0 > x1) {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }

    for (int x = x0; x < x1; x++) {
        float t = static_cast<float>(x - x0) / static_cast<float>(x1 - x0);
        int y   = static_cast<int>(y0 * (1.f - t) + static_cast<float>(y1) * t);
        if (steep) {
            image.set(y, x, color);
        } else {
            image.set(x, y, color);
        }
    }
}

void line_attempt_4(int x0, int y0, int x1, int y1, TGAImage& image,
                    TGAColor color) {
    bool steep = false;
    if (std::abs(x0 - x1) < std::abs(y0 - y1)) {
        std::swap(x0, y0);
        std::swap(x1, y1);
        steep = true;
    }
    if (x0 > x1) {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }

    int dx       = x1 - x0;
    int dy       = y1 - y0;
    float derror = std::abs(static_cast<float>(dy) / static_cast<float>(dx));
    std::cout << "derror is " << derror << std::endl;
    float error = 0;
    int y       = y0;

    for (int x = x0; x <= x1; x++) {
        if (steep) {
            image.set(y, x, color);
        } else {
            image.set(x, y, color);
        }
        error += derror;
        if (error > 0.5f) {
            y += (y1 > y0 ? 1 : -1);
            error -= 1.f;
        }
    }
}

// 将上面的浮点数的版本，转化为整数版本
void line_attempt_5(int x0, int y0, int x1, int y1, TGAImage& image,
                    TGAColor color) {
    bool steep = false;
    if (std::abs(x0 - x1) < std::abs(y0 - y1)) {
        std::swap(x0, y0);
        std::swap(x1, y1);
        steep = true;
    }
    if (x0 > x1) {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }

    int dx = x1 - x0;
    int dy = y1 - y0;

    int derror2 = std::abs(dy) * 2;
    int error2  = 0;
    int y       = y0;
    for (int x = x0; x <= x1; x++) {
        if (steep) {
            image.set(y, x, color);
        } else {
            image.set(x, y, color);
        }
        error2 += derror2;
        if (error2 > dx) {
            y += (y1 > y0 ? 1 : -1);
            error2 -= (dx * 2);
        }
    }
}

int main(int argc, char* argv[]) {
    TGAImage image(500, 500, TGAImage::RGB);
    line_attempt_5(-100, -100, 300, 300, image, red);
    line_attempt_5(40, 40, 60, 260, image, white);
    line_attempt_5(40, 40, 260, 60, image, green);

    image.flip_vertically(); // i want to have the origin at the left bottom
                             // corner of the image
    image.write_tga_file("lesson1.tga");
}