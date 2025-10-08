#include "geometry.h"
#include "model.h"
#include "tgaimage.h"
#include <cstddef>

const TGAColor white = TGAColor(255, 255, 255, 255);
const TGAColor red   = TGAColor(255, 0, 0, 255);
const int width      = 800;
const int height     = 800;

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

int main(int argc, char* argv[]) {
    Model model("./obj/african_head.obj");
    TGAImage image(width, height, TGAImage::RGB);
    for (size_t i = 0; i < model.nfaces(); i++) {
        for (size_t j = 0; j < 3; j++) {
            // 每一个面都是三角形构成的，对于每一个面绘制三角形
            // 只绘制三角形的轮廓，线框模式
            vec3f v0 = model.vert(i, j);
            vec3f v1 = model.vert(i, (j + 1) % 3);
            // obj 文件中顶点的值的范围在 [-1.f, 1.f]
            // 之间，为了绘制到屏幕上，需要将顶点移动到图片的中间
            // 1. [-1.f, 1.f] -> [0.f, 2.f]
            // 2. for x: [0.f, 2.f] -> [0, width]
            //    for y: [0.f, 2.f] -> [0, height]
            int x0 = static_cast<int>((v0.x + 1.f) * width / 2);
            int y0 = static_cast<int>((v0.y + 1.f) * height / 2);
            int x1 = static_cast<int>((v1.x + 1.f) * width / 2);
            int y1 = static_cast<int>((v1.y + 1.f) * height / 2);
            line(x0, y0, x1, y1, image, white);
        }
    }

    image.write_tga_file("wireframe.tga");
    return 0;
}