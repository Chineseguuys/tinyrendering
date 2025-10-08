#include "geometry.h"
#include "tgaimage.h"
#include <utility>

const TGAColor white = TGAColor(255, 255, 255, 255);
const TGAColor red   = TGAColor(255, 0, 0, 255);
const TGAColor green = TGAColor(0, 255, 0, 255);

const int width  = 800;
const int height = 800;

void line(int x0, int y0, int x1, int y1, TGAImage& image, TGAColor color) {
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
    int dx      = x1 - x0;
    int dy      = y1 - y0;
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
            error2 -= dx * 2;
        }
    }
}

// 这里只是绘制线框，对三角形中间的区域并没有进行填充
void triangle(vec2i t0, vec2i t1, vec2i t2, TGAImage& image) {
    // sort the vertices, t0, t1, t2 lower-to-upper
    if (t0.y > t1.y)
        std::swap(t0, t1);
    if (t0.y > t2.y)
        std::swap(t0, t2);
    if (t1.y > t2.y)
        std::swap(t1, t2);

    line(t0.x, t0.y, t1.x, t1.y, image, green);
    line(t1.x, t1.y, t2.x, t2.y, image, green);
    line(t2.x, t2.y, t0.x, t0.y, image, red);
}

void triangle_attempt_1(vec2i t0, vec2i t1, vec2i t2, TGAImage& image,
                        TGAColor color) {
    // sort the vertices, t0, t1, t2 lower-to-upper
    if (t0.y > t1.y)
        std::swap(t0, t1);
    if (t0.y > t2.y)
        std::swap(t0, t2);
    if (t1.y > t2.y)
        std::swap(t1, t2);

    int total_height = t2.y - t0.y;
    for (int y = t0.y; y <= t1.y; y++) {
        int segment_height = t1.y - t0.y + 1;
        float alpha        = static_cast<float>(y - t0.y) / total_height;
        float beta         = static_cast<float>(y - t0.y) / segment_height;
        vec2i A            = t0 + (t2 - t0) * alpha;
        vec2i B            = t0 + (t1 - t0) * beta;
        if (A.x > B.x)
            std::swap(A, B);
        for (int j = A.x; j <= B.x; j++) {
            image.set(j, y, color);
        }
    }

    for (int y = t1.y; y <= t2.y; y++) {
        int segment_height = t2.y - t1.y + 1;
        float alpha        = static_cast<float>(y - t0.y) / total_height;
        float beta         = static_cast<float>(y - t1.y) / segment_height;
        vec2i A            = t0 + (t2 - t0) * alpha;
        vec2i B            = t1 + (t2 - t1) * beta;
        if (A.x > B.x)
            std::swap(A, B);
        for (int j = A.x; j <= B.x; j++) {
            image.set(j, y, color);
        }
    }
}

int main(int argc, char* argv[]) {
    TGAImage image(width, height, TGAImage::RGB);
    vec2i t0{40, 40};
    vec2i t1{60, 260};
    vec2i t2{500, 500};

    triangle_attempt_1(t0, t1, t2, image, red);
    image.write_tga_file("line_sweep.tga");
    return 0;
}